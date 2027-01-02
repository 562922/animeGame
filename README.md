# Project: Aincrad

Engine-free native RPG R&D inspired by the game design of Aincrad. The current
native milestone is a **C++17 third-person 3D solo test** with lightweight SDL2
window/input/rendering; a previous browser
vertical slice remains playable, and prior Godot/Unreal experiments are retained
as references, not the target architecture or production-ready builds.

## Native core and playable development test

No game engine is required. The headless core needs only a C++17 compiler; the
optional native graphical client needs SDL2 >= 2.0.18 development headers and
library. With CMake 3.16+:

```sh
cmake -S engine -B build/cardinal -DCMAKE_BUILD_TYPE=Release
cmake --build build/cardinal --config Release
ctest --test-dir build/cardinal -C Release --output-on-failure
```

To verify the graphical client rather than just the headless core, install the
SDL2 development package and explicitly build the client target:

```sh
cmake -S engine -B build/cardinal -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/cardinal --config Release --target project-aincrad
cmake --build build/cardinal --config Release
ctest --test-dir build/cardinal -C Release --output-on-failure
```

The client target must exist and build successfully. The test list should include
`cardinal-input-edge-smoke`, `cardinal-human-head-asset`,
`cardinal-human-head-compact-asset`, and both `cardinal-human-head-*-client-copy`
checks; the latter verify the actual asset copies beside the executable.
A successful headless-only CTest run does not establish graphical client support.

Alternatively, on a system with GCC/Clang:

```sh
mkdir -p build/cardinal
c++ -std=c++17 -O2 -Wall -Wextra -Iengine/include engine/src/core.cpp engine/src/main.cpp -o build/cardinal/cardinal-sim
c++ -std=c++17 -O2 -Wall -Wextra -Iengine/include engine/src/core.cpp engine/tests/core_test.cpp -o build/cardinal/core-tests
build/cardinal/core-tests
build/cardinal/cardinal-sim --single
build/cardinal/cardinal-sim --private --permadeath
build/cardinal/cardinal-sim --public
```

The cardinal-sim executable simulates session rules locally; it does **not** open sockets or
host an actual server. Public multiplayer policy always enables character
permadeath; private and single-player sessions can choose the rule at creation.
Defeated permanent characters are marked retired, not physically deleted from
disk. No real-world consequences. Native audio, persisted characters,
network transport, multiplayer security and server deployments are future work.

Implemented in the core: all 100 ordered floor gates, fixed-step simulation
clock, configurable session policies, defeat/respawn state transitions, character
XP, skill proficiencies and slots, and validated video/audio/gameplay settings
data. The XP curve is provisional original tuning; no claim of canonical stats.

### Playable native solo demo

Run `project-aincrad` (the optional SDL2 CMake target; on Linux, typically
`./build/cardinal/project-aincrad`). The title menu supports solo play and
previews the intended locked public/private options: network transport is not
implemented, so these options do not start a server. Public permadeath is fixed;
private and solo mode preferences toggle independently. Select with Up/Down,
toggle permadeath with P and press Enter on solo. WASD moves, arrow keys orbit
the third-person camera, Shift sprints, Space attacks nearby enemies, R respawns
only with non-permadeath rules, Escape returns to title. Mouse: left attack,
right-button drag orbit. Gamepad: left stick move, right stick orbit, X or right
trigger attack, left shoulder sprint, Y respawn, B back; D-pad/A/X select,
start and toggle on the title screen. Touch: tap the selected Solo tile to play,
drag MOVE/ORBIT, hold ATK or SPRINT, use R and MENU. Touch overlay appears on
touch input (or toggle with T). F1/F2/F3 select 70/85/100% render scale; tap
the title resolution-scale button to cycle. F4 or the title shadow button
toggles directional shadows in the GL renderer. F5, right-stick click or
the touch NEAR/WIDE button switches between the original wide camera and a
closer third-person view. The closer camera is optional, keeps simulation
and camera-relative controls unchanged, and uses the same renderer and LOD
projection. Use `--close-camera` to start closer, or `--wide-camera` (default).
Attack and respawn taps are
retained until the next simulation tick, while holding Attack still repeats
subject to cooldown. Focus loss clears held and pending controls.
Defeat three enemies to
clear the original first-floor test region. This is a low-poly development test
with original rounded player and boar-like creature meshes, layered armor
and clothing, a beveled blade, tree canopies, masonry arch, roadside grass,
and non-traversable distant landscape. Fixed-tick presentation poses derive
walking, facing and sword-swing animation from movement and actual combat
results, without changing movement, range or damage. Model normals and
object-space UVs are generated from reusable indexed primitive samples.
On GL, each pose emits shared vertices and 16-bit triangle indices directly;
the topology buffer is reused until the index sequence changes. Static scene
geometry is organized into conservative spatial bounds, and camera draws omit
entire off-frustum groups and actors. Shadow passes still submit every caster,
including off-camera ones. SDL software fallback retains the equivalent
triangle path and camera visibility test. Use `--no-culling` for a diagnostic
comparison and `--orbit-smoke` to test camera movement and capture a rotated view.
The simulation remains the original bounded field, not canon terrain.
High quality (100%) uses textured materials, detailed meshes and four-tap
filtered 1024×1024 directional shadows. Medium (85%) uses the same materials,
simpler meshes and a 512×512 single-sample shadow map. Low (70%) omits material
texture sampling and shadows and uses simpler meshes on the GL path. Shadow
visibility can be disabled at any preset, with F4 or `--no-shadows`.
No copyrighted art or music was added.

The current native Linux build was tested using SDL offscreen rendering and
injected title/movement/attack events plus a separate deterministic clear-path
test. It is not a validated Windows/macOS/mobile binary or an MMO server. The
default renderer uses an SDL-created OpenGL ES 2-compatible context, hardware
depth testing, static vertex buffers, dynamic mesh streaming, separate shader
programs for scene/shadow/sky/blit/UI, directional and
hemisphere lighting, fog, and a depth-backed offscreen target at reduced render
scale. HUD and touch controls are batched at native resolution. If GL setup is
unavailable or its driver is known to be a software implementation, the client
falls back to SDL's CPU projection path. Known software GL defaults to the
medium preset unless a scale was explicitly requested. SDL fallback displays
mesh colors without material textures. Use `--gpu` to require the GL path
(including software GL for tests) or `--software` to force SDL software rendering. Use `--scale 70|85|100` to select the initial preset.
Use `--edge-resolve` to opt into an experimental five-sample, edge-adaptive
GLES resolve at high and medium detail; `--legacy-resolve` restores the
default. It attenuates coherent diagonal staircase corners, preserves flat
areas, straight aligned edges and fine alternating detail, and keeps the
native-resolution HUD outside the filter. At 85% it replaces the existing
linear blit; at 100% it requires a full-resolution color/depth target and
an extra fullscreen draw. Low detail and the SDL fallback are unchanged.
This is a spatial filter, not temporal AA or recovered subpixel geometry;
physical-device cost and image quality are not yet validated.
One original generated 256x256 RGBA texture packs periodic grass, gravel,
stone masonry and bark patterns into separate channels, with mipmapping and
repeat sampling. Per-face planar UVs, material IDs and roughness enable varied
surfaces with an original procedural fallback. The native build also
packages compact CC0 gravel and mossy meadow materials, with
RGB albedo, normal/occlusion detail and gravel roughness, and
independent procedural fallbacks when either asset is unavailable.
See [native asset provenance](engine/assets/README.md).
Optional sharper High-tier shadows: `--high-shadow-resolution` requests a
2048 × 2048 light map instead of the default 1024 × 1024. The 512 × 512
reduced-detail tier and shadows-off behavior are unchanged. This is an
explicit quality/cost tradeoff, not a free performance upgrade; the
larger live map and optional retained color/depth cache use four times
their original texels. Unsupported or failed optional live allocations
fall back to the standard resolution. Use `--standard-shadow-resolution`
to select the performance default explicitly. The benchmark and smoke
reports state the actual active resolution. No physical-device speed
claim is made.
Optional ground texture filtering: `--terrain-aniso 2|4|8|16` enables
bounded anisotropic filtering for the loaded road and meadow color/detail
textures and their shared procedural ground relief when the active GLES
context advertises support. Both relief variants use the same filtering so
the independent Earth channels stay consistent. This preserves
mip sizes and draw counts, but sampling cost is device-dependent. Omit the
option (or specify `--terrain-aniso 1`) for trilinear filtering; unsupported
contexts retain the original material. On the title screen, tap the
Terrain Filter row, press F6, or press the gamepad right shoulder to
cycle the distinct available levels. F6 and right shoulder also work in
play, without restarting or changing simulation. Returning to 1x
actually restores the original sampler settings. The title row shows
the verified effective setting; unsupported contexts are disabled.
The default remains 1x and the CLI sets an initial override. Changes
are applied once per selection, not per frame. Startup and transition
output report the cap, applied value, texture count and verification.
Use `--terrain-filter-cycle-smoke` for a real same-pose 1x to 4x to 1x
framebuffer restoration test on supported or unsupported GPUs.

For visual or timing comparisons, `--no-photo-ground` disables gravel and
`--no-photo-meadow` disables mossy meadow. Use both to restore the original
procedural terrain materials. The high preset uses a denser original
instanced grass pass on GLES3 or a verified GLES2 instancing extension,
with spatial LOD, root/tip shade and fixed-tick wind. Unsupported contexts,
medium/low and SDL retain their previous bounded grass geometry. Use
`--no-dense-grass` for that legacy comparison, `--no-grass-cache`
to force instance uploads for an identical-geometry benchmark, and
`--no-ground-cover` to disable both grass-detail paths. Trees use an original
branched, nested-lobe tree kit with a fixed compact shadow representation;
`--legacy-trees` restores the earlier kit, and `--full-tree-shadows` selects
the detailed high-tier shadow casters for the new kit. Original boars now
use a rough directional coat with continuous profile pigmentation, a
curved ivory tusk mesh and staggered dorsal bristles at high detail.
The coat reuses the existing packed texture without another sampler;
medium and low retain the simpler silhouettes. `--legacy-boars`
restores the earlier geometry and leather shading for reference.
The nearby original broadleaf trees have three coherent seeded forms:
taller narrow crowns, broad lower crowns and asymmetric spreading
crowns. One continuous load-time deformation applies to their solid
meshes, leaf cards, all detail tiers and independent shadow casters.
Root contacts are unchanged; inverse-transpose normals and remapped bark
coordinates preserve lighting and physical texture scale. No extra faces,
textures or draw calls are required. `--uniform-tree-crowns` restores the
previous forms; `--varied-tree-crowns` selects the new forms.
At the smallest projected woodland tier, two-triangle vertical cards use
eight directional color and normal views per original tree variant,
baked from the mid-detail meshes during GPU initialization. Coverage-
premultiplied mipmaps and world-space lighting preserve the silhouette
without additional world-shader samplers. The cards approximate depth
at the tree center and quantize viewing angle; near and medium woodland
remain real geometry. `--no-forest-impostors` restores the ultra geometry,
`--full-forest-lod` restores the earlier full distant meshes, and unsupported
or failed atlas initialization retains the original mesh path.
High detail uses original twenty-face verge wildflowers with tapered
stems, a connected raised pollen cap, tilted flared petals and coherent
cream, gold and violet families across the existing clusters. The old
triangle budget and material counts are retained, with shared planar
diagonals and no new shader, collision or shadow casters.
`--legacy-flowers` restores the earlier flower meshes; `--economy-flowers`
selects this version, while `--refined-flowers` and `--adaptive-flowers`
retain their separate higher-cost paths.
High-detail stitched scenic hills use angle-weighted normals of their
actual triangles, blended with a small amount of the analytic slope normal.
The shared grid samples keep illumination continuous across coarse/fine
ring joins and the original playable boundary. Geometry, UVs, vertex
colors, baked sky visibility, placements and shader work are unchanged.
`--analytic-hill-normals` restores the earlier analytic normals; the
lower presets and legacy landscape retain their previous paths.
High-detail original gate architecture uses closed splayed window recesses
instead of overlay ornaments, individual chamfered arch blocks, and a
continuous recessed mortar bed. Dressed stone uses the existing packed
material noise rather than a second set of painted brick joints. Exposed
shaft panels retain the CC0 photo facing; the low and medium presets
retain their existing simpler gate. `--legacy-gate` restores the earlier
high-detail mesh for direct visual and timing comparison. The optional
`--sloped-tower-trim` replaces 180 box triangles with 180 shaped triangles
(144 sloped) for dressed-stone plinths, corbels, bands and tapered merlons.
Their original envelopes, shaft openings, arch, stone-facing ranges and
simulation are retained. The two triangles of each sloped trim face now
share one exact plane normal and UV projection, making their diagonal
vertices index-identical without softening edges. `--split-trim-normals`
restores the older per-triangle calculation for comparison. `--box-tower-trim`
(or `--legacy-trim`) remains the default pending equal-speed evidence. `--dressed-trim` selects
the more expensive multi-ring architectural option.
The original adventurer now uses separate woven fabric, tanned leather
and weathered forged-steel materials from the existing mipmapped noise,
with a raised breastplate ridge, layered pose-following pauldrons and
curved hip lames with local UVs, plus an open bronze buckle at high detail. Lower presets retain the simpler
silhouettes and material grain where texturing is enabled. `--legacy-player`
restores the previous geometry and material assignments for comparison.
The imported original head uses an optional load-time swept scalp treatment:
existing hair vertices are gently raised into coherent locks, with baked
warm crest pigments and geometry-following normals. The open hairline
remains exact, with no extra faces, UVs, textures, shaders, or frame work.
`--legacy-imported-hair` restores the original validated CC0-derived scalp.
The original armor also uses baked material-specific pigment on the
existing cuirass, boot uppers and fitted greaves: darker recessed metal,
warmer binding and burnished rims, toe and heel contrast. The geometry,
UVs, brass fasteners, sole and all shader work are unchanged.
`--legacy-armor-pigment` restores the earlier tones; the new authored
pigment is selected once before static local meshes are cached.
The high-detail original player uses a cached sculpted face with a
continuous jaw, cheek, nose bridge and eye sockets, skin-toned eyelids,
irises and a continuous cropped hair shell. These remain in the same
indexed actor batch; medium and low retain their existing meshes.
`--legacy-head` restores just the former head for direct comparison.
The environment and dynamic actors now use material-specialized variants
of the same native fragment source. The environment skips crafted actor
surfaces; actors skip world terrain/photo/relief dispatch and keep the
same normal lighting, shadow sampling, and haze. This needs no extra
world sampler, geometry upload or draw calls. `--unified-material-shader`
selects the full reference shader; if specialization cannot link, the
client automatically falls back to that unified path.

Static shadow geometry now uses an independent, position-only 16-bit
index buffer when its exact expanded triangle stream can be reconstructed
with fewer stored bytes. This applies to the low, high and scanned-rock
caster variants, both cached static-shadow baking and full shadow draws.
Triangle order, winding, floating-point position bits and shadow quality
are unchanged. The original expanded buffer remains the fallback for
unsupported/failed allocation, nonfinite or oversized input, or no actual
storage saving. The automatic default selects indexed casters on GLES3
when static caching is requested. GLES2 and explicit no-cache mode retain
arrays by default because software full-raster measurements were slower
on average. Runtime cache allocation failure can still use full indexed
raster. Use
`--legacy-static-casters` to compare against the expanded reference, and
`--indexed-static-casters` to select the packed path explicitly. The
benchmark reports total immutable caster storage before/after. With the
current first-floor assets all three position streams fit: 1,189,152 to
478,104 bytes (59.8% less immutable caster storage). This is a memory/vertex
reuse optimization, not a guarantee of physical-device FPS.

The surrounding original lowland hills use a high-detail scenic mosaic
pigment (`--scenic-mosaic`) with connected cooler damp hollows, transitional
green growth, and warmer drier grasses. The field uses shared static
vertex colors and a bounded slope, elevation, and distance envelope;
the playable-square seam and outer mineral watershed remain unchanged.
It adds no vertices, textures, shadow casters, shader samples, or draw
calls, and existing indexed static payload size is unchanged. Every
shared grid color is evaluated once at scene construction.
Use `--legacy-scenic-pigment` for a direct color comparison; low presets,
legacy landscapes, and scenery-off remain unchanged.

The high-detail original meadow includes a bounded flat color grid for
wet/dry grass and woodland litter, shared with the instanced vegetation
palette. Shorter, drier grass borders the road. A narrow irregular gravel
verge blends the existing CC0 diffuse, normal, roughness and occlusion
maps into the grass only where both high-tier textures are available.
The rest of the meadow retains its existing fade and shader samples;
there are no new textures or draw calls, and static shadow geometry and
playable boundaries are unchanged. `--legacy-meadow` restores the previous
color grid, grass instances and shader path for direct comparison.
High-detail original broadleaf trees have a connected, lobed root flare
that joins the next tilted trunk ring exactly. It replaces overlapping
root pipes with 70 triangles instead of 80 and keeps the same crown
anchors, cards, medium/low trees and compact shadow proxy. The visual
roots do not add collision. `--legacy-roots` restores the previous near
trunk and root mesh for comparison.
Near high-detail original tree bark uses the CC0 Bark Brown 02 photo
surface. Per-face chart tags keep the planar UV and tangent normal
aligned on curved trunks and roots; color/relief fade into the original
procedural bark with distance. The existing tree batch uses a dedicated
material variant and temporarily reuses the two photo texture units.
No extra geometry, simultaneous sampler or draw call; lower presets,
distant forest and missing/invalid asset paths retain procedural bark.
`--no-photo-bark` restores the earlier material for comparison.
The original instanced grass blades now use shared authored root,
bend and tip normals. Their directional diffuse and subtle transmitted
light are evaluated per vertex with nonuniform instance scale, yaw and
the existing wind shear. Each blade receives stable pigment variation
and a slightly warmer tip. Template positions, instance records, patch
bounds, shadow samples and draw counts are unchanged; only 1,200 bytes
of extra static template data are needed. `--legacy-grass-light` restores
the earlier upward-light calculation, also used if the optional shader
cannot link.
The actor profile builder reuses exact circle samples for the 6-, 10- and
12-sector rings, including ridge and coat shading factors. The cached
and reference paths produce byte-identical indexed geometry and the
same SDL triangles across the 96-pose movement/attack grid.
`--uncached-profiles` selects the reference. Use
`--mesh-benchmark 2400` for a bounded headless ABBA comparison of the
actual actor mesh generation at both detail tiers; this excludes the
window, simulation, GPU and presentation.
The GPU path
is a foundation for richer materials and lighting, not final art;
claims require profiling target devices. 120 FPS is a target
(8.33 ms total frame budget), not a verified universal minimum. The settings
default to a 120 FPS cap with VSync requested, subject to display/backend.
Use the native executable's `--smoke --profile` or `--touch-smoke --profile`
for reproducible offscreen test-path metrics, not representative device benchmarks.
GL smoke tests include a real color/depth framebuffer readback with near/far
triangles submitted in both orders, a material-on/off readback and lit versus
shadowed receiver samples for both shadow quality levels, actual cache
reuse and invalidation, compact HUD blend readback, and an indexed-versus-
expanded triangle framebuffer comparison. For example, on Linux with SDL's offscreen driver:
```sh
SDL_VIDEODRIVER=offscreen ./build/cardinal/project-aincrad --gpu --smoke --profile --screenshot field.bmp
SDL_VIDEODRIVER=offscreen ./build/cardinal/project-aincrad --gpu --touch-smoke --profile
SDL_VIDEODRIVER=offscreen ./build/cardinal/project-aincrad --software --smoke
./build/cardinal/project-aincrad --input-edge-smoke
```
The input-edge diagnostic needs no window or physical controller: it checks
synthetic SDL events against the fixed-tick simulation; it does not measure
physical device latency.
GL profile mode synchronizes GPU work before presentation to measure completed
frame work; normal gameplay does not introduce this synchronization.

### Native frame cadence benchmark

Run a warm, fixed-preset, deterministic scene benchmark separately from smoke.
For a physical desktop GPU, first measure uncapped rendering headroom, then
repeat with normal VSync and a 120 FPS cap:

```sh
./build/cardinal/project-aincrad --gpu --benchmark 1200 --benchmark-warmup 240 --benchmark-size 1920x1080 --scale 100 --benchmark-cap 0 --benchmark-no-vsync
./build/cardinal/project-aincrad --gpu --benchmark 1200 --benchmark-warmup 240 --benchmark-size 1920x1080 --scale 100
```

`--benchmark` accepts 60–3600 measured frames, with 30–600 warm-up frames
(default 60), a fixed 240-tick route repeated from a clean synthetic session and
one 60 Hz simulation step per rendered frame. The requested window size is
bounded to 640–3840 × 420–2160; actual drawable and scene resolutions are
reported. The cap defaults to 120 (0 uncapped), requested VSync defaults on,
and `--benchmark-touch` enables touch UI for a same-route comparison.
The existing `--scale 70|85|100` and renderer toggles (including `--no-photo-ground`, `--no-photo-meadow` and `--no-dense-grass`) stay fixed throughout
the run. Resize/minimize/quit abort the benchmark rather than combine presets
or silently report a partial successful result. Smoke, screenshots and
`--profile` cannot be combined with benchmark mode.

Results report full loop cadence (including polling, present and cap),
CPU simulation, mesh and draw submission, present-call wall time, and optional
GLES timer-query elapsed render time. Each reports count, mean, p50/p95/p99;
cadence also reports percentage of frames over 8.33 ms. GPU queries are
asynchronous, bounded and optional: incomplete, unavailable or disjoint
timings are explicitly identified, never assumed zero. Disable query overhead
with `--benchmark-no-gpu-timer`. The route permits repeatable scene comparisons,
not real-time simulation performance during lag or physical display scan-out.
Use the same preset, route count, warm-up, resolution, driver and presentation
settings when comparing commits. Real-hardware, long-run and representative
floor-scale tests are required before claiming sustained 120 FPS.

Optional offscreen integration regression (not a hardware qualification):

```sh
python3 engine/tests/benchmark_integration.py ./build/cardinal/project-aincrad --gpu
```

SDL touch, mouse and controller event paths are implemented but actual iOS/Android
packaging and controller-device validation are pending. No mobile build is
claimed until tested on a real supported device.

## Lore reference catalog

`game/assets/LORE/aincrad-floors.json` contains an ordered entry for every floor
1–100. Each lore fact records a source, continuity and verification level;
undocumented fields remain unknown. This is not a finished playable 100-floor
world or an assertion that all 100 floors have published descriptions. The
anime's original SAO game ends on floor 75; later and alternate continuities
have additional references with separate tags.

New implementable content should use original art, dialogue, quests, models,
music and level design. Short factual source references are not a license to
reproduce protected material. Licensed assets can be integrated if supplied
and authorized. See [development plan](docs/ENGINE_ROADMAP.md).

## Existing browser prototype

```sh
npm run start:web
```

Open <http://localhost:8080/game/web/>. For local-only testing, instead run
`python3 -m http.server 8080 --bind 127.0.0.1`. The browser prototype includes
movement, combat, NPC/merchant interaction, inventory, quest, and local save
systems. It is not a multiplayer server. Controls: WASD move, Shift sprint,
Space jump, mouse orbit/zoom, click attack, B guard, Shift+D dodge, E interact,
I inventory, Q journal, F5 save, F9 load, R respawn.

## JavaScript tests

```sh
npm run test:unit
npm test
```

Both documented commands preserve the checkout's existing saves. Persistence
and smoke tests work only in unique temporary asset fixtures and clean up those
fixtures; direct invocation of the persistence test is also isolated. These
are logic tests, not graphical validation. Never run the legacy engine entry
point directly against a checkout with important local saves.

## Repository layout

- `engine/`: dependency-free C++17 native runtime foundation, tests and CLI
- `game/assets/`: legacy content plus separately sourced lore index
- `game/web/`: existing browser vertical slice
- `game/src/logic/javascript/`, `game/src/logic/cpp/`: previous gameplay prototypes
- `game/tests/`: safe JavaScript tests
- `native/`, `unreal/`: legacy experiments preserved for comparison; not the new engine
- `docs/ENGINE_ROADMAP.md`: architecture, delivery gates and coverage limitations

The previous top-level CMake project builds the legacy C++ library and optional
SDL visualizer with third-party dependencies. Its historical integration notes
and completion summaries describe earlier experiments, not current release status.
