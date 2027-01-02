# Native RPG development roadmap

## Goal and constraints

Build an engine-free cross-platform RPG with a source-informed Cardinal-style
system design, a robust solo campaign and eventually authoritative public and
private servers. The 100-floor registry is a boundary, not a completed world.
"AAA" is a long-term target; quality is measured by playable testable milestones.
Do not promise maximum performance on literally every device: establish
minimum specifications, profile real workloads and scale fidelity.

## Milestone 0: foundation (implemented)

- Standalone native C++17 core, no commercial engine or graphical dependencies.
- Stable floor IDs 1–100 and sequential boss-clear gating. A field/event/quest
  boss is not a floor-clear event. An encounter authority layer is still needed.
- Immutable session rules: solo/private choose permadeath; public always on.
  Character retirement is an irreversible logical state for that character,
  not filesystem deletion. Server-side persistence and reconnection must enforce
  this in future; the current simulator is not a networked game.
- Skill proficiency independent of level, capped at 1,000; skill slots at player
  levels 1 (2), 6 (3), 12 (4), 20 (5), then each ten levels. Storage-item
  preservation is represented as a policy flag, not implemented inventory.
  Original provisional experience curve; precise canonical formulas remain
  unknown unless supported by the source.
- Fixed-step tick clock with capped catch-up; validated video and audio settings
  data (resolution, scaling, quality, frame cap, VSync, window mode, field of
  view, sensitivity, inversion, subtitles, channel volume). These settings are
  not wired to a renderer/UI yet.
- Source-tagged lore catalog and data validation, no fabricated canon.
- Test isolation with synthetic sentinel saves and failure cleanup.

## Milestone 1: playable native vertical slice (initial solo test implemented)

The SDL2 native client now provides a title menu and a third-person original low-poly solo field test with movement, orbit camera, sprint, melee targeting, three enemies, health, defeat, respawn policy and a clear condition. Tested via an SDL offscreen window, synthetic key events, visible frame capture and deterministic clear-path test. Multiplayer choices only preview unavailable server modes. Next, implement a platform window/input abstraction (small OS/platform libraries are
acceptable, not a game engine), renderer backends (evaluate Vulkan, D3D12 and
Metal according to target), scalable scene representation and camera; a small
original first-floor zone with movement, collisions, combat events, target
selection, enemy navigation, items, equipment, NPC interaction, save/load,
menu and remappable controls. Add music/audio system using original or licensed
sounds only. Build debug and optimized Linux/Windows first, test with a real GPU;
track macOS and mobile backends separately. Console ports require dev kits/SDKs
and platform access; VR requires an additional tested rendering/input layer.
No existing engine is required to launch the new core.

## Milestone 2: data-driven game systems

Use stable versioned IDs and validated content manifests for items, crafting,
skills, sword skills, weapon proficiencies, elemental/status effects, quests,
encounters, NPCs, locations and floor traversal. Store numeric tuning separately
from canon observations. Add reproducible combat math tests, deterministic
simulation where practical, inventory/quest transactions and atomic local saves.
Build the first major boss as a full vertical slice, then scale floor production
with designer tooling, streaming, authored encounter patterns and unique original
assets instead of duplicating a template. Retain undocumented/candidate-only floor IDs without building them. Only
expand documented floors after the visual gate. Never pretend a procedural
map is official canon.

## Milestone 3: multiplayer

Separate headless authoritative simulation from client presentation. Design
validated commands and versioned snapshots, fixed tick simulation, entity IDs,
prediction/interpolation and bounded queues. The public server enforces
permadeath independently of client settings. Private hosts can choose the rule
at world creation; no changing policy to resurrect a retired character.
Persist retirement tombstones and death transactions durably, handle disconnects
and duplicate packets idempotently, isolate worlds/accounts. Authenticate and
authorize actions, use established audited transport/protocol libraries rather
than custom cryptography, and implement moderation, abuse prevention, rate
limits, observability, backups, recovery and load testing. No real server,
billing, public exposure or deployment is included until explicitly configured.

## Milestone 4: scaling and quality gates

Content streaming, asset budgets, asynchronous loading, LOD, culling, batched
rendering, SIMD only where profiled, pooled long-lived allocations, compact
entity component storage where useful, measured network replication and
frame-time percentiles. Define device tiers with video presets and memory/
battery budgets. Test Windows/Linux/macOS and actual target GPUs before
claims; test mobile separately. Build reproducible CI, sanitizers, unit/
integration and replay tests, dedicated server stress tests, release artifacts
and migration tests. Measure rather than assert "most optimized."

## Lore provenance

The catalog indexes every Aincrad floor but the source does not fully document
100 playable levels in the anime or novels. It stores concise factual metadata
and source URLs; separate continuity tags distinguish original SAO, Progressive
novels and Ordinal Scale references. Secondary candidates need direct
verification; unknown facts stay absent. Do not distribute copyrighted
illustrations, recordings, distinctive music, copied writing or maps from
protected editions. Keep the public GitHub repo source-focused with original
assets and licensed content only.


## Cross-device input and performance target

Mobile, laptop and desktop are explicit target classes. Integrate responsive menus,
large normalized multitouch controls (independent move/orbit/action ownership),
keyboard/mouse and standard controller controls, including focus-loss reset and
deadzones. Add customizable remapping, touch safe-area handling and real iOS/
Android build packaging with supported SDKs/device tests before claiming ports.

Target 120 FPS on capable high-refresh systems: total frame budget 8.33 ms.
Display refresh, power limits, GPU and content load constrain actual FPS.
Current SDL prototype has a new shader-based GLES2-compatible depth renderer:
static world VBOs, streamed dynamic models, directional/hemisphere lighting,
distance fog and a scaled color/depth framebuffer with a native-resolution
batched overlay. Known software GL defaults to the original SDL CPU fallback.
Both support cached terrain, reusable per-frame buffers and 70/85/100% scene
scale. The GL backend now has an original packed procedural surface texture,
periodic UVs, mipmapping, explicit surface types and roughness, plus simple
terrain silhouettes, foliage and an original segmental stone arch. High and
medium use surface detail; medium and low use simplified meshes. The playable
geometry is still bounded and flat; surrounding hills are visual only. Original
procedurally assembled character and creature meshes have smooth analytic
normals, object-local surface coordinates, reusable indexed sphere samples,
and independent presentation-only fixed-tick movement and damage-triggered
poses. These are still not final authored art. The dedicated world, sky, blit, shadow and UI shader programs avoid
processing irrelevant vertex attributes and shader modes. The directional shadow
pass uses a fixed test-field light projection, explicit static caster meshes,
a shared streamed dynamic mesh, portable RGBA8-packed depth and 16-bit depth
renderbuffer, low/medium/high quality, slope-corrected PCF and edge fade.
The shadow map is reused only if each dynamic caster stays within one fifth
of a light-space texel from the last rendered map; static tier changes and
movement beyond that tolerance invalidate it.
Decorative distant terrain and grass receive shadows but do not cast them in
this specific flat-field test. Frustum-aware and large-world shadow design
remain future work. Next add physically motivated material shading, normal
maps, authored mesh and animation assets, dense foliage, terrain chunks, LOD, culling and
measured resource budgets. Profile frame
work including presentation, median/p95 and CPU/GPU timings at each hardware tier;
avoid overclaiming from cloud/offscreen runs. Increase detail only after
establishing actual performance headroom. Keep graphics quality, frame cap,
render scale and VSync user-adjustable; adaptive controls should not change game
simulation or server authority.

## Visual production gate

Black Myth: Wukong is an aspirational reference for the visual quality bar,
not a source of assets. First develop an original lighting/material/animation
pipeline and measure on target hardware. No claim of equivalence or 120 FPS
until real scene evidence supports it. After approaching that bar, expand
documented canon floors at large scale using streamed terrain, LOD and original
details that are explicitly distinguished from known facts. The 100 immutable
registry IDs remain, but undocumented/candidate-only floors stay unimplemented;
source limitations are not permission to invent canon.

### Initial depth-renderer measurements

Development machine: Linux, Mesa 25.0.7 llvmpipe (CPU software GL), offscreen
960x600, scripted 146 sampled gameplay frames. Full frame work including present
and explicit GL completion (excluding cap delay): required GL median 47.18 ms,
p95 90.49 ms; automatically selected SDL software fallback median 23.77 ms,
p95 35.42 ms. GL mesh preparation median 0.022 ms; static mesh transformation
and clipping/sorting no longer run on the CPU per frame. Software GL is not a
discrete/real mobile GPU benchmark, and neither backend meets the 8.33 ms target
on this machine. Both keyboard and multitouch smoke paths, scaled color/depth
target, and the two-order depth occlusion readback passed. Do not interpret
these results as an actual hardware performance gain.

### First material and landscape pass

On the same software-only Mesa offscreen environment, the textured high
preset's scripted GL run measured median 60.77 ms, p95 99.40 ms including
completed GPU work and presentation. The mixed 85-to-70% touch run measured
median 53.99 ms, p95 80.02 ms. Automatic SDL software fallback at 85% measured
median 21.69 ms, p95 35.44 ms. These are not hardware-GPU results and not evidence
of a 120 FPS minimum; the fuller scene costs more software rendering time.
Periodic texture generation and material/depth framebuffer readbacks are tested.
Horizontal glyph runs replace individual pixel rectangles; same-scene keyboard
and touch captures were pixel-identical before and after this change.
Retain the scalable presets and profile material, shadow and geometry passes
on a physical GPU before increasing budgets further.

### First directional shadow measurements

Linux Mesa llvmpipe offscreen (CPU software GL), 960×600 scripted high preset:
88.92 ms median / 133.41 ms p95 with shadow maps, versus 56.61 / 82.63 ms
with `--no-shadows` on the same build. The GLES 2.0 software context's
85-to-70% touch path measured 49.26 / 86.01 ms; automatic SDL fallback
22.36 / 33.99 ms. None proves a 120 FPS hardware target. The scripted moving
encounter updated the map 154 times, reusing zero; the explicit paused-caster
test exercises reuse and invalidation without claiming a performance gain
during continuous movement. At the captured scene, over 14,000 world-region
pixels changed by more than 15 color levels with shadows enabled; the lit
and shadowed test receivers are verified by actual GL framebuffer readbacks.
Profile a physical GPU, shader variants and static/dynamic caster budgets
before increasing shadow quality or world scale.

### Animated model pass

Presentation-only fixed-step poses follow actual actor displacement; walking
cycles are distance-driven and fade to idle, heading follows movement, and
the sword recovery swing faces the observed damaged target. Rounded original
models use cached indexed unit samples transformed once per part, inverse-scale
smooth normals and object-local UVs. A two-pass comparison of the same scene
before/after indexing was pixel-identical. Mesh preparation median on the
software machine changed from 0.463 to 0.330 ms in that comparison; cloud
timings vary and are not target hardware results. The finished model pass
measured 106.58 ms median / 170.59 ms p95 on forced high software GL, with
0.338 ms median mesh preparation, 62.68 / 122.65 ms on the mixed medium/low
GLES2 touch path, and 25.34 / 40.47 ms on automatic SDL software fallback.
The new models increase geometry cost. Keep performance presets, seek actual
GPU measurements, and move static part topology to reusable GPU buffers or
a hardware-supported instancing path before scaling character complexity.

### Dedicated render-program performance pass

The world, depth-only position, sky, scene blit and overlay have separate
GLSL programs. They share light projection code, while UI and shadow draws
enable only required attributes. Static shadow casters and UI vertices are
12 bytes each instead of the 56-byte scene vertex; the fullscreen quad is
a static 48-byte VBO rather than an uploaded scene-vertex array every pass.
Actual framebuffer tests exercise material, depth, shadow, cache and alpha
blending behavior.

Paired Linux llvmpipe software-GL runs with the same 960×600 high-quality
scripted scene: original combined program median 103.72 ms / p95 137.89 ms;
dedicated programs 85.22 ms / p95 117.32 ms (about 18% lower median in this
pair). A separate run measured 78.70 ms median / 115.33 ms p95. The same
captured scene differed by mean absolute 0.022/255 RGB intensity; only
8 of 576,000 pixels differed by more than one color level. No-shadow
high preset measured median 48.25 / p95 78.22 ms; GLES2 medium/low touch
49.70 / 82.40 ms; automatic SDL fallback 20.80 / 34.46 ms. Software
rendering and scheduling variation limit inference; these are not
physical-GPU results or a verified 120 FPS minimum. Dynamic actor geometry now emits shared transformed vertices and bounded
16-bit indices directly, with topology-upload caching and index-aware shadow
cache invalidation. This avoids CPU triangle expansion for GL while retaining
the same SDL fallback and appearance. Larger future scenes must shard
batches before exceeding the GLES2 index bound. Static terrain is now grouped
into 16 m spatial cells with triangle-extent AABBs, and actors carry individual
bounds and contiguous ranges; camera clipping skips wholly outside ranges and
merges contiguous accepted ranges into fewer draws. The six-plane test matches
the native camera clip volume, with a conservative numerical margin. The
shadow pass deliberately uses all casters, not camera visibility. The same
spatial ranges drive the CPU fallback. Next add distance/LOD selection and
look at more detailed physically motivated materials and authored assets.

### Direct indexed actor geometry

A native GLES2 draw-elements path now emits each transformed smooth part
sample once and uses bounded 16-bit indices. The index buffer changes only
when its exact sequence changes, and the shadow cache key includes topology.
The expanded and indexed same-scene screenshots were pixel-identical, as
was the dedicated framebuffer test. During the high-preset scripted encounter
the final dynamic scene used 3,478 vertices and 11,400 indices instead of
11,400 expanded vertices (194,768 rather than 638,400 vertex bytes per frame;
22,800 index bytes only on topology changes). Across 154 scene renders,
two topology uploads and 152 reuses were observed.

Paired offscreen llvmpipe software GL runs: expanded 77.62 / 111.67 ms
median/p95 full work, indexed 74.49 / 120.34 ms; mesh preparation median
0.304 to 0.138 ms and p95 5.44 to 1.59 ms. A separate indexed run was
75.69 / 103.25 ms. End-to-end timing variation does not establish a p95
improvement; the vertex and topology bandwidth savings are deterministic.
No-shadows 49.90 / 73.44 ms; mixed 85-to-70% GLES2 touch 50.88 / 88.33 ms;
auto SDL fallback 18.12 / 29.03 ms. This remains a development-machine,
software-only benchmark, not a physical-GPU 120 FPS result.

### Conservative spatial visibility pass

The 16 m cell ranges are built once from complete triangle extents; actors
recompute bounds from their presented geometry. No camera-visibility filter
is applied to the light pass. A/B captures with culling on/off were exactly
pixel-identical for the straight and rotated GL camera and SDL software
camera; grouped GL scene also matches the previous ungrouped capture.
In the high preset straight view the final static vertex submission dropped
from 14,373 to 10,089 (about 30%); rotated view from 14,373 to 10,128, with
actor indices reduced from 11,400 to 8,232. On low-tier touch the static
submission was 3,228 of 6,138. In the current tiny scene culling can increase
draw-call count (10 versus one for the straight view), so larger-world
batch size, LOD and multi-draw strategies need real profiling.

Paired Linux Mesa llvmpipe, 960×600 software-only: straight GPU median/p95
83.37 / 125.91 ms without culling, 82.36 / 118.12 ms with culling; orbit
92.08 / 139.91 ms without, 83.72 / 119.15 ms with. Explicit SDL fallback
at 85% 23.93 / 37.47 ms without, 21.08 / 31.24 ms with. Mixed GLES2 touch
46.28 / 83.35 ms. These are not physical-GPU or 120 FPS results, and the
tiny scene is not a floor-scale stress test.

### Mip-filtered terrain and masonry relief

High quality now adds original signed surface-height gradients for grass,
compacted earth with rounded irregular pebbles, masonry, and bark. CPU
authoring generates two 256 × 256 RGBA repeat textures; each packs two
material-specific UV slopes. Wrapped central differences and neutral-128
encoding let the GPU filter and mip the signed data. The additional full
mip chains consume about 683 KiB of uncompressed texture storage. The
world program chooses one relief texture for the material, projects its
gradient onto the same dominant-axis world UV plane used by the mesh,
and perturbs the shading normal. Geometric normals still drive the shadow
map's receiver bias/visibility and silhouettes remain unchanged. A restrained
palette variation differentiates dry grass, gravel, stone and bark. This
does not simulate geometry displacement, parallax or physical self-shadowing.
Actor spherical UVs and foliage are deliberately excluded.

The medium and low settings skip relief; `--no-material-relief` restores
the prior high shading for A/B comparisons. The high-disabled and the
medium captures were pixel-identical to their respective previous builds.
The high-enabled capture averages a 2.41/255 absolute RGB difference across
the frame with 169,500 pixels changing by more than five color levels.
Actual framebuffer readbacks isolate normal relief from color variation
for all four surfaces, leaving flat material exact. CPU tests verify
determinism, tile periodicity, signed neutral encoding, and wrapped slopes.

Measured 960 × 600 Linux llvmpipe CPU-only high scene: old shader median
78.50 ms / p95 111.91 ms; new shader disabled 81.55 / 124.08; new
relief enabled 97.49 / 147.08. This is a real cost on software rendering,
not a physical GPU benchmark. Medium paired old 80.08 / 112.11 and new
71.44 / 92.49 ms, subject to timing variability. Forced GLES2 touch
55.22 / 99.71 ms; SDL fallback touch 26.06 / 36.11 ms. The next step is
to reduce high-tier fragment costs and add genuinely richer foliage,
silhouettes, and terrain assets. The current scene remains primitive
stylized art, far from the intended fidelity/120 FPS quality threshold.

### Original broadleaf tree kit and bounded environment tiers

The old conical distant scenery and three simple canopy spheres are replaced
by deterministic crooked trunks, tapering branches, root flares, asymmetrical
smooth-normal crown clusters and opaque leaf fringe geometry. Near high,
near low and distant backdrop trees share the central trunk/crown design,
with budgets of 500 / 124 / 88 triangles respectively; the high leaf fringe
uses 216 triangles and does not enter the shadow pass. The other tree
surfaces cast ordinary depth-tested shadows. Distant roots are positioned
on the actual rendered terrain triangles rather than the continuous height
formula. These remain decorative trees, not new collision or canon content.
This is region/preset selection, not a runtime distance-transition system.

A separate deterministic original 256 × 256 repeat canopy texture (about
341 KiB including uncompressed mip levels) represents overlapping tapered
leaves and fine veins. Textured quality tiers sample it instead of grass
texture for crown shells. It is opaque; the real fringe supplies the
silhouette without alpha-cutout overdraw. A framebuffer test verifies
canopy texture variation independently of the other materials. The pure
flora unit test checks finite non-degenerate geometry, unit normals, UVs,
seed reproducibility/variation, tile periodicity and triangle/shadow budgets.

Paired Linux llvmpipe software-only 960 × 600 high scene: before 84.37 /
118.67 ms median/p95; after 79.58 / 117.50 ms; runs vary substantially,
so do not infer a speed increase. Submitted static vertices increased from
10,089 of 14,373 to 18,864 of 26,526; the rotated scene submitted 20,691
and rendered 99.43 / 143.98 ms. Orbit culling enabled/disabled captures
were pixel-identical. Forced GLES2 touch 49.51 / 93.46 ms; SDL fallback
touch new 18.69 / 42.48 versus old 30.57 / 42.00 ms, also variable.
Neither physical GPU target nor AAA quality is established. This palette and
geometry are still stylized; future runtime projected-size LOD, textured
cutout/mesh foliage, dense near-ground cover, genuine terrain/character art,
and hardware measurements are needed.

### Per-tree projected-size detail selection

Each tree now has one shared enclosing AABB and contiguous vertex ranges
for its allowed detail meshes. Static terrain retains its original 16 m
spatial batches, while vegetation is culled per whole tree and selects
detail by approximate projected size using camera distance to the
enclosing bounds and actual scene render height. The high/low boundary has
155/195-pixel exit/entry thresholds; low/distant has 68/92 pixels. Per-tree
hysteresis prevents rapid tier toggles at a boundary; distance does not
depend on camera orientation. Backdrop trees never exceed the low tier
and no unused high backdrop geometry is allocated. Low preset caps
near trees at low and backdrop at distant. All tiers are cached once in
a shared static buffer, and the SDL fallback uses the same selection logic.
This is an abrupt mesh swap with hysteresis, not a cross-faded transition.

Fixed previous-preset tree geometry still drives light-pass shadows,
independent of the camera and chosen visible tier; there may be modest
silhouette differences between camera and shadow representations.
`--no-vegetation-lod` selects the old fixed quality/region meshes for
comparison without disabling per-tree culling. A new test validates
complete range bounds, projected size, viewport sensitivity, hysteresis,
tier caps, camera rotation, and culling-independent choices.

At 960 × 600, the previous renderer submitted 18,864 static vertices in
the straight view, the separated tree culling path with fixed detail
9,183, and projected-size selection 8,595 (54% below previous). The
fixed-detail capture was pixel-identical to the previous renderer.
Rotated static submissions were previously 20,691, then 13,125 with
fixed detail and individual culling, then 8,133 with LOD (61% below
previous); LOD on/off changed mean absolute RGB 0.54/255, with near
tree detail retained. Rotated LOD-enabled culling on/off captures matched
exactly. Draw calls increased, so future multi-draw or instanced foliage
and transition profiling remain important.

In a Linux llvmpipe CPU-only pair, original high straight median/p95
101.56 / 145.44 ms, new fixed detail 82.44 / 155.75, LOD on
81.98 / 110.73; rotated fixed 84.95 / 115.74, on 79.68 / 114.91.
Forced GLES2 touch 47.01 / 90.44; SDL touch fixed 24.46 / 48.06,
LOD 19.86 / 28.75 ms. Software timing varies; vertex reductions are
deterministic, not proof of a hardware 120 FPS target. The original
foliage/terrain and characters still need substantially richer artwork.

### Original atmosphere and depth-masked sky pass

A deterministic 256 × 256 RGBA repeat weather texture packs broad cumulus
density, finer variation and an independent elongated high-cloud field
(about 341 KiB with uncompressed mips). Native sky rendering reconstructs
the camera ray, with horizon/zenith gradient, a sun disk and aureole
aligned to the existing light direction, projected cloud sheets and
horizon fade. High uses two cloud samples; medium one; low gradient and
sun only. No per-pixel procedural noise loops or volumetric ray march.
The world shader uses distance-dependent exponential haze with the
matching horizon color for aerial perspective. The sky is a simple
directional appearance model, not dynamic weather or physically simulated
volumetric clouds; SDL fallback retains its cheap original gradient.

By default render sky at clip-space far depth **after** opaque geometry,
with depth testing on and writes off. This lets covered pixels fail depth
rather than running the sky shader unnecessarily. Framebuffer self-tests
verify identical first/last sky composition, the foreground triangle
survives and clouds change uncovered pixels. `--sky-first` is an A/B
diagnostic; `--no-atmosphere` restores the old sky and haze. The full
high-preset straight scene's first/last captures were pixel-identical.
The disabled capture differed from the previous build by at most one RGB
code level (mean 0.003/255). The enabled capture differed from the prior
scene by mean 3.13/255 and 91,976 pixels changed by more than five levels.
The new native unit test validates deterministic periodic weather fields;
ES3.2 and forced ES2 actual readbacks and keyboard/touch smoke passed.

Paired Linux llvmpipe CPU-only 960 × 600 high scene: old build 116.52 /
163.22 ms median/p95; new atmosphere disabled 106.06 / 149.70; enabled
sky-first 109.83 / 164.18; sky-last 106.45 / 139.90. Rotated sky-last
104.17 / 138.84; forced GLES2 mixed touch 50.19 / 97.39; SDL fallback
touch 20.71 / 30.79. Timing is noisy, and a deferred sky may avoid
shading overdraw on equipped GPUs, but no physical GPU 120 FPS minimum
is established. Original ground cover, terrain and actor models still
need substantial fidelity work.

### Spatially bounded original meadow geometry

High quality now adds 144 seeded ground-cover patches to the playable
test field. Blades are actual opaque geometry: near tuft blades have a
curved midpoint and tapered tip with root/tip color variation, while the
middle tier retains the same tuft anchors with three single-triangle
blades rather than five three-triangle blades. Each patch is capped at
300 detailed / 60 simplified triangles and includes an empty distant
tier. Stratified jitter, density variation and dry/green colors avoid a
regular grid. Patch geometry is inset outside the central road and inside
the existing area; no simulation, collision or lore changes. Blades use
their original vertex palette, largely upward diffuse normals, no fabric
texture or specular sample, receive world shadows but are not shadow
casters. Existing sparse geometry remains for distant views.

The vegetation LOD selector handles these independently, using 135/165
pixel high exit/entry and 52/68 low exit/entry thresholds; medium/low
presets skip dense patches. The GPU and SDL fallback share the selection;
`--no-ground-cover` disables the new geometry while keeping tree LOD.
Tests validate deterministic and finite nondegenerate blades, normalized
normals, patch bounds, shared high/low anchors, tier ceilings, empty
distant ranges, and display counts. Full high disabled vs previous
capture is pixel-identical, enabled mean RGB absolute difference 0.54/255
(12,198 pixels changed by over five levels). Orbit culling on/off captures
are pixel-identical. The additional high scene submitted 6,363 grass
vertices (32 low, 2 high patches) straight; 9,081 (43 low, 3 high) in
orbit. This increased draw count from 18 to 50 straight and is still
sparse, stylized vegetation, not a photoreal meadow. Runtime batching,
streaming, wind and a dedicated cutout/instanced grass renderer are future
work if measured useful.

Linux Mesa llvmpipe CPU-only timings at 960 × 600: previous high straight
116.96 / 160.91 ms median/p95; new ground cover disabled 86.09 / 109.85;
new enabled 110.92 / 159.57. Rotated enabled 105.85 / 131.42;
forced GLES2 high 103.39 / 131.66; forced GLES2 mixed medium/low touch
52.52 / 92.39; SDL high 22.34 / 38.79 and touch 20.13 / 51.14.
These are variable software measurements and confirm the high-tier
geometry/draw cost is material, not a 120 FPS hardware result. Optimize
draw batching and richer assets before increasing density further.

### Optional ordered GLES multi-draw submission

The renderer uses `GL_EXT_multi_draw_arrays` only when the current context
advertises it and the relevant entry point resolves. Disjoint camera
visible spans of the same vertex buffer are gathered into bounded chunks
of up to 256 first/count pairs or unsigned-short EBO byte offsets. The
static terrain, vegetation and indexed actors preserve their exact draw
order, geometry, index topology, culling, shading and shadow passes.
No heap allocations occur for batching; the fixed scratch arrays are
reused. One-span chunks and unsupported/disabled extension paths use
ordinary DrawArrays/DrawElements. `--no-multi-draw` selects the fallback
at runtime. Profile counters distinguish logical spans from API calls.

A framebuffer self-test draws separated ranges, skipping a deliberately
nearer green triangle; it checks identical ordinary/batched array and
index results, red depth occlusion, correct EBO offsets, and the
256+1 chunk boundary. Both extension and fallback were exercised on
Mesa; forcing its extension advertisement off via
`MESA_EXTENSION_OVERRIDE=-GL_EXT_multi_draw_arrays` led the client to
report fallback for both functions (Mesa also emitted its own override
warning). Previous renderer, extension-enabled and disabled diagnostics,
and simulated absent-extension orbit captures were all pixel-identical.

At 960 × 600 high straight, 50 static spans now require two API calls;
rotated scene 65 static spans and two actor spans require two static and
one actor API call rather than 65 and two. Identical 17,214 rotated static
vertices and 8,232 actor indices are sent. These are driver submission
counts, not necessarily fewer GPU draw operations. Paired llvmpipe
software-only rotated scene: previous build 108.22 / 139.09 ms
median/p95; new fallback 89.07 / 111.19; multi-draw enabled 82.02 /
105.37 (another enabled run 92.48 / 132.54); absent extension 95.22 /
128.35. Forced GLES2 high 104.42 / 135.25, touch 51.71 / 95.74, SDL
fallback touch 20.86 / 39.93. Full-frame timing is variable and no
physical-GPU speed claim follows from these API call reductions.

### Fitted, original actor silhouettes

Replace the round torso, limb and animal placeholder volumes with continuous
profile ring meshes. Each ring has independent transverse and sagittal
radii and sagittal offset; smooth normals use the longitudinal derivative
and angular tangent, generated seam UVs remain local, and collapsed end
poles emit only one triangle per sector. Ten/six sectors for high/other
presets keep the ring vertices indexed with fixed bounded scratch.
The original adult humanoid now has narrower head/neck, fitted layered
metal cuirass, belt, articulated limbs and boots; the original boar has
a sloping shoulder ridge, tapered rump, wedge muzzle, curved tusks and
cloven feet. These are procedurally modeled original assets, not copied
characters, physical skinning, final textured meshes or photoreal art.
Existing gait, combat, positions, health and tier selection are unchanged.

Representative full actor scene sample at smoke frames 63 and 65 is
7,554 high or 2,868 simplified triangles. A high run with one enemy
defeated ends with 5,329 vertices and 17,400 indices. The smoke tests now
validate nondegenerate indexed and expanded model faces as well as finite
positions, normal lengths and ranges. Old placeholder versus updated
high captures visibly show improved head/body proportions and distinct
wild-boar muzzle, legs and tusks. High and GLES2 touch smoke and SDL
touch fallback passed. Linux Mesa llvmpipe high smoke was 115.16 ms median
and 151.55 ms p95; forced GLES2 mixed touch was 53.13/114.71 ms and SDL
touch 30.61/56.27 ms, with other tests running concurrently. These are
synchronized correctness diagnostics, not real hardware frame budgets.

The existing smoke profiler calls glFinish before each swap, excludes
cap delay and event polling, and changes preset during touch smoke. It
cannot establish sustained 120 FPS or isolate GPU time. A dedicated
warm fixed-route benchmark should measure ordinary frame cadence,
separate CPU submission and optionally nonblocking disjoint timer
queries, report p50/p95/p99 and share above 8.33 ms, and avoid readbacks
during the measured interval. Physical target-device testing remains
required. Future higher-quality work needs materially richer environment
and actor materials, authored articulated meshes and animation.

### Normal-presentation, fixed-route benchmark

A dedicated `--benchmark N` path now warms the renderer and then replays
a repeatable 240-tick input route in a fresh in-memory solo session. It
uses the same input, simulation, pose, world and HUD render paths as
gameplay with one fixed 60 Hz simulation tick per rendered frame; measured
scene state does not depend on machine speed. One explicit quality
preset and drawable dimensions are maintained; unexpected resize or
interruption aborts the result, rather than silently mixing settings.
The requested window size, actual output/scene resolutions, active shadow
tier, renderer switches, driver, VSync request/actual swap or renderer flag,
cap and display refresh (if available) are printed. The benchmark cannot
run concurrently with smoke, synchronized profile or screenshot modes.
Recorded full-loop start-to-start distributions include polling, ordinary
presentation and requested cap delays. CPU simulation, draw submission
(which may include driver stalls), mesh preparation and present-call
duration are distinct metrics. Mean, p50, p95, p99, sample counts and
cadence over the 8.33 ms budget are reported.

For GLES, a bounded 16-object asynchronous elapsed query ring uses the
[EXT_disjoint_timer_query specification](https://registry.khronos.org/OpenGL/extensions/EXT/EXT_disjoint_timer_query.txt).
The extension, counter bits and all entry points must be supported;
poll availability before requesting a result, skip frames rather than
block on a full ring, discard GPU timing series on disjoint clock changes
and report unresolved or unavailable samples explicitly. No forced
completion, screenshot or readback is issued within the measured loop.
Query time covers render commands, not presentation or scan-out; CPU
draw time and elapsed query time may overlap and are not additive. The
GPU timer can be disabled for overhead comparisons and the SDL fallback
has no GPU timer.

Software-only example at 960 × 600, 60 warm-up, 240 measured frames,
Mesa llvmpipe uncapped/VSync off: high full-loop p50/p95/p99
67.64/234.71/340.51 ms (238/240 over 8.33 ms); medium touch
72.75/96.31/112.26 ms (240/240 over). High and medium provided 239
of 240 ready elapsed-query results; one last sample remained outstanding,
none skipped a full ring. SDL software 70% touch at requested 30 FPS cap
34.32/49.19/72.44 ms, 240/240 over budget; all three routes ended at
x=2.318, z=2.613, yaw=1.467 and one defeated enemy. These tests demonstrate
the measurement tool, not a physical GPU result or 120 FPS claim.

Unit tests cover strict option bounds, nearest-rank percentiles, budget
threshold, deterministic route, query-ring wrap, delayed results,
saturation, disjoint invalidation and unavailable entry points. Offscreen
integration verifies actual CLI errors, fixed-size scaled scenes,
same-route state, cap time inclusion, optional timer disabled and normal
GLES/SDL fallback runs. Actual forced GLES2, extension-hidden fallback,
native smoke tests and unchanged high framebuffer were verified.
Use documented commands on physical target GPUs, including uncapped
and normal capped/VSync runs on capable high-refresh displays; verify
representative floor-scale workloads and thermal stability. Shader,
geometry and environment detail work remains the immediate priority.

### Licensed gravel material and offline native asset loading

The field road now has a material from Rob Tuytel's CC0 [Rock Ground 02](https://polyhaven.com/a/rock_ground_02) texture set, rather than the
original procedural grayscale earth tile alone. The original 1K diffuse,
OpenGL normal and AO/roughness/metallic JPEGs were retrieved from the
provider's file listing with their sizes and checksums verified. The
[asset provenance and preparation recipe](../engine/assets/README.md)
include exact source SHA-256 values, transformation details and the
derived file hash. Only CC0 texture maps are used; no website images,
copied game art or canonical visual claims.

A compact versioned 256-square payload (458,764 bytes) contains RGB albedo
and RGBA normal XY/roughness/AO. The compiler-independent offline tool
verifies source hashes, filters albedo in linear color and renormalizes
filtered normals. The build copies the payload beside the executable.
The loader rejects malformed magic, length, checksum or trailing data
without allocating from an untrusted length. Missing, corrupt or disabled
assets select the original material; optional texture upload failures do
not intentionally force the whole client into software rendering. There
are no runtime network requests. Nominal texture memory is 448 KiB base,
roughly 597 KiB including full mip chains (driver packing may differ).

The medium preset samples RGB albedo at the source's 3 m physical repeat.
The high preset adds filtered signed tangent X/Y normal reconstruction,
roughness and bounded ambient occlusion. The normal changes lighting but
not receiver bias, geometry or collision; AO affects ambient light only.
Low and SDL software use the procedural fallback. The diffuse is bound
to texture unit 7 and the normal/roughness/AO map shares unit 0 with the
separate blit program; it is rebound after scene-target setup. The
GLES2 minimum eight texture units is sufficient, with no extra geometry,
tangent attribute, per-frame asset allocation or displacement. The
material is limited to horizontal Earth surfaces, not grass/masonry/actors.

Actual high screenshots visibly show stone and soil color/detail where
the road was previously tan procedural noise. The photo-enabled straight
image changed mean absolute RGB 8.12/255, with 128,267 pixels changing
by more than five codes. Previous renderer, `--no-photo-ground` and
a copied executable with no asset directory were pixel-identical.
GLES framebuffer tests isolate albedo and added detail on Earth and
verify grass stays pixel-identical across these modes; ES3.2/high,
forced ES2/touch, SDL/touch and orbit smoke passed; orbit culling on/off
was pixel-identical. Native asset tests
verify the exact file format, corruption rejection and real texel content;
offline preparation reproduced the committed binary byte-for-byte.

Same-build normal-presentation A/B, Mesa llvmpipe software-only at
960 × 600, 240-frame route after 60 warm-up, uncapped/VSync off:
photo off/on mean loop 94.49/89.14 ms, p50 65.98/22.58 ms, p95
314.76/355.16 ms; second off/on mean 92.10/107.58, p50 22.33/50.62,
p95 378.17/304.18. Elapsed-query p50 first off/on 98.54/97.09 ms,
second 106.15/112.04 ms; coverage 236–239 of 240. The strongly
variable software timing is not proof of either speedup or slowdown on
a real GPU. All runs end at the same route state. Actual medium and
low benchmark reported photo tier 1 and 0 respectively at 640 × 420.
A far more detailed meadow, terrain silhouettes and authored meshes
remain priorities. No physical GPU or 120 FPS quality milestone is
established.

### Mossy meadow material and shared GLES2 sampler layout

The original meadow and sloping decorative terrain now optionally use
ambientCG's CC0 [Ground037](https://ambientcg.com/view?id=Ground037)
2.1 m mossy-ground surface. The official 1K JPEG archive was downloaded
once, and only four exact texture maps were extracted/processed. Source
and derived SHA-256 hashes, license, and offline recreation command
are recorded in [native asset provenance](../engine/assets/README.md).
A second fixed-format 256-square payload remains independently optional
and uses the same bounded checked loader as the gravel. No runtime
downloads, engine dependencies, changes to simulated collision/terrain
or claims of canonical art.

Keep the world shader within eight GLES2 texture units: meadow RGB/AO
is packed into RGBA on unit 6; that unit is explicitly rebound to the
cloud texture before the separate sky program, including sky-first
diagnostics. Grass normal XY uses RG in a second ground-relief texture
variant on unit 3. Its BA bytes are exactly the previous procedural
earth slopes, so earth retains its independent photo or procedural
path. RGB/AO and variant nominal memory together are 512 KiB plus
mipmaps (about 683 KiB). Medium uses color only, high adds tangent XY
detail and ambient occlusion with fixed matte grass roughness. Low and
SDL fallback use the original materials. The source's roughness map
is preserved in the compact payload but not sampled for this meadow.
The sloped normal frame projects world X/Z onto the geometric surface;
normal perturbations affect lighting but not collision or receiver
bias. A low-frequency original color variation and smooth 14–36 m
view-depth blend to broad original terrain color reduce the obvious
tiled hillside look; normal and AO strength fade with photo color.
The original opaque grass blades receive a restrained matching color
grade only when meadow material is active.

Actual screenshot inspection favored a darker earthy meadow and
distant broad colors over the first pale, repeatedly patterned hills.
The isolated readback verifies substantial albedo changes plus subtler
normal/AO detail (all RGB channels), and exact Earth/masonry fallback
under all meadow tiers. The packed texture test checks every preserved
BA channel and copied RG/RGB/AO byte. The prior gravel build,
`--no-photo-meadow` and an executable with only the gravel asset had
pixel-identical straight captures. Photo-meadow enabled changed
4.72/255 mean absolute RGB and 254,090 pixels by over five levels.
Sky first/last and orbit culling on/off were also pixel-identical,
demonstrating correct shared-unit state restoration. High, forced
ES2/touch, SDL/touch and orbit smoke passed; the original procedural
fallback remains available independently through `--no-photo-ground`
and `--no-photo-meadow`.

Same-build normal-presentation A/B at 960 × 600, 60 warm-up and 240
measured frames, uncapped and VSync off, gravel stays enabled:
meadow off/on mean loop 123.42/101.62 ms, p50 73.33/42.45 ms,
p95 369.54/321.10; second off/on mean 116.60/101.45, p50
57.62/26.61, p95 324.64/411.75. Elapsed-query p50 off/on
128.25/111.25 then 123.29/114.87 ms, coverage 237–239/240;
all routes reach the identical final position, yaw and defeated count.
Actual medium and low benchmark report both material tiers 1 and 0,
respectively. These Mesa llvmpipe CPU-rendering measurements are highly
variable; the lower averages do not establish a hardware speedup or
120 FPS qualification. The field still needs substantially denser and
more natural geometry, better tree silhouettes, terrain relief and
authored characters, along with physical GPU testing.

### Dense original, wind-animated instanced meadow

The high preset now uses an original compact, opaque tuft renderer on
contexts with verified instancing support. Capability selection uses
the current GLES3-or-newer version string and both core entry points, or
advertised [EXT_instanced_arrays](https://registry.khronos.org/OpenGL/extensions/EXT/EXT_instanced_arrays.txt)
/ [ANGLE_instanced_arrays](https://registry.khronos.org/OpenGL/extensions/ANGLE/ANGLE_instanced_arrays.txt)
with both corresponding extension entry points. Optional initialization
failure leaves the previous bounded grass geometry available, as does
`--no-dense-grass`. Medium, low, SDL, absent support, and the existing
`--no-ground-cover`/LOD fallback retain their prior behavior. No new
dependencies, protected assets, collision, traversal or floor changes.

A 144-cell meadow field holds 11,035 deterministic original tuft anchors
(32 bytes per anchor, about 345 KiB actual instances, plus reserved
capacity). Each patch has a spatially stratified coarse prefix of at
most 24 anchors and up to 96 dense anchors. Additional anchors are
shuffled deterministically across the patch. The high tier renders a
seven-blade curved tapered template; low reuses the first four dominant
blade roots/tips with single triangles. Near low-tier patches retain
most extras and gradually thin a stable distributed prefix as projected
size decreases, reducing visible square density boundaries. Per-patch
hysteresis and conservative wind-inflated world bounds reuse the
existing frustum logic. The road exclusion remains; distant patches
do not submit dense grass. This is a bounded test field, not a
large-world foliage streaming system or cross-faded LOD.

Two shared static tuft templates and at most two instanced draw calls
replace submitting expanded dense meshes for this path. Original
legacy fallback geometry is still allocated for compatibility and
diagnostics. Per-tier selected patch/range lists, instance lists and
GPU buffers are reusable: unchanged lists do not rebuild or upload.
The `--no-grass-cache` diagnostic always uploads the same visible
instances, providing an identical-geometry comparison. Divisors are
reset to zero immediately after each draw, before other renderer
programs use the shared vertex attribute locations. The dedicated
foliage shader performs only root/tip diffuse color, directional
shadow reception and atmospheric haze, not the general PBR/material
branches. Grass remains non-casting. A bounded fixed-tick wind phase
drives at most 5 cm displacement of the blades; roots are unchanged
and the culling envelope includes the maximum wind extent.

The prior renderer, instancing disabled, and forced GLES2 with both
instancing extensions hidden produced identical straight screenshots.
Actual GLES3 core and forced GLES2 EXT produced identical dense
screenshots. Cache on/off and orbit culling on/off were pixel-identical.
The dense straight scene changed mean absolute RGB 3.17/255 with
47,173 pixels changing by more than five levels. Compared with the
older 32 low/2 high grass patches and 6,363 submitted expanded vertices,
the dense straight sample has 40 low/7 high patches, 2,139 instances,
17,345 triangles, two extra dedicated draw calls and no upload on the
sample's unchanged cached frame. This adds detail, not fewer GPU
primitives. Actual framebuffer instancing smoke checks two independently
positioned/color-coded instances, identical cached redraw and changed
pixels under a different wind phase; the subsequent ordinary depth and
material readbacks validate restored state. Forced GLES2/touch, SDL
touch and orbit tests passed. No ANGLE-specific device was available.

Same-build 960 × 600 normal-presentation benchmark, 60 warm-up and
240 measured frames, uncapped/VSync off: legacy grass mean/p50/p95
101.20/38.35/387.48 ms; dense cached 120.58/64.44/348.95 and repeat
110.36/39.53/345.67; dense forced uncached 122.75/56.03/360.40.
Elapsed-query p50 legacy108.05, dense cached125.48/117.04,
uncached129.74 ms (237–238/240 ready samples). These highly variable
CPU-rendered Mesa llvmpipe numbers show a material visual workload
cost, not evidence of 120 FPS on a physical GPU. All routes end at
the same simulation state. Peak dense route 2,469 instances,
22,813 triangles, two calls; a forced uncached route uploads
16,302,592 bytes in 480 instance-buffer writes. Both cached runs
upload exactly 9,956,800 bytes in 210 writes and reuse 270 draws:
38.9% fewer instance bytes and 56.25% fewer writes for the identical
geometry/wind route. Actual medium/low benchmarks report dense
inactive and zero dense writes. Real hardware, substantially richer
trees/terrain dressing and platform-specific performance qualification
remain needed.

### Nested broadleaf crown and branch kit

The test field now defaults to a second original organic tree kit, with
five uneven radial branches, multiple nested crown lobes, swept tapered
trunks, smooth wood normals, exposed forks, root flare and high-tier
compound leaf fringe. Principal branch/crown locations and overall
character are shared across LODs. A deterministic height/spread choice
and smoothly modulated ellipsoid radii vary each seed; UVs for smooth
wood are local dominant-axis projections, while crowns retain the
existing original repeat canopy texture. The legacy four-lobe kit
remains independently selectable with `--legacy-trees`.

An initial larger 1,878/688/210-triangle high/low/distant revision
improved the silhouette but was expensive in the software renderer.
The refined kit uses 1,624/428/210 triangles (high/low/distant): fewer
low sublobes and lower tessellation preserve the principal crown
structure and support the existing projected-size LOD and enclosing
AABB culling. Near high trees use the finer secondary lobes and fringe;
backdrop trees retain their bounded low/distant tiers. High-tier
foliage fringe remains non-casting; by default a fixed low-tier
organic tree mesh is its shadow proxy, independent of camera visibility.
The high shadow map still uses the high resolution; the proxy reduces
static shadow triangle submissions. `--full-tree-shadows` restores
full high-tree shadow geometry if desired. The proxy affects shadows
only and never changes collision, player movement or the visible tree
mesh.

Actual straight screenshot legacy selection exactly matched the prior
dense-grass build. The new trees changed mean RGB by 2.82/255 and
39,558 pixels by over five levels; the trees show more layered crown
silhouettes, smooth bark and branches. Proxy versus full-tree-shadow
captures differed by mean 0.134/255 and 4,604 pixels over five levels.
The silhouette proxy is an approximation, not a claim of identical
lighting. These remain stylized opaque crown shapes and not
photorealistic leaf cards; more nuanced canopy silhouettes, dedicated
fine leaf geometry, shrubs, rock outcrops and terrain art remain
priorities. No source-game assets or canonical geography are used.

The refined straight view submits 18,732 tree vertices versus the prior
tree kit's 5,496; the new full-shadow configuration uploads 51,972
static caster vertices while the compact proxy uses 27,552 (47.0%
fewer than full shadow; legacy high used 16,212). Low-preset static
casters are 26,112 in the new art kit. That tradeoff is explicit:
the new trees add visible detail, not fewer primitives than legacy.
Orbit culling on/off is pixel-identical. High, legacy, full-shadow,
forced GLES2/touch and SDL/touch smoke passed with all 16 native
UBSan tests and the isolated Node unit/smoke suite. The new pure
tree test covers bounded 1,624/428/210 topology, finite normalized
wood/crown/fringe normals, nondegenerate faces, deterministic positions,
and material/caster policy.

Normal-presentation 960 × 600 software-only Mesa llvmpipe 60 warm-up/
240-frame route, VSync and cap off: legacy trees mean/p50/p95
112.07/49.73/322.72 ms, organic proxy 134.15/68.80/377.96 ms,
organic full shadows 132.12/101.29/337.33 ms. Elapsed-query p50
120.10/137.92/134.68 ms, 238–239/240 ready samples. Same final route
state in all runs. The smaller shadow geometry did not establish a
software timing improvement in this noisy run; the new visible kit
also costs more than legacy on this software renderer. Test real
hardware and continue improving visual detail and pipeline efficiency
rather than claim either a speedup or a 120 FPS milestone.

### Original alpha-cutout canopy sprays

The native high-quality preset now adds independently culled leaf sprays
to the layered organic tree shells. Each original 128 × 128 RGBA texture
is generated once from 35 pointed, irregular leaves, with color variation
and vein shading. The eight explicit mip levels downsample alpha and
alpha-weighted color, then adjust coverage independently against the
base threshold (except the final 2 × 2 and 1 × 1 levels). No textures
are fetched, and the previous opaque world fragment program does not
contain a cutout or additional sampler. A dedicated depth-writing,
non-blended alpha-test pass uses the same world projection, foliage
lighting, fog and a conservative shadow receiver. The sprays do not
cast shadows; the existing fixed opaque proxy remains the shadow
approximation.

Sprays follow the existing tree LOD decisions with independent bounds
enclosing their actual vertices. High tree tiers have up to 102 sprays
(204 triangles); low tree tiers use 24 sprays (48 triangles). Distant
tiers, medium/low presets, and SDL fallback have no leaf cards. Optional
program/texture creation failure leaves the previous opaque crowns
intact. `--no-leaf-cards` disables the extra pass for direct comparisons,
and `--legacy-trees` keeps the legacy tree kit. No new asset download or
canonical geography is implied. Leaf draws use static buffers and the
existing ordered multi-draw extension/fallback; no per-frame upload.
A high straight screenshot submits 2,232 additional card vertices in
one extension call. The base texture has 29.09% pixels above the alpha
threshold. The extra leaf silhouettes visibly soften edges without
replacing the opaque crown shells, still far from photorealism.

The standalone native test covers deterministic mip generation and
coverage, bounded non-casting geometry, valid normals/UVs, ordered
ranges, invalid range rejection, tier selection and conservative
frustum exclusion. Actual GLES readback renders an alpha-cutout green
quad in front of a solid red background both orders: transparent
texels expose red, and retained green leaves write depth identically
regardless of submission order. The high straight screenshot with
cards disabled matches the previous organic-tree screenshot exactly;
enabled mean RGB delta is 0.582/255, 10,938 pixels differ by more
than five levels. This improvement is additional visual detail,
not a demonstrated speedup; physical-device performance remains
unqualified.

All 17 native strict UBSan tests, eight Node unit tests and isolated
legacy smoke passed. High direct GLES smoke, forced GLES 2 touch
smoke (including the cutout readback) and SDL touch smoke passed.
High orbit culling on/off and sky first/last screenshots matched
exactly. 960 × 600 normal-presentation uncapped/no-VSync synthetic
route (60 warm-up, 240 measured): cards off mean/p50/p95
133.49/45.69/457.98 ms, cards on 133.02/68.55/338.58 ms; elapsed
query p50 142.53/141.21 ms with 239/236 ready samples respectively.
Peak card submission 2,988 vertices in one API draw, same route
end state. No reliable software speedup or slowdown established
in this noisy paired run.

### Touch control ownership and shared hit layout

The first active finger in each analog control (Move or Orbit) owns that
control until release. Subsequent touches in its region are tracked as
unassigned; they do not overwrite motion, inherit the control after the
owner is lifted, or become active when they slide into another button.
Duplicate down events do not reset an active finger. Attack, sprint and
respawn retain their independent button semantics. Focus loss or a
changed touch layout clears the held inputs.

Both GLES and SDL paint the same `TouchLayout` circles used by the
normalized finger hit tests. The menu and respawn no longer accept a
finger outside their painted circle; movement/attack/sprint have modest
deliberate padding. The orbit drag zone excludes the actual buttons,
and the orbit label uses the same layout. Labels scale with output size
while fitting the painted circles, including Menu and Sprint. The layout accepts asymmetric
pixel insets and clamps them to valid bounds, but the current SDL2
desktop client uses zero insets; future mobile packaging must supply
real platform safe-area insets and verify HUD placement with notches
and gesture bars. SDL2 mouse-to-touch and touch-to-mouse synthesis hints
are disabled before initialization, and both synthetic event identifiers
are filtered defensively. Physical iOS/Android input and mixed-device
behavior still need on-device validation.

Tests reproduce the overwritten joystick with a second stationary
finger, then cover owner release, ignored touch motion, duplicate
downs, newly deliberate presses, concurrent orbit and buttons,
the historic off-circle menu hit, layout change, asymmetric safe insets,
and control centers at wide and tall aspect ratios. The SDL event
smoke also injects a second thumb for 20 ticks, the off-circle menu
tap, and a mouse-generated synthetic finger on Menu while moving; the
original movement/combat/clear assertions still apply.

Strict UBSan core, vertical-slice, input, pose and benchmark tests
passed, along with all eight Node unit tests and isolated legacy smoke.
Native strict client build and the expanded GLES3, forced GLES2 and SDL
touch smoke passed after the label sizing change. The keyboard-only
capture with the prior input-only revision was pixel-identical to the
preceding foliage build. The label change only runs when the touch UI
is visible.

### Original natural rock and meadow dressing

The bounded native test field has additional original decorative stone
clusters, pebbles, ferns and wildflowers. Major boulders are outside
the 48 m playable square (including their full geometry) and leave the
sightline through the gate open. Small low-profile detail remains clear
of the central road. None of this changes navigation, actor positions,
collision, combat, data provenance or floor geography. Distant rocks
use the same terrain height function as trees; their buried bases and
irregular tapered/chipped facets break up the otherwise empty hillside.
High detail adds 8,850 faces (2,646 boulder caster faces); low retains
1,260 major-rock faces only. Spatial bounds include all triangle
vertices, preserving the existing cell-level frustum culling and
multi-draw. Static geometry uploads once, not every frame.
`--no-scenery` restores the older empty-field art for benchmarking.

A natural-rock surface descriptor uses the existing packed grayscale
grain and relief textures, with two-scale tonal variation, lichen on
upward surfaces, and matte lighting. It does not use the masonry brick
pattern and consumes no additional sampler. Flowers and fern leaves
remain original, non-casting geometry. Their tiny silhouettes are
subtle in the actual camera view; these are still visibly stylized
models, not scanned or photorealistic assets. Only the distant boulders
cast; high defaults to the compact low rock caster silhouette, independent
of camera selection, with `--full-rock-shadows` for comparison. This does
not reduce the visible high mesh.

The pure scenery regression covers deterministic placements, full
boulder bounds outside the playable square, road clearance, finite
normalized normals, nondegenerate faces, material/caster policy and
fixed face budgets. Actual GLES readback isolates natural rock grain
and relief from its untextured baseline. All 18 strict UBSan native
tests, eight Node tests and isolated legacy smoke passed.

The final straight full-caster view differs from the previous scene by
mean RGB 0.273/255, with 7,490 pixels differing by more than five
levels; the scenery-disabled capture is exactly the preceding foliage
build. The compact caster approximation differs from full rock shadows
by 0.0094/255 mean, 334 pixels over five levels. High static caster
vertices are 35,490 with detailed rocks and 31,332 with the compact
proxy (4,158 fewer, 11.7% of all high static casters; 52.4% reduction
in the extra rock caster vertices). High straight visible static
submission is 36,372 vertices versus 21,831 before scenery. The new
small details add mesh work; these counts do not establish a frame
rate improvement.

Final proxy orbit culling on/off captures are pixel-identical, and
the full-shadow capture matches the pre-proxy build. High, full,
forced GLES2/touch (including rock material readback), and SDL touch
smokes passed. Normal 960 × 600 presentation route, 60 warm-up and
240 measured frames, uncapped/no-VSync on Mesa llvmpipe: scenery off
mean/p50/p95 119.47/66.85/325.00 ms, proxy 134.29/136.88/241.42 ms,
full 171.39/166.02/361.65 ms; elapsed-query p50 124.84/132.23/156.04
ms (239/240 samples each). Same final route state. Proxy reduces
geometry and was faster than full in this run; the scene dressing
itself adds cost relative to off, and this software-only noisy
comparison does not qualify any device for 120 fps.

### Bounded, instanced photo-scanned boulders

The original rock placement/geometry pass remains the exact fallback.
The high native preset can now render a licensed CC0 photo-scanned
rock model (Poly Haven Boulder 01, Rico Cilliers; exact source and
reproducible offline asset build in `engine/assets/README.md`).
The original 66,122-triangle glTF is not loaded or submitted at runtime.
Three independently decimated templates of 60, 260 and 800 triangles
retain source UVs, normalized tangent frames and texture data. The
compact derived asset (685,592 bytes) is validated before any GL
allocation, including payload length/checksum, bounded triangle counts,
finite unit/orthogonal frames, UV and position envelopes, and
nondegenerate triangle geometry.

The high preset uses the same 78 placements as the original stone
dressing, now rotating/scaling one shared scanned model. Bounds include
all three mesh envelopes after each transform. Projected-size hysteresis
chooses the 60-triangle tiny, 260-triangle intermediate or 800-triangle
near mesh; culling does not change LOD selection. The 60-triangle
template is also the fixed independent boulder shadow caster, so
camera LOD never changes shadow geometry. Full caster diagnostic
`--full-rock-shadows` chooses the near template; only the large
non-traversable rocks cast. The original high static mesh/caster
buffers remain available if the optional asset or GPU path fails;
low/medium/SDL use original geometry. `--no-scanned-rocks` disables
the new optional pass without disabling the original scenery.

The renderer uses genuine GLES3 or supported GLES2-extension
instancing, up to three draw calls with 24-byte instance records.
Static template/material data are uploaded once, and each small
instance stream is re-uploaded only when its selected list changes.
A dedicated opaque material shader uses diffuse/AO, tangent-space
normal/roughness, and the existing shadow sampler without adding
samplers to the original world program. Texture units and per-instance
attribute divisors are restored before other draws.
The actual straight screenshot submits 17 instances/2,220 triangles
in two API draws, stationary instance upload zero, instead of 2,890
procedural-rock triangles in the previous static view. Static world
vertices excluding the separate scan draw decrease from 36,372 to
27,702, while fixed static shadow caster vertices increase from
31,332 to 35,112 (finer scanned proxy). Those are real submission
counts, not a physical-device performance claim.

Actual GLES readback with two differently rotated instances verifies
separate left/right silhouette placement, an identical cached redraw
with zero instance bytes, and tangent relief changing the target
pixels. The 192² GLES3 sample has 870 left, 1,222 right, 177 pixels
changed by more than three red levels when detail is disabled.
The pure native test validates the exact packaged asset, malformed
length/checksum/count/NaN rejection, LOD, frustum culling and conservative
placement bounds, including outside-playfield boulders and road clearance.
The disabled straight capture matches the previous procedural scene
exactly; the enabled capture changes mean RGB by 0.2135/255, with
6,221 pixels differing by more than five levels. Rocks are visually
more irregular and textured even at small projected sizes. The
overall field is still a stylized development prototype, not a
final AAA scene.

The 19 native strict UBSan tests, eight Node tests and isolated legacy
smoke passed. Actual GLES3 core/forced GLES2 EXT instancing readbacks
passed (same silhouette and relief counts), as did keyboard,
orbit, touch and SDL fallback. Orbit culling on/off was pixel-identical.
The missing-asset capture was exactly the disabled capture and the
preceding procedural scene. Normal-presentation route, 960 × 600,
60 warm-up and 240 measured frames uncapped/no-VSync on Mesa llvmpipe:
procedural off mean/p50/p95 104.67/99.36/192.24 ms; scanned on
107.67/113.48/157.81 ms; elapsed query p50 102.89/105.62 ms, 239/240
samples each. Scanned peak 36 instances, 4,240 triangles, two draws,
23,064 total instance bytes over 240 measured frames. Same final
game state. Comparable average software workload here, but this
noisy run establishes neither a reliable speedup nor physical
120 FPS capability.

### Fixed-tick presentation interpolation

The simulation remains authoritative at its existing 60 Hz tick, and the
render frequency does not change movement, combat, damage, experience,
enemy AI, respawn or the session's immutable permadeath rules. Each fixed
tick captures a compact read-only draw snapshot of player position, camera
yaw, actor positions and display pose, enemy visibility, and wind phase.
The normal frame loop samples previous/current snapshots using the
existing `SimulationClock::interpolation()` fraction. Position and stride
interpolate linearly; headings and cyclic animation/wind phases use the
shortest angular arc. A newly triggered attack starts at its actual hit
rather than blending backward from an older completed attack.

One sampled snapshot feeds both the native GLES and SDL fallback camera,
actor mesh geometry, derived culling bounds and the dynamic shadow path.
HUD health, level, defeat count and final life/completion remain the
authoritative latest tick. Scene resets, teleports, defeat/respawn and
enemy visibility transitions snap the relevant snapshots immediately
instead of drawing an old position or disappearing actor. Normal
interpolation can add up to one simulation tick of visual latency, so
physical input/refresh behavior still needs device testing.
`--no-interpolation` is a diagnostic latest-tick display path.

The established one-tick-per-frame draw-cost benchmark and legacy smoke
continue to request exactly the latest snapshot; no route or combat
behavior changes. A separate `--motion-smoke` drives a deterministic
synthetic 120 Hz presentation accumulator, two presentations per
simulation tick, checks actual sampled movement and orbit increments
on successive renders, then retains the established end-state combat
checks. Its number of synthetic samples is not a measured monitor
refresh rate. The pure native test separately verifies 112 monotonic
half-tick movement samples, shortest-arc yaw and cyclic phase wrapping,
live hit/death/respawn and retired-character behavior, snapshot reset,
and equivalent authoritative position, health, experience, level,
enemy HP and kill count under the same tick inputs.

The final expanded GLES and SDL motion smoke each report 108 smooth
half-tick movement samples, 108 smooth orbit samples and exactly 156
simulation ticks, followed by the original movement/combat assertions.
Strict UBSan core, vertical slice, input, pose, benchmark and presentation
tests passed, as did all eight Node tests and isolated legacy smoke.
Locked GLES straight and orbit captures match the previous scanned-rock
build pixel for pixel; forced GLES2 touch and SDL touch smoke passed.
The preserved 240-frame draw-cost benchmark ends at x=2.318, z=2.613,
yaw=1.467, defeated=1, matching the previous version. Its measured
software cadence was mean/p50/p95 101.12/94.25/192.65 ms; optional GPU
elapsed-query p50 98.89 ms (239/240 ready). Because that is deliberately
a latest-tick workload and software driver, no actual 120 Hz display
or speed improvement is inferred from it. The normal presentation
quality and actual on-device cadence remain separate qualification
criteria.

### Photo-derived broadleaf sprays

The existing independent alpha-tested tree-spray pass now optionally
uses actual CC0 broadleaf imagery rather than solely analytic color
and silhouettes. The source is the leaf alpha and diffuse maps of
Poly Haven Tree Small 02 (Rico Cilliers); exact license, file hashes
and offline recipe are in `engine/assets/README.md`. No source tree
geometry or protected game art was imported. The new original spray
arranges 70 isolated source leaves with true vein-bearing color and
trimmed masks; a coarser 35-leaf prototype was rejected on visual
inspection because individual leaves appeared oversized.

The 256² RGBA asset is 262,156 bytes, uses an exact fixed size,
version magic and payload integrity check, and rejects implausible
coverage as well as missing/corrupt data. The 33.884% base alpha
coverage is higher than the procedural 29.09% baseline. Nine
explicit mip levels retain thresholded coverage, alpha-weighted
color and photo-only transparent-texel RGB dilation to avoid pale
edges; the previous eight-level procedural path is unchanged.
Photo albedo is tinted modestly by the existing authored tree color
instead of multiplying two already-dark albedos. All changes are
isolated to the dedicated leaf shader and texture, with no added
whole-world sampler, additional geometry, or additional per-frame
buffer upload.

High detail uses the optional source texture with the existing
conservative card bounds/LOD and fixed non-casting foliage policy.
`--no-photo-leaves` or a missing/invalid asset selects the previous
procedural spray, while `--no-leaf-cards` disables all sprays.
Optional photo texture upload failure retries the procedural texture;
medium/low and SDL geometry remain unchanged. Runtime performs
no download. The underlying opaque tree lobe geometry still needs
replacement/softening for much more realistic foliage silhouettes.

Actual high straight capture differs from disabled by mean RGB
0.704/255 and 16,483 pixels above five levels. The disabled and
missing-file captures exactly match the preceding build; high
orbit culling on/off is pixel-identical. Current straight card
submission remains 2,232 vertices in one draw. Tests verify real
asset integrity, malformed checksum/length/coverage rejection,
deterministic alpha coverage and mip generation, color dilation
without changing alpha, invalid mip input and unchanged original
procedural path. All 21 strict native UBSan tests, eight Node unit
tests and isolated legacy smoke passed. Actual GLES3 and forced
GLES2 touch depth-cutout readback, high orbit and SDL touch passed.

Normal latest-tick presentation workload at 960 × 600, 60 warm-up,
240 measured frames, uncapped/no-VSync on Mesa llvmpipe: procedural
off mean/p50/p95 104.02/92.86/194.30 ms, photo on
102.23/96.08/184.14 ms; elapsed-query p50 103.51/98.67 ms with
239/240 ready in each. Same route end, same peak card vertices
2,988 in one draw and same other scene counts. No reliable
performance change established from this noisy software comparison,
and no real-device 120 fps qualification.

### More open photo canopy geometry with a bounded alternate buffer

When the photo leaf texture and its optional alternate mesh upload are
available, the high preset uses a more open original broadleaf
geometry kit. The original tree placement, trunk and branch anchors
are retained. Smaller interior scaffold lobes and irregular inner/outer
shell photo sprays replace much of the original dense opaque fringe.
The distant tree tier remains the old opaque silhouette. Intermediate
trees use simpler five-sided supports and reduced card counts,
whereas near trees keep the finer branch kit and denser photo sprays.
This noticeably reduces the repeated opaque-sphere appearance and
creates layered leaf silhouettes and exposed branches. It remains a
stylized approximation, not a scanned complete tree or AAA art.

The separate tree-only VBO and card VBO are uploaded once, containing
all three bounded tiers for the 29 trees but no duplicate grass
patches. The selected tiers use bounds including the full card and
opaque geometry; existing hysteretic projected LOD and conservative
frustum culling apply. If dense grass instancing is absent or disabled,
a cover-only filter submits the original ground-cover ranges instead
of also resubmitting the old trees. Medium/low, SDL fallback,
`--solid-canopy`, `--no-photo-leaves`, missing asset or optional
upload failure preserve the original tree geometry. `--no-leaf-cards`
also retains original opaque trees instead of leaving a reduced
interior scaffold exposed. `--solid-canopy` retains the same photo
texture for apples-to-apples geometry comparisons.

Original distant, low and high opaque counts were 210/428/1624
triangles, with 0/48/204 extra spray triangles. The alternate tiers
have 210/356/892 opaque triangles and 0/132/408 photo-card triangles:
distant unchanged, low 488 combined instead of 476, near 1,300
instead of 1,828 (28.9% fewer triangles). The final straight view
submits 12,828 opaque tree vertices plus 5,220 card vertices,
18,048 combined versus 20,964 before (13.9% fewer). More alpha
coverage introduces possible fragment overdraw; this geometry
reduction alone does not establish a frame-rate improvement.
The previous fixed original tree shadow proxy approximates overall
leaf volume and remains independent of camera-facing detail; the
photo sprays do not cast shadows. `--full-tree-shadows` still chooses
the original full opaque caster diagnostic. No collision, floor
data or gameplay changes.

The pure canopy test verifies per-tier budgets, finite normal and
nondegenerate geometry, conservative enclosing bounds, no-card original
fallback, non-casting sprays, and a cover-only range that does not
draw trees. Final straight screenshot mean RGB difference from
solid 1.293/255, 28,650 pixels above five levels; the solid capture
exactly matches the previous source-photo foliage build. The final
airy crown preserves the first experimental version's appearance
while further reducing intermediate support meshes and cards.

The alternate tree-only resident mesh contains 78,678 opaque and
24,948 card vertices across all 29 instances and tiers (the original
14-float vertex layout, approximately 5.8 MB combined base VBO data).
The fallback buffers are intentionally retained for this bounded scene;
future large streamed regions should share instanced prototypes or load
only needed chunks rather than duplicate full-region fallback meshes.

Compact intermediate tuning differs from the first airy experiment by
mean RGB 0.660/255, 15,695 pixels above five levels, retaining the more
open crown silhouette with fewer triangles. Final orbit culling on/off
is pixel-identical. The missing-photo capture matches the original
procedural leaf/solid crown scene exactly. The explicit legacy-grass
test reports airy canopy active and 32 low/2 high ground-cover patches
with 6,363 vertices, no dense instances; it does not submit old trees
again. Actual GLES3 high/orbit, forced GLES2 high and touch, and SDL
touch smoke passed. All 22 strict native UBSan tests, eight Node unit
tests and isolated legacy smoke passed.

Normal latest-tick workload at 960 × 600, 60 warm-up and 240 measured
frames uncapped/no-VSync on Mesa llvmpipe: solid mean/p50/p95
107.33/107.85/167.22 ms, airy 110.09/115.07/164.26 ms. Elapsed
query p50 105.91/106.57 ms, 239/238 of 240 samples. Peak opaque tree
vertices 23,868 versus 18,708, and peak leaf card vertices 2,988
versus 7,632, one leaf API draw in both; these separately reported
maxima need not occur in the same frame. Same route end and other
scene counts. Comparable software workload in this paired run,
with lower straight-view aggregate geometry but increased cutout
coverage; no reliable timing improvement or physical-device
qualification is established.

### Photo fern templates and instanced cutout undergrowth

The 26 existing decorative fern placements can now use two CC0
photo-derived Fern 02 variants, each with independently bounded 100/259
triangle templates, rather than the original 96-triangle opaque leaflet
kit. The offline conversion and source hashes are in
[asset provenance](../engine/assets/README.md). The native renderer loads
one checksummed 331 KB asset, validates all counts, finite unit normals,
position/UV ranges, nondegenerate faces and alpha coverage, and uploads
four compact 32-byte-vertex meshes and one 256² photo atlas with explicit
coverage-preserving mips. No runtime DCC, network service, or game engine.

The same position/scale/rotation record format as the scanned rocks
instantiates the plants in up to four draws. Shared enclosing AABBs
cover both LODs; projected size selects the 100/259 triangle variant
at 62/48 px hysteresis thresholds. Unchanged per-tier instance lists
reuse the existing 24-byte instance streams. The depth-writing foliage
fragment remains a distinct alpha-cutout pass, uses the existing shadow
and fog uniforms, and is not added to the opaque world shader. It is
noncasting and noncolliding, preserving the original gameplay shape and
shadow budget. High-detail static ranges omit only the original fern
triangles when the photo path has initialized, regardless of whether
the optional scanned-rock path succeeded; low/medium/SDL and unavailable
instancing retain the previous behavior. `--no-photo-ferns` selects the
original path explicitly. Source material is original/CC0 scenery only,
not new canon floor content.

A fixed 192² GPU readback checks left and right photo silhouettes,
nonempty/non-solid coverage, byte-identical cached redraw and zero second
draw instance uploads. The high straight smoke sample submits 11 fern
instances / 1,259 triangles / 3 draws / 0 instance bytes on the steady
frame, compared with the previous opaque fern geometry (the actual
submitted counts differ under projected LOD). The previous static shadow
vertex counts and authoritative gameplay are unchanged.

Verified in the actual offscreen Mesa GLES 3.2 core and forced GLES 2.0
EXT paths: fixed photo silhouette readback 637/495 green foreground
pixels, byte-identical cached redraw, zero repeat instance bytes, clean
GL status. Real title/movement/combat, orbit, GLES2 touch, SDL touch and
photo fern without scanned rocks remained playable. The disabled frame
matches the preceding renderer exactly, and missing asset matches disabled
exactly. Enabled straight-frame RGB mean absolute difference is
0.144/255 (2,610 pixels changed more than five levels); culling enabled
versus disabled orbit frames are byte-identical. This is a modest
undergrowth improvement only, not a benchmark of AAA quality, and does
not prove a platform-wide frame rate. All 23 strict native test cases
(including UBSan), eight Node unit tests and legacy simulation passed.

Same 960×600 high-detail uncapped route, 60 warm-up + 240 measured
frames with the same end position/heading/combat state: disabled
mean/p50/p95 103.415/89.225/207.125 ms, photo enabled
99.429/96.891/189.940 ms. Asynchronous GPU elapsed p50
100.574/97.916 ms respectively (239/240 samples each). Peak
12 plants, 1,577 fern triangles, four draws, and 1,968 instance bytes
uploaded across the measured route. This noisy software-rendered A/B
does not establish a throughput improvement or 120 FPS.

### Static/dynamic shadow separation (GLES3)

The directional shadow pass previously re-rasterized every fixed caster
whenever an animated character moved further than the existing
one-fifth-texel whole-map reuse threshold. The new optional GLES3
path retains a single static caster layer in a renderbuffer-only FBO
(RGBA8 packed shadow color + depth16, same resolution as the live map).
On a layer miss it rasterizes the selected fixed caster mesh once;
on each live shadow update it uses a nearest framebuffer copy of
**both** color and depth into the live target, restores the read/draw
bindings, and rasterizes only current dynamic actors. Copying color alone
would let actors behind a fixed caster overwrite its light depth.
The lighting shaders, PCF, depth bias, shadow quality, caster geometry,
and previous whole-map reuse policy are unchanged.

The cache key is the existing fixed caster variant (quality and scanned
rock path) plus target resolution. Changing size or key causes a fresh
static bake; release and optional-path failure invalidate the cache.
The default fixed light projection is unchanged; moving-light and
streamed-world support must add explicit light/geometry generations to
this key. No camera-dependent light-caster culling is introduced.
GLES3 support is established from the active context version and
the proc lookup, not from a proc alone. Any allocation, raster or blit
GL error retires the optional path, clears the target, and immediately
renders the original full static + dynamic pass. GLES2 and SDL paths
are unchanged. The `--no-static-shadow-cache` flag permits a direct
A/B comparison. Extra retained memory is nominally 6 MiB at 1024²
(1.5 MiB at 512²), plus implementation alignment; each update copies
the same amount. This trades memory bandwidth and a blit for fixed
geometry work; tile-based mobile hardware still needs separate measurement.

Real offscreen readback verifies two overlapping caster depths (far
dynamic geometry completely hidden by fixed geometry; near geometry
must change the result), identical packed shadow map output versus
full rasterization, one static bake for two changing actors, key
change, resize, and the prior whole-map reuse behavior. High-detail
straight screenshots with and without the cache are byte-identical to
the preceding photo fern renderer; orbit A/B screenshots are identical.
In the 154-updated-map straight smoke, static submissions fall from
5,407,248 caster vertices (154 full static draws) to 35,112 (one bake
and 154 blits), a 99.35% reduction in static caster vertex submissions,
not a 99.35% reduction in GPU time. Medium renders 29,892 static caster
vertices over one bake and 154 copies. No hardware frame-rate claim.

Forced actual GLES2 uses the complete 154-draw fallback; the GLES2
keyboard and touch interaction checks, SDL touch fallback, optional
scanned-rock disabled path (31,332 static caster vertices baked once),
and shadows-disabled path all passed. The native regression suite
(23 cases with strict compiler flags and UBSan), eight Node unit tests,
and legacy isolated simulation all passed.

Two ordered A/B repetitions (off/on/on/off) used identical 960×600
high-detail settings, 60 warm-up + 240 measured frames with unlimited
cap and no VSync, the same simulation endpoint and geometry counts.
Both cached runs needed 240 copies, zero measured static bakes (warmed),
and zero measured static vertices; both full runs submitted 8,426,880
static caster vertices. All executed 240 actual dynamic-map updates.

| Mode | Loop mean / p50 / p95 (ms) | GPU elapsed mean / p50 / p95 (ms) |
| --- | --- | --- |
| Full 1 | 99.463 / 78.087 / 211.568 | 102.012 / 98.132 / 144.374 |
| Cached 1 | 103.092 / 101.768 / 123.258 | 97.644 / 96.572 / 119.269 |
| Cached 2 | 106.027 / 105.613 / 123.873 | 100.834 / 99.367 / 126.720 |
| Full 2 | 106.817 / 101.436 / 203.715 | 104.519 / 102.253 / 141.328 |

GPU query coverage was 239/240 in all runs. Mean loop time is comparable
in this noisy software environment; cached p95 is consistently lower
here, with reduced GPU-timer p95 as well. This supports keeping the
GLES3 path optional and enabled by default, not a universal hardware
speedup or 120 FPS claim. A real GPU/mobile driver comparison remains
necessary, particularly where depth/color blits incur tile-memory
traffic.

### Original stitched scenic landscape

The early field's flat, playable 48×48 m square is unchanged. Beyond
it, the previous coarse 8 m grid ended at ±72 m and showed flat,
per-cell color and lighting discontinuities. The original visual
backdrop now extends to ±144 m in three bounded rings: 4 m cells
from ±24 to ±48, 8 m cells to ±80, and 16 m cells to ±144. Coarse cells
along each finer boundary use the exact shared edge midpoint and a
center fan, avoiding T-junction cracks without uniformly tessellating
the far field. A domain-warped multi-scale height field blends from
the flat boundary to rolling hills and asymmetric distant ridges;
finite-difference normals, world-planar UVs and smooth vertex colors
provide coherent relief and gradual grass/stone tint variation.
Final sampled peak is 27.99 m. The first taller 45.30 m trial was
rejected because it filled too much of the sky.

All previously placed visual trees, procedural rocks and scanned
rock/fern instances query the same **piecewise triangular height**
as the actual mesh, never the continuous height function between
samples. The same backdrop topology is used in each quality setting
to keep anchors consistent (existing preset VBOs remain separate). The SDL path clips/interpolates only the
new blended terrain colors; existing face colors are unchanged.
The opaque GLES shaders and vertex layout are unchanged. As before,
this terrain outside the playable square is noncasting, noncolliding
scenery, not documented canon geometry or another floor. The
`--legacy-landscape` flag restores the original mesh and original
scenery anchors exactly.

The pure landscape test proves 2,088 positive-area triangles, exact
covered ring area, exactly two uses of every internal edge, single
uses only at the inner/outer border, deterministic samples, unit
normals, exact flat boundary, continuous joins, and barycentric
height equality at vertices and face centroids. Compared to the
original 576 faces, the extra 1,512 triangles are a bounded static
cost. In the high straight sample, the camera submits 19,653 versus
18,087 static vertices (1,566 more), with two static draw API
submissions in each and the same 35,112 fixed shadow caster vertices.
The legacy screenshot is byte-identical to the previous verified
renderer. The new screenshot changes 106,378 pixels by more than
five levels (RGB mean absolute difference 3.497/255), with smoother
foreground hill transitions and layered distant ridges. It remains
an early scenic test, not a complete or AAA-quality floor.

The actual Mesa GLES3 and forced GLES2 high-detail interaction smokes,
GLES2 touch, SDL high-detail and SDL touch, scanned-rock-disabled path,
and orbit all passed. The two orbit captures with culling enabled
and disabled are byte-identical. The 24 strict native regression
cases (UBSan), eight Node unit tests and isolated legacy simulation
passed. This test verifies geometry, anchor continuity, render paths and
gameplay preservation, not physical-device frame rate.

Two off/on/on/off repetitions at 960×600, 100% quality, uncapped and
no VSync, 60 warm-up plus 240 measured frames on Mesa software GLES3:

| Landscape | Loop mean / p50 / p95 (ms) | GPU elapsed mean / p50 / p95 (ms) |
| --- | --- | --- |
| Legacy 1 | 119.162 / 116.291 / 148.735 | 112.404 / 109.844 / 142.717 |
| Stitched 1 | 124.752 / 120.418 / 155.722 | 118.187 / 115.252 / 148.902 |
| Stitched 2 | 128.205 / 127.532 / 154.860 | 121.710 / 120.818 / 152.872 |
| Legacy 2 | 121.909 / 119.156 / 157.143 | 114.528 / 110.955 / 152.193 |

All runs ended with the same position/heading/combat state, 240
dynamic shadow maps seeded from the warmed static layer, and 239/240
GPU query coverage. The stitched landscape incurs a measurable
approximately 5% mean-loop cost in these A/B runs, with similar
p95. This is a tracked art/performance tradeoff, not a speedup or
hardware performance guarantee. Next optimize the far meadow
material where close-detail contribution fades to zero, before
raising distant vegetation density.

### Fade-complete meadow sampling

The stitched terrain makes the old meadow material evaluate near-photo
detail over many more distant pixels. The existing fade reaches zero
at 36 m of view depth, yet the original shader still sampled the
close diffuse/occlusion and high-quality normal map and constructed a
tangent frame at that distance. The default shader now branches only
at **zero** meadow fade weight: preserve the broad-scale patch color,
unit normal, original sun/visibility gate and initial unit occlusion,
but omit the unused close-detail samples and tangent reconstruction.
For positive fade weight the original sample/mix math remains, including
all near geometry and the smooth 14–36 m transition. All other materials,
shadow rules, sampler bindings and scene geometry are unchanged.
`--full-meadow-sampling` compiles the unconditional reference path,
not a runtime branch or extra sampler. There are no added render passes
during normal gameplay.

A smoke-only alternate shader compares both actual GLSL variants at
8, 14, 25, 35.9, 36, 36.1 and 60 m view depth at both meadow tiers,
and on a tilted triangle pair spanning the fade boundary in one draw.
A deliberately substituted detail/albedo texture must alter close
pixels but have no effect at 60 m. The GLES3 readback compared
589,824 color channels exactly, with 8,356 near pixels altered by the
map substitution, all 9,216 far pixels colored, and the far frame
independent of the close maps. The normal straight capture is
byte-identical to the prior stitched landscape. Because implicit-differential
texture LOD can be driver dependent at a divergent branch boundary,
the fade-crossing readback and actual scene comparisons are retained;
physical GPU/mobile/frame-cadence checks remain future work.

Actual forced GLES2 produced the same 589,824-channel exact
comparison and near/far substitution result. Actual straight and
orbit captures were byte-identical in both shader modes and to
the previous renderer. The no-photo-meadow procedural fallback
captures also match exactly A/B. GLES3 high and orbit, GLES2 high
and touch plus SDL touch interaction passed. All 24 strict native
UBSan cases, eight Node unit tests and isolated legacy simulation
passed. This demonstrates output equivalence on the available
GLES implementations, not a guarantee across all GPU compilers.

Two full/short/short/full repetitions on the same 960×600
high-detail offscreen software route, 60 warm-up + 240 measured
frames, no cap/no VSync:

| Sampling | Loop mean / p50 / p95 (ms) | GPU elapsed mean / p50 / p95 (ms) |
| --- | --- | --- |
| Full 1 | 132.745 / 128.999 / 170.433 | 125.457 / 123.272 / 168.840 |
| Short 1 | 125.304 / 125.318 / 146.961 | 118.920 / 118.338 / 146.798 |
| Short 2 | 126.648 / 125.349 / 150.802 | 119.923 / 118.436 / 148.761 |
| Full 2 | 124.504 / 122.283 / 151.670 | 117.429 / 116.912 / 145.862 |

Each run used the same route endpoint, geometry, 240 dynamic
shadow updates and 239/240 completed GPU queries. The reference
run-to-run spread is larger than the average difference; the
software timing does not establish a reliable speedup. The
short variant removes one nominal close texture sample per fully
faded medium-tier grass fragment and two at high detail, with
equivalent output; the actual compiler/driver may choose how
to schedule those branches. Keep the reference flag for device
A/B. No hardware or 120 FPS claim.

### Original instanced distant woodland

The stitched landscape provides a deeper skyline, but the slopes
behind the decorative field gate were sparse. The new noncanonical
scenery layer plants 160 deterministic, clustered broadleaf and
evergreen instances on the existing original backdrop, outside
43 m from the field center in the square-distance metric, with
a 6 m jittered grid, slope filter, biased near-slope coverage and
hard cap. Exact triangular terrain height anchors every trunk;
none intersects the playable square. No new collision, quest,
lore, map location, actor state or shadow caster is introduced.

Two original tree profiles share the same principal crown footprint
between detail levels; tapered branch tubes and smoothed, uneven
crown lobes form the broadleaf, while irregular layered tapered
skirts form the evergreen. The first sparse 144-tree/76–152 face
trial produced obvious diamond-like low crowns. The richer 160-tree trial used 136/192 broadleaf and 102/138 evergreen
triangles in four templates. It visibly improved the skyline but
incurred a substantial software GPU cost, so the final version has
six templates: 74/136/192 broadleaf and 46/102/138 evergreen
triangles. The 688 total template triangles use 36-byte packed vertices
(74,304 bytes before driver alignment);
color and bark/canopy selector occupy four normalized bytes.
Each plant uses the existing 24-byte position/scale/rotation record,
not a unique uploaded mesh. Projected extent with 84/62 and 42/32 px hysteresis chooses
the high/mid/ultra silhouette. Shared union bounds cover all LODs,
camera frustum rejection is conservative, and cached identical
per-tier instance lists avoid uploads. There are no more than six GPU draw calls. To keep a scaled performance
preset, the layer is now high-only; medium, low, SDL, absent instancing
or optional GPU allocation failure retain the preceding sparse backdrop. `--no-distant-forest`
or `--legacy-landscape` disables the layer. `--full-forest-lod`
selects the earlier four-template 64/48 px high/mid threshold
for a direct fidelity/performance comparison.

The original compact opaque forest shader uses only the existing
bark/material and canopy texture units (1 and 5), the existing camera
projection and haze convention, and approximate diffuse lighting
without specular or per-fragment shadow PCF for the distant ornaments.
No extra sampler or branch is added to the main opaque shader, and
no new textures are required. This is a distant appearance strategy,
not a substitute for close hero-tree detail or physically complete
forest lighting. The scene remains an early native test, not an
AAA scene or a complete canon floor.

The pure C++ test checks deterministic identical templates/placements,
finite unit normals, nondegenerate faces, mesh ceilings, 117 broadleaf
and 43 evergreens, pair spacing, exact height anchoring, transformed
union bounds, frustum and quality/LOD behavior, and unchanged lists.
In the GLES3 two-plant 192² framebuffer diagnostic the final left, right, mid- and ultra-detail green silhouettes cover 1,326 /
1,011 / 2,252 / 2,067 pixels; repeat is byte-identical with zero instance uploads. The
four-template reference high straight scene draws 43 distant trees,
5,974 triangles, 4 draws, zero steady upload bytes and the same 35,112 baked static caster
vertices as before. The adaptive version draws the same 43 trees,
4,872 triangles (18.4% fewer), 5 draws, zero steady upload bytes.
The final daytime screenshot shows wooded
hills and a more filled skyline, not finished photorealism.

The explicitly disabled straight frame is byte-identical to the
previous renderer. Adaptive enabled versus disabled differs by RGB
mean 0.810/255 with 14,660 pixels changing more than five levels
(four-template reference 0.824/255, 15,020 pixels).
The denser, smoother-crowned final trial differs from the first
trial by 17,166 pixels above that threshold. The layer is modest
screen coverage because it is intentionally distant scenery;
foreground trees, actors, controls, terrain collision and gate
geometry are unchanged.

Actual forced Mesa GLES2 EXT instancing produces the same
1,326 / 1,011 / 2,252 / 2,067-pixel synthetic silhouettes, equal cached
redraw and zero repeat instance bytes. GLES3 high/orbit,
GLES2 high/medium touch, SDL touch, and low GLES3 interaction
smoke passed; medium/low submit no forest, and orbit culling on/off
images are byte-identical. The legacy-landscape capture is
also byte-identical to the original legacy backdrop.
All 25 strict native regression cases (UBSan), eight Node unit
tests and isolated legacy simulation passed.

The initial four-template high-detail A/B repetitions (before the
adaptive change) used the deterministic 960×600 route and showed
a real software cost: reference off1 loop mean/p50/p95
122.974/115.584/169.170 ms, forest on1 146.279/144.298/177.086;
forest on2 152.928/150.103/190.837, off2
133.553/131.459/163.443. GPU elapsed p50 112.528, 135.247,
143.486, 125.738 ms respectively, 239 samples each.
Peak 56 plants, 7,594 triangles, four draws, 44,016 instance
bytes over the measured route. This motivated the additional
ultra tier and high-only preset, rather than assuming the far
forest was free. Adaptive-vs-full straight RGB mean difference
is 0.032/255, 1,288 pixels changed more than five levels, with
similar visible wooded skyline.

The adaptive full-reference capture exactly reproduces the earlier
four-template image. The final disabled capture exactly reproduces
the preceding shader-optimized landscape; final orbit culling
on/off is also exact. The actual medium (85%) and low (70%)
profiled interaction smokes submit zero distant forest instances,
triangles and bytes. All strict regression test binaries were run
again after the adaptive change, including the recompiled six-template
forest test.

Final adaptive route, repeated off/adaptive/full/adaptive/off
at 960×600, high, 60 warm-up + 240 measured frames, unlimited
cap and vsync off:

| Mode | Loop mean / p50 / p95 (ms) | GPU elapsed mean / p50 / p95 (ms) |
| --- | --- | --- |
| Off 1 | 122.485 / 118.156 / 153.679 | 115.289 / 111.726 / 149.320 |
| Adaptive 1 | 134.859 / 133.822 / 166.818 | 128.771 / 127.932 / 165.924 |
| Full reference | 124.962 / 124.440 / 149.838 | 118.289 / 118.986 / 144.531 |
| Adaptive 2 | 135.739 / 134.480 / 163.534 | 129.454 / 127.949 / 165.273 |
| Off 2 | 123.873 / 121.540 / 156.270 | 117.415 / 114.322 / 154.587 |

Each replay ends in the same state and records 239/240 GPU samples.
Peak visible plants remain 56. Adaptive peak triangle count 6,138
is 19.2% lower than the full reference's 7,594, at five peak draws
rather than four; adaptive measured instance uploads 36,600 bytes
versus 45,936 for the full reference. The adaptive software mean
loop costs about 10% over the absent-forest baseline. Full-reference
timing varies greatly between the two experiments and is faster
than adaptive in this particular run, so no reliable adaptive
wall-clock speedup is claimed. The geometry reduction is verified
and the high-only layer gives a deliberate quality tradeoff; further
work should investigate far directional impostors or indexed shared
templates and validate real hardware. No device-wide or AAA/120 FPS
claim is made.

### Photo masonry on continuous tower facing

The two original decorative towers have continuous shaft facings
between their existing dressed-stone trim and arch. The new optional
CC0 [Stone Wall material](../engine/assets/README.md) adds actual
weathered rubble albedo and normal/AO/roughness at its documented
2 m scale, with mild cool tint. Only the sixteen vertical shaft
triangles (48 vertices) are marked; the separately modeled arch
segments, trim/caps, window ornament, road and curb materials do
not receive an artificial second mortar grid. No geometry, caster,
collision, canon data or gameplay changed.

Rather than duplicating an additional large static mesh, the
existing CPU spatial ranges record marked facing spans during
construction of the low, high, rock-filtered and fern-filtered
buffers. If the photo material initialized successfully and
textures are enabled, a bounded ordered partition of the visible
spans renders the remaining opaque vertices with the existing
program and the facing spans with the same bound VBO using a
separate masonry shader. The shader uses the same vertex
projection, shared packed-depth directional shadow comparison,
sun/ambient/specular and atmospheric haze convention. UV axes
are positive world Z/Y or X/Y according to the vertical face.
Medium uses albedo only, high uses signed texture tangent normals
with roughness and AO. The pass temporarily rebinds existing
units 7/0 (and reads existing shadow unit 2), then restores them;
there are no additional simultaneous fragment samplers, global
opaque material branches, extra terrain meshes, or frame uploads.
Low, SDL, missing/invalid/upload failure and `--no-photo-stone`
use the unchanged original full draw spans. The pure partition
test verifies exact coverage with overlapping/gapped visibility
spans; invalid marked ranges are rejected.

Actual GLES3 four-axis texture/relief framebuffer comparison
identified 20,953 red-channel pixel changes above two levels across four
orientations, all GL checks clean. In the normal straight scene
tier 2 uses 48 vertices / one additional multi-draw API call; total
static submitted vertices remain 19,653 and fixed caster vertices
35,112. The disabled capture exactly matches the previous
renderer. The enabled frame changes only the visible tower
rectangle (x 318–641, y 53–229), RGB mean absolute difference
0.363/255 and 13,825 pixels above five levels. The actual normal
gameplay shot shows rougher rubble facing while retaining the
original arch stones. It is a focal-point visual improvement,
not a complete architectural or AAA quality pass.

A second internal diagnostic renders the same real world from a
close camera centered just inside the gate (no HUD and no changes to
game state). The source-derived facing shows natural individual
rough stones, weathering and uneven mortar; the former repeating
rectangular procedural grid is absent from the shafts. The close
on/off frames differ by RGB mean 4.054/255, 109,682 pixels above five
levels; caps, arch rings, terrain and actors remain the original
materials. The normal orbit images with culling enabled/disabled
are byte-identical.

The actual forced GLES2 smoke reports the identical four-axis
20,953-pixel relief result. Medium GLES2 reports tier 1 / 48 vertices /
one draw; low and SDL retain original rendering. Scanned-rock-only,
fern-only, both optional effects initialized, and both disabled
exercise all four static span layouts; high submits 48 facing
vertices in each. The missing asset capture is exactly the disabled
capture. Normal high/medium/orbit, GLES2 touch, SDL touch and low
interaction smoke all passed. The 27 strict native regression
cases (including the new partition and real asset checks), eight
Node unit tests and isolated legacy simulation passed.

Two off/on/on/off repetitions at 960×600 high detail, uncapped
and no VSync, 60 warm-up + 240 measured frames:

| Source | Loop mean / p50 / p95 (ms) | GPU elapsed mean / p50 / p95 (ms) |
| --- | --- | --- |
| Procedural 1 | 123.428 / 119.308 / 157.787 | 116.928 / 114.906 / 152.652 |
| Photo 1 | 127.737 / 125.345 / 156.298 | 121.007 / 120.732 / 156.568 |
| Photo 2 | 124.677 / 123.668 / 146.558 | 116.988 / 115.624 / 143.000 |
| Procedural 2 | 130.663 / 128.359 / 163.743 | 123.657 / 122.188 / 161.449 |

Same route endpoint, 239/240 GPU samples each, same geometry and
240 warmed static-shadow copies. The source material adds at most
48 marked vertices in a separate draw (not additional geometry)
with comparable software-rendered timings, no reliable increase
or throughput improvement in these noisy runs. The extra runtime
textures nominally consume 458,752 bytes at base level plus mips;
the file is 458,764 B. Actual hardware and physical cadence remain
unverified.

### Exact actor profile circle caching

The native actor profile builder now reuses three small, immutable
6/10/12-sector circle tables. Cosine/sine, U coordinates, raised-armor
ridge factors, and dorsal coat factors use the same float operations as
the previous builder; the seam position is identical with U = 0/1.
The reference calculation remains selectable. No actor triangle, vertex,
index, collision, animation, or material data changes.

Use the executable with `--mesh-benchmark 2400` to exercise the actual
indexed player and three-enemy builder, both detail tiers, fixed walking
and attack poses and preallocated buffers. Each tier has reference /
cached / cached / reference repetitions, 96 warm-up poses and 2,400
measured poses; the window and renderer are not started. Each group
checks a deterministic output digest, while the exhaustive pose smoke
checks every indexed vertex byte, index, SDL triangle and actor range
against the reference. `--uncached-profiles` selects the old calculation
for ordinary rendering.

Three repeated headless comparisons on the development Linux VM:

| Detail | Reference median range (ms) | Cached median range (ms) |
| --- | ---: | ---: |
| Low | 0.105451–0.106320 | 0.080538–0.081410 |
| High | 0.287916–0.291774 | 0.220932–0.230986 |

Mean of the six individual medians improved approximately 23.6% at
low detail and 22.3% at high detail. The full-frame GPU and driver work
is not included, and scheduling noise affects the tail and mean.
This is a measured CPU-mesh optimization, not proof of a 120 FPS
physical device or a completed AAA renderer.

### Controlled scaled-render comparison

The ordinary title presets still couple geometry/material tier to 70/85/100%
resolution. The native benchmark can now keep high detail, 1024-square
shadows and the same HUD while changing only the scaled scene size, with
an independent reference for screen-space vegetation LOD:

```sh
project-aincrad --gpu --benchmark 240 --benchmark-warmup 60 \
  --benchmark-size 960x600 --benchmark-cap 0 --benchmark-no-vsync \
  --benchmark-high-quality --benchmark-fixed-lod --scale 70
```

Repeat with `--scale 85`. Both scales use the existing scaled target and
blit path. The high-quality override is benchmark-only and requires
explicit GLES and one of these two scales; a failed scaled allocation
invalidates the run. Actual allocated scene dimensions and the LOD
reference height are reported. Fixed LOD uses the drawable height for all
screen-space rock, fern, grass, tree, and distant woodland selections.
Omit `--benchmark-fixed-lod` to measure normal scene-height-dependent
selection at the same high detail. Per-frame submitted-count digests help
identify changed geometry workloads, but are not geometry/content hashes.

Linux offscreen GLES3/Mesa software driver, uncapped, VSync off, 60 warm-up
and 240 measured frames per run; two ABBA series (70/85/85/70), same
synthetic route endpoint and 239/240 elapsed GPU query samples per trial:

| Reference | Scale | Scene pixels | Loop mean (ms), trials | GPU mean (ms), trials |
|---|---:|---:|---:|---:|
| Fixed 600 | 70% | 672 × 420 | 161.074 / 171.328 | 152.841 / 162.678 |
| Fixed 600 | 85% | 816 × 510 | 194.413 / 177.072 | 185.315 / 168.823 |
| Scene height | 70% | 672 × 420 | 157.189 / 147.160 | 148.959 / 138.755 |
| Scene height | 85% | 816 × 510 | 190.424 / 200.623 | 181.431 / 192.264 |

With fixed LOD, the submitted-count digest is identical in all four
runs (10174699211597706291), including peak grass 2,460 instances /
22,777 triangles and forest 5,112 triangles. The 70% scene has about
32.2% fewer scene pixels and the mean of the trial loop means decreased
by 10.5% (GPU query means 10.9%). With adaptive scene-height LOD, the
digest differs between scales (1266367070923431301 vs
15260011603289533434), grass peaks 1,246/9,267 vs 1,816/17,702, and
forest peaks 1,888 vs 3,582 triangles; loop means differ by about 22.2%.
This separates resolution sensitivity from combined geometry/LOD
sensitivity but does not isolate all pipeline costs or guarantee that
differences between the separate series exceed host scheduling noise.
Renderer settings are unchanged outside the diagnostic mode. No
physical GPU or 120 FPS device qualification has been established.

### Experimental transient scaled-scene depth attachment

A private scaled framebuffer has a depth renderbuffer that is cleared
before every world pass and never read after the world/sky render. The
`--discard-scene-depth` experiment allows the current GLES context to
discard only GL_DEPTH_ATTACHMENT immediately before switching back to
the drawable and blitting the retained color. It does not invalidate
the default framebuffer, color attachment, shadow maps or debug
readback targets. Use GLES3 core glInvalidateFramebuffer or (only
if advertised) GLES2 GL_EXT_discard_framebuffer with a valid entry
point. Missing support or native-resolution rendering is a no-op.
The hint is **off by default**, including on mobile, pending physical
tile-GPU measurements. It is not a guaranteed bandwidth saving.

References: [Arm framebuffer handling](https://developer.arm.com/community/arm-community-blogs/b/mobile-graphics-and-gaming-blog/posts/mali-performance-2-how-to-correctly-handle-framebuffers),
[Khronos EXT discard framebuffer](https://registry.khronos.org/OpenGL/extensions/EXT/EXT_discard_framebuffer.txt).

Correctness: mock API dispatch verifies core/EXT, unavailable and
disabled paths, exact one depth attachment and no direct path.
Actual GLES3 core and forced GLES2 EXT, 85% orbit and multi-touch
85-to-70% routes, produced byte-identical framebuffer screenshots
with and without the hint, each enabled run issuing 154 discard
calls, each disabled run zero. Native 100% High and SDL fallback
also match the preceding commit exactly. The integration test checks
measured call counts for all scaled frames and zero for the direct
drawable and disabled paths.

At fixed High quality, 70% scaled target (672×420), fixed 600 reference
height, 960×600 output, software Mesa GLES3, uncapped and VSync off,
60 warm-up/240 measured frames per run:

| Trial | Mean loop (ms) | Mean GPU elapsed query (ms) | Discard calls |
| --- | ---: | ---: | ---: |
| Retain | 306.501 | 295.705 | 0 |
| Discard | 329.991 | 318.435 | 240 |
| Discard | 323.860 | 312.662 | 240 |
| Retain | 274.524 | 264.278 | 0 |

All four runs had the same route endpoint, 239/240 completed GPU
samples, and submitted-count digest 10174699211597706291. The
hint did not improve this software-driver workload; mean loop and
GPU query timings were approximately 12.5% and 12.7% higher,
respectively, in these noisy host runs. It remains explicit opt-in
for controlled physical tiler tests. A supported physical mobile GPU,
bandwidth counters where available, and independent frame/image
comparisons are required before selecting it automatically.

### Continuous upper wood rings

Near high-detail original field trees now use one connected three-ring
tube instead of two independently oriented cylinders at the upper trunk
bend and each of five major branch elbows. The middle ring's axis is the
bisector of the two segment directions, with the radial frame parallel
transported along the bend. Positions and normals are shared exactly
at the middle ring; the first ring retains the previous frame and taper
normal, including the join to the earlier root-flare geometry. A
degenerate segment or near-180-degree reversal uses the original
independent tube fallback. The actual authored paths were tested.

This removes open wedges/overlapping collars at these elbows without
additional triangles: 40 trunk faces and 24 per branch pair (160 total),
same total high solid/tree scaffold budgets (1,614/882), unchanged
crown/leaf cards, low/far geometry, compact caster proxy, collision
and draw calls. The branch-to-main-trunk attachment is still
intersecting geometry, not a unified watertight tree. In the normal
camera the changed wood is mostly occluded by foliage.

Use `--legacy-branches` for the previous geometry. Unit tests cover
134 tree seeds / 804 connected tubes (including 5 main branches per
tree), exact shared vertex normals, two open ends, edge multiplicity,
outward winding, root-facing ring parity, deterministic colors,
planar bark UVs and unmodified leaf cards/low/far tiers. Strict native
flora, airy canopy, leaf card, LOD and visibility tests pass. Both
GLES3 and forced GLES2 orbit captures match, the legacy main and lower
tier and SDL captures match the preceding commit. Default high capture
is unchanged; orbit difference is 18 pixels with a channel difference
over five, and a separate real-render close-camera diagnostic (looking
into the branches of the first original field tree) shows 677 such
pixels, mean absolute channel difference 0.0398/255. This is a small
topological and shading refinement, not a new realistic canopy.

960×600 High, Mesa offscreen software driver, 60 warm-up and 240
measured frames, no cap/VSync, legacy/new/new/legacy:

| Run | Loop mean (ms) | GPU query mean (ms) |
| --- | ---: | ---: |
| Legacy 1 | 358.455 | 347.051 |
| Connected 1 | 345.379 | 333.380 |
| Connected 2 | 337.792 | 326.378 |
| Legacy 2 | 345.784 | 333.727 |

All runs have identical route state, submitted-count digest
10174699211597706291 and 239/240 GPU timing samples. Matching
opaque tree peak 18,618 vertices and leaf peak 7,236 vertices; the
change has no extra geometry or measured performance regression in
this comparison. Software-host variability prevents a hardware or
throughput claim; physical mobile/desktop profiling is still needed.

### Shared clear-near-field aerial perspective

High detail uses one shared aerial-perspective function across the
ordinary/specialized world (including actors and photo bark), photo
stone, dense grass, leaf/fern cutouts, distant forest meshes/impostors,
and scanned rocks. The new optical-depth curve has a clear first
three meters, a restrained near-field extinction coefficient and a
second gradual far-field term beyond 25m. Mix the approximate
gamma-squared surface and unchanged sky-horizon color in linear
light before returning display color. This maintains foreground
contrast and muted warm/cool material separation while retaining
far haze. It is a bounded artistic depth cue, not a calibrated
atmospheric simulation; the existing sky projection, cloud sampling
and sun direction are unchanged. No new texture, varying, draw,
geometry or per-pixel noise loop.

High detail activates it by default. `--legacy-aerial` retains the
previous atmosphere mode, and `--no-atmosphere` still selects the old
baseline fog/sky. Medium and Low use the previous response, and the
SDL fallback is unchanged. The common function can change final
floating-point rounding by one 8-bit channel value in the previous
modes; it does not materially alter them.

Strict CPU tests check the near clear range, bounded channel values,
monotonic convergence to sky horizon, and reduced near dark-surface
haze. A real shared shader readback tests 81 color/depth/mode
combinations on both GLES3 and forced GLES2 (maximum channel error
one against CPU reference); unified and split material shaders
compare 5,308,416 color/alpha channels with zero difference including
all three modes. New High core/EXT main smoke captures are exactly
equal; SDL fallback exactly equals preceding build and old High
reference and lower-tier touch capture differ at most one channel
value. New High main versus legacy mean channel difference 5.3975/255
(445,140 pixels with a channel difference >5); orbit 5.0297/255
(425,720 pixels >5). Foreground grass, stone, road and character
contrast improve together, rather than applying different fog
colors to different materials.

960×600 High, uncapped and no VSync, Mesa software GLES3, 60
warm-up and 240 measured frames, legacy/new/new/legacy:

| Run | Mean loop (ms) | Mean GPU elapsed query (ms) |
| --- | ---: | ---: |
| Legacy 1 | 285.186 | 273.905 |
| Clear near 1 | 298.384 | 286.311 |
| Clear near 2 | 332.301 | 320.044 |
| Legacy 2 | 329.625 | 315.909 |

All runs had identical submitted-count digest 10174699211597706291,
same route endpoint and 239/240 GPU samples. Means differ by about
+2.6% loop and +2.8% GPU on a drifting software host. This is
comparable, not a demonstrated throughput improvement; real GPU
timings and physical device qualification remain necessary.

### Experimental projected-size actor tessellation

The native high-detail GLES renderer accepts `--actor-lod` for an
experimental two-tier original boar mesh. The player keeps its existing
high-detail model. The compact boar retains the same pose, body/head rings,
material IDs, four articulated legs, eyes, ears and tusks; oval/profile
tessellation is reduced and fine dorsal bristles are omitted. In the
three-enemy pose grid, all-full geometry has 8,483 triangles versus 6,056
with three compact boars and the full player (28.6% reduction). No
authoritative simulation, collision, stats or enemy count changes.

The selection uses a conservative heading-independent envelope scaled for
each boar, projects its eight corners using the actual camera basis, and
keeps full detail for near-plane crossings or invalid projections. It
uses the full drawable height (even for scaled targets) to avoid optimistic
decimation when an offscreen framebuffer falls back. A boar becomes compact
below 100 projected pixels, returning to full at 125 pixels; hidden slots
and new sessions reset to full. Independent visibility bounds still use
the generated geometry; the player and off-camera enemies are not removed
from the shadow pass.

With shadows on, the actor light-pass mesh is a fixed compact-boar and
full-player representation, independent of camera selection. Compact actors
and the player are generated once and copied with exact index rebasing;
only near boars are generated twice. When every live boar is already
compact the normal shared stream is used. Otherwise the alternate caster
stream is uploaded only on a light-pass refresh, then the camera stream
and its index topology are restored. Existing light-map position and
topology reuse remains intact. No duplicate player construction.
Shadowless rendering generates only the chosen camera geometry. Medium/
low presets, the legacy-boar diagnostic and SDL fallback are unchanged.
This is opt-in while evaluating near-boar contact shadows, visual transitions
and overhead of alternate index uploads, not a claimed universal speedup.

Regression coverage: projected envelope and size-class scaling, invalid
projection fallback, hysteresis and hidden-slot reset; 384 combinations
of the actual mixed camera mesh and fixed caster mesh across 48 poses,
including hidden enemies, compared byte-for-byte with independently built
meshes and ranges; an additional 432 generated boar tessellations spanning
72 headings and three strides checked against the enclosing bounds. The
original 96 cached/uncached actor pose checks are retained. The GLES
shadow readback additionally checks the actual independent-caster path:
changing scene geometry/index topology reuses the light map, modifying
caster geometry refreshes it, and scene indices are restored each time.

Measured result (Linux offscreen Mesa/llvmpipe, 960×600, High, 60 warm-up +
240 frames, uncapped, VSync off; baseline/experimental/experimental/baseline):
the baseline generated 5,289,240 camera and light indices per measured
route; the experimental mode generated 4,898,493 camera and 3,910,704
light indices (7.4% and 26.1% fewer, respectively), 161 cumulative compact
live-boar slot-frames. Static scene workload and final simulation state
(x=2.318, z=2.613, yaw=1.467, defeated=1) are the same. Submitted count
digest is stable within each mode (baseline 10174699211597706291,
experimental 6471757326514556044).

| Mode | Full loop mean (ms) | GPU query mean (ms) |
|---|---:|---:|
| Baseline 1 | 206.017 | 196.017 |
| Experimental 1 | 284.926 | 274.393 |
| Experimental 2 | 299.298 | 285.549 |
| Baseline 2 | 257.843 | 247.436 |

Every run has 239 valid GPU query results. In this noisy software host
the experimental averages are approximately 26% slower, despite the
triangle reduction. Do not enable by default or claim a hardware benefit.
A dedicated position-only light-pass buffer/index cache warrants evaluation
before increasing actor count; the current shared stream must swap index
topology whenever both representations differ. No physical GPU or
120-FPS validation.

Actual integration: strict C++17 native client build, isolated UBSan
actor LOD tests, eight JS tests and isolated legacy smoke passed. GLES3
and forced GLES2 high-detail adaptive smoke images are byte-identical;
the non-opt-in high frame and the 85→70 touch/SDL fallback frames are
byte-identical to the previous main. At the sampled high-detail game
frame the experimental mode changes 450/576,000 pixels by more than five
channel values; average absolute RGB channel difference is 0.00918/255.
This verifies one scene view, not all near-boar shadow quality or LOD
transitions on physical hardware.

Reproduce:
```sh
SDL_VIDEODRIVER=offscreen project-aincrad --gpu --smoke --scale 100 --actor-lod
SDL_VIDEODRIVER=offscreen project-aincrad --gpu --benchmark 240 --benchmark-warmup 60 --benchmark-size 960x600 --scale 100 --benchmark-cap 0 --benchmark-no-vsync --actor-lod
```
Omit `--actor-lod` for the baseline.

### Position-only alternate actor caster stream

Keep the projected-size actor experiment opt-in. When its fixed shadow
geometry differs from the camera geometry, the light pass now uploads
only the three float position components (12 bytes per vertex rather
than the 56-byte shaded vertex) into a lazily allocated independent VBO.
An independent EBO retains the last light topology, so camera/lighting
indices no longer invalidate each other's cache. On a light-map reuse
there is no alternate upload or repacking. For a refresh, the positions
already packed for upload are swapped into the existing caster position
reuse key, avoiding a second per-vertex copy. Both buffers are released
with the GLES renderer. An allocation, upload or draw error in the
optional path falls back to the existing shared-stream path for the
rest of that renderer session. Unshadowed, all-compact/shared-geometry
and normal non-opt-in frames still use the original camera stream.

Use `--actor-lod --legacy-caster-stream` for an exact shared-stream
reference and `--actor-lod` for the packed-stream experiment. The new
benchmark counters distinguish measured packed/shared alternate refreshes
and vertex bytes, packed topology uploads/reuses, and the original
camera/shared topology cache activity. The packed counters count only
successful alternate light-pass work, not the camera vertices, a shared
pass, shadow readback, or warm-up traffic. As before, the standard High
preset has not enabled projected-size actor changes.

A real GLES integration self-test compares complete scene color and
encoded shadow-color images between the two indexed light-pass paths.
It checks camera-only geometry/topology edits reuse the existing map,
then a caster position edit refreshes it without re-uploading unchanged
light indices, a caster topology edit uploads the new light indices,
and the camera's index topology is correctly restored throughout.
The shared-stream reference and previous actor pose, bounds and shadow
tests are retained.

Linux offscreen Mesa/llvmpipe, High 960×600, 60 warm-up plus 240 measured
frames, uncapped/no VSync, both modes with `--actor-lod`. Each of the
four ABBA runs preserved digest 6471757326514556044, camera/light index
sums 4,898,493/3,910,704, 161 compact live-boar slot-frames and identical
simulation endpoint x=2.318, z=2.613, yaw=1.467, defeated=1. Each refreshed
the alternate map 240 times, no allocation fallback. Results:

| Mode | Alternate vertex bytes | Total topology uploads | Loop mean (ms) | GPU query mean (ms) |
|---|---:|---:|---:|---:|
| Shared 1 | 69,695,360 | 480 | 284.379 | 271.869 |
| Packed 1 | 14,934,720 | 5 | 300.549 | 287.463 |
| Packed 2 | 14,934,720 | 5 | 305.261 | 294.674 |
| Shared 2 | 69,695,360 | 480 | 309.792 | 297.613 |

Packed alternate vertex traffic decreased by 78.6%; uploads of index
topology decreased from 480 shared swaps to one packed light and four
camera uploads (239/236 respective reuses), a 99.0% reduction in
topology upload calls. GPU query coverage was 239/240 each. Mean loop
and GPU times were approximately 2.0% and 2.2% higher, respectively,
in a drifting software-only environment; no demonstrated frame-time
speedup, and no real-device result. Keep actor LOD opt-in, with the
packed layout its default because of the measured traffic reduction
and exact output, and retain the shared diagnostic. Further work should
reduce duplicated geometry preparation, not assume bandwidth alone is
the bottleneck.

Actual verification: strict C++17 client build, the UBSan actor-selector
test, eight Node unit tests and isolated legacy smoke passed. The
complete shared/packed test scene and shadow readbacks are byte-exact
on GLES3 and forced GLES2. Standard high screenshots match the prior
main, and adaptive high screenshots match both APIs and the previous
shared stream (SHA256 f28a71d2148b9913fdfed6163e34a0652b629c3b70c7bdd90a7fb4420601af79).
The medium/low touch transition and SDL fallback screenshots also match
the previous main byte-for-byte. These are scoped rendering tests, not
a physical 120 FPS certification.
Two additional 60-frame/30-warm-up checks (ordinary High with shadows,
and experimental High with shadows disabled) each reported zero
alternate refreshes, vertex bytes and packed topology work; the normal
shadow tier was 2, the explicitly disabled shadow tier 0.

### Original directional-lit cloud layers

The High diffuse sky now optionally uses a second procedural 512×512
periodic RGBA weather texture instead of the older 256×256 field.
Broad weather regions and domain-warped multi-scale cloud billows leave
open blue areas. The CPU bakes optical coverage (R), fixed along-sun
column transmittance (G), independent high cirrus (B) and local thickness
(A); five weighted periodic up-sun taps follow the existing scene light
direction. This is a bounded column approximation, not a physical
volumetric ray marcher or weather simulation. Cool underside illumination,
warmer exposed rims, a restrained forward-scattering lobe and
approximately linear layer compositing improve cloud depth cues. The
original horizon/aerial response, direct sunlight, camera and sky depth
order are preserved; the higher layer is behind the main cloud sheet.

The shader uses two texture fetches for the high sky, as before, and no
additional fragment sampler, world draw, marching loop, varying, or
scene framebuffer. The new POT texture has linear mipmaps and standard
repeat; this adds approximately 1.33 MiB of RGBA8 GPU texture storage
with its mip chain, generated once locally. The lower quality/SDL tiers
are unchanged; allocation/upload failure keeps the old sky. Use
`--legacy-clouds` for the prior high weather field, `--no-atmosphere`
for the previous low-sky diagnostic.

CPU regression tests verify deterministic bytes, periodic column
fields, optical coverage and the baked directional response including
wrapped taps. Of 262,144 texels, 95,752 have coverage below 10/255 and
63,597 above 235/255; 71,037 have transmittance below 75/255;
20,284 have cirrus above 127/255. In 1,104 sampled columns the stored
light transmittance differs from the reversed-direction estimate by more
than eight byte values. The actual GLES sky regression now checks
opacity/depth order equivalence in both tiers, clear lower-horizon
continuity, and visible changes in the upper sky.

Integration: strict C++17 native build, isolated UBSan atmosphere test,
eight Node tests and isolated legacy smoke pass. GLES3 and forced GLES2
both report 852 changed upper-sky pixels in the 64×64 test, zero
changed lower-sky channels, and exact sky-first/sky-last depth order
parity. The normal new High screenshot is byte-identical on both APIs
and sky-first/sky-last (SHA256
bbdb807ca5c3b4e7edf70baf6959bfd9ec8fdcda668409fd8619723efd27cb7f).
The legacy high straight/orbit screenshots, GLES2 85→70 touch and
SDL touch fallback match the preceding main byte-for-byte. Comparing
new/legacy 960×600 captures on High, the straight/orbit view changes
31,807/40,422 pixels by more than five channel values (mean absolute
RGB channel difference 0.9695/1.7702 of 255). Differences are confined
to sky-visible portions in the top 79/90 scanlines; scene materials,
geometry, shadows and HUD retain their original rendering.

Same-system ABBA check (Mesa/llvmpipe, 960×600 High, 60 warm-up plus 240
frames, uncapped/VSync off):

| Mode | Loop mean (ms) | GPU query mean (ms) |
|---|---:|---:|
| Legacy 1 | 285.537 | 273.642 |
| Directional cloud 1 | 283.107 | 272.110 |
| Directional cloud 2 | 288.252 | 277.715 |
| Legacy 2 | 290.195 | 278.513 |

Each run reports 239 valid GPU samples, identical submitted count digest
10174699211597706291, and identical route endpoint x=2.318, z=2.613,
yaw=1.467, defeated=1. New versus legacy means differ by under 1%;
comparable on this software host, no proven physical-device speedup
or 120-FPS result. The new cloud field is default High with the exact
legacy mode retained.

Reproduce with `project-aincrad --gpu --smoke --scale 100` and append
`--legacy-clouds` for the reference. Use `--orbit-smoke` to inspect
another orientation.

### Original verge wildflower refinement

The experimental high-detail 60-triangle botanical model replaces the
previous 20-triangle flat flower at the same 72 authored scenery positions:
a curved tapered triangular-section stem (12 faces), three folded
lanceolate leaves (12), five gently cupped rounded petals (30), and
a raised pollen dome (6). Three coherent original color families per
existing flower cluster (cream, gold, violet), with distinct poses,
radius, curve and orientation per plant, give natural visual variation.
The greenery uses existing foliage/grass-blade materials; petals use
the existing flat material, with local pigment variation and actual
surface normals. No new texture, sampler, shader program, per-frame
deformation, placement, collision, gameplay, or shadow caster. The
small high-tier flowers remain static scenery rather than obstacles.
Use `--refined-flowers` to enable the detailed mesh in High; the original
mesh remains the default (or explicit `--legacy-flowers`). Lower presets
retain their prior scenery policy.

The test checks all 72 real existing anchors, independent repeatability,
12+12+36 material faces, exact outward winding/normal alignment and
bounded ground/road clearance. Existing non-flower/low mesh positions and
materials match their reference, and scenery face/caster budgets remain
below their limits. Refined high scenery totals 11,730 faces versus
8,850 before (+2,880); the 2,646 scenery shadow-caster faces and
1,260 low scenery faces are unchanged. There are 15 cream, 30 gold and
27 violet flowers, sharing a family within each three-plant cluster.
The geometry is original field art, not claimed canon botany.

Visual and performance verification: strict C++17 client, isolated
UBSan scenery test, eight Node unit tests and isolated legacy smoke
pass; real GLES3 and forced GLES2 refined high images are byte-identical
(SHA256 1ba2bf33942402d2c4282ff2008c3d9d9a5adabd6125c28966ff9fb6e6f30b19).
The unrefined reference matches preceding main exactly; the GLES2
85→70 touch and SDL touch paths are unchanged. In the standard straight/
orbit 960×600 images there are 723/596 pixels changed by more than
five channel values (mean RGB difference 0.0505/0.0425 of 255).
A temporary diagnostic-only close camera at one of the existing verge
clusters, not a code change to the shipped camera, verifies the same
world renderer with raised blossoms, curved stems and folded leaves:
8,169 pixels changed by more than five values, mean difference 0.7229/255.
At ordinary third-person distance the refinement is subtle.

Mesa/llvmpipe High, 960×600, uncapped/no VSync, 60 warm-up and 240
frames, reference/refined/refined/reference:

| Mode | Loop mean (ms) | GPU query mean (ms) |
|---|---:|---:|
| Reference 1 | 306.716 | 294.962 |
| Refined 1 | 335.872 | 323.187 |
| Refined 2 | 310.114 | 298.028 |
| Reference 2 | 300.659 | 288.079 |

239 GPU samples in every run, identical simulation endpoint (x=2.318,
z=2.613, yaw=1.467, defeated=1), static shadow copies/refreshes 240,
same actor/grass/woodland workload; submitted count digest changes from
10174699211597706291 to 14717019408635858201 with the expanded static
geometry. The sampled main frame submits 25,164 rather than 20,844
static vertices in the same 29 spans and three driver calls. Mean
timings increase by about 6.4% loop/6.5% GPU in this noisy software
environment. Because most of the extra faces add little at distant
pixel sizes, the refined model stays opt-in pending a projected-size
plant LOD or a tighter visibility path. Do not claim a hardware
performance win or physical 120 FPS.

### Projected-size wildflower cluster LOD

The experimental `--adaptive-flowers` mode moves the same 24 existing
three-bloom verge clusters into the renderer's static vegetation range
path. The high scene keeps the previous 20-triangle bloom as the far
tier and selects the 60-triangle cupped bloom only for a sufficiently
large plant. The low scene has no flower geometry, as before. Each
object has one shared union bound across both variants and a separate
maximum individual plant extent; the stable approximate projected
extent uses nearest-cluster distance, not the larger three-plant width.
Hysteresis enters the refined tier at 42 projected pixels and returns
to the previous flowers below 32; unknown/near projections retain
detail. No live mesh regeneration, shadow caster, draw program,
placement or collision changes. Both variants preserve all anchors.
The group selection and visibility are independent of ground-cover
and dense-grass toggles, with dedicated flower counts. The original
tree/card range indices and no-card/airy canopy fallbacks are preserved
using empty card ranges after the tree objects.

Use `--refined-flowers` for the full refined scenery reference and
`--legacy-flowers` for the full original legacy static path. With
`--adaptive-flowers --no-vegetation-lod` the high scene retains legacy
flowers with the tighter cluster visibility; lower quality presets
and disabled scenery cannot introduce them. This experiment remains
explicitly selectable while measuring workload and close-range parity.

Tests: exact 24 groups/72 source anchors, union geometry ranges and
individual extent, high/low hysteresis and invalid fallback, high/low
scene visibility, no new flower triangles in low quality, independent
flower statistics, disabled vegetation LOD and cover-only selection.
Scenery, vegetation, dense grass, leaf cards and airy canopy regressions
run under the strict native UBSan test configuration; the native
smoke uses the real GLES static geometry, not a synthetic renderer.

Integration: strict C++17 client; five targeted UBSan native tests,
eight Node tests and isolated legacy smoke pass. Actual GLES3 and
forced GLES2 adaptive High straight image and default legacy image
are all byte-identical to preceding main
(bbdb807ca5c3b4e7edf70baf6959bfd9ec8fdcda668409fd8619723efd27cb7f).
Straight/orbit adaptive frames match the original third-person images
exactly at those camera distances. Both 85→70 GLES2 touch and SDL
fallback screenshots are unchanged. The sampled high frame draws ten
compact clusters, no refined cluster, and 1,800 flower vertices; total
static vertices 20,484 versus 20,844 legacy and 25,164 full-refined,
still three driver calls (39 versus 29 spans). Same static caster
vertex count and shadow policy.

In a prior matched temporary close-camera setup (not shipped camera
code), the actual adaptive world draws three compact and two refined
clusters (1,620 flower vertices), preserves the visible foreground
cupped cream blossoms, and differs from the fully refined screenshot
by just 311 pixels above five channel values (mean .02298/255);
versus full legacy 7,858 pixels differ (mean .69994/255). The original
flower color and folded leaves are retained at close range, while
distant clusters stay on the original budget.

Mesa/llvmpipe High, 960×600, 60 warm-up and 240 measured frames,
uncapped/no VSync, legacy/adaptive/adaptive/legacy:

| Mode | Loop mean (ms) | GPU query mean (ms) |
|---|---:|---:|
| Legacy 1 | 265.224 | 255.601 |
| Adaptive 1 | 285.898 | 274.520 |
| Adaptive 2 | 306.479 | 294.394 |
| Legacy 2 | 301.309 | 290.221 |

All runs yielded 239 GPU queries, the same route endpoint x=2.318,
z=2.613, yaw=1.467, defeated=1, and unchanged shadow casters/240
refreshes. Adaptive submitted count digest 17665111654896618451
versus legacy 10174699211597706291; each adaptive run submitted
418,140 flower vertices in 2,323 compact cluster-frames and **zero**
refined cluster-frames. This route does not approach close-range
blooms, so it measures the compact visibility/path overhead, not
the high-detail near case. Adaptive averages were about 4.6% slower
loop and 4.2% slower GPU in the drifting software host, despite tighter
visibility. Keep both flower refinement modes opt-in rather than
increase default rendering workload. The close-camera result verifies
visual selection, not real-device frame rate. No 120 FPS or AAA claim.
Four additional 60-frame/30-warm-up integration checks on GLES3
confirm the fallback path: dense grass disabled with airy canopy,
dense grass disabled with solid canopy, and vegetation LOD disabled
each produce exactly 699 compact cluster-frames, 125,820 flower
vertices and zero refined clusters; no duplicate flower draw through
the cover-only pass. Disabling scenery produces zero flower frames
and vertices. All checks complete successfully.

### Curved near-meadow grass blades at the same vertex budget

The native dense grass High shared tuft now uses narrower leaf sheaths,
broader lower-mid blades, varied middle bends and three reclining outer
leaves with longer lean and lower tips. The first four blade centers
and tips remain co-located with the existing low template; low positions,
normals and color tint are byte-identical to the original. The shared
high template still contains seven blades and 21 triangles; the low
template has four blades/four triangles. Original instance positions,
yaw, width/height fields, colors, 144 patch layout, all LOD thresholds,
instance/index traffic, wind shear, bounds and shader are unchanged.
No new sampler, draw call, texture, or per-frame allocation. The new
high shape uses the existing per-vertex inverse-scale/wind normal
transformation; use `--legacy-tufts` for the exact old high template.
The lower/SDL/optional dense-grass-off paths are unchanged. The existing
`--legacy-grass-light` remains an independent lighting diagnostic.

Strict UBSan CPU tests verify all original and curved faces are
nondegenerate and finite, share the same triangle counts, the low mesh
and its lighting are exact, each high root center and first four tips
are stable, roots narrow and middle widths increase, outer blades lean
farther at lower height, normals are unit and perpendicular to blade
width, and every original/new transformed vertex with wind padding
stays inside existing cluster and road/boundary bounds across all
11,035 tuft instances. The actual existing GLES grass light readback
continues comparing equal silhouettes with/without lighting.

Integration: strict C++17 native client build, isolated UBSan dense
grass test, eight Node tests and isolated legacy smoke pass. Actual
GLES3 and forced GLES2 new high image are byte-identical
(ecfd203b7f66febe0f389992eca922c995b7ad39ae4774c0718148b61814016e).
`--legacy-tufts` matches prior main byte-for-byte; the GLES2 85→70
touch and SDL touch images are unchanged. At 960×600 the normal
straight/orbit captures differ in 13,914/5,076 pixels above five
channel values (mean absolute RGB channel difference .6937/.2323 of
255). The same temporary close-camera setup previously used for
flower QA (not a shipped camera change) shows narrower grass bases,
more relaxed lateral shoots and broad leaf middles: mean absolute
difference 3.5196/255, 75,694 pixels above five. The flowers, ground,
trees and scene structure are retained. Fine detail is still a
stylized low-poly leaf kit, not photoreal imagery.

Mesa/llvmpipe High, 960×600, uncapped/no VSync, 60 warm-up and 240
measured frames, legacy/curved/curved/legacy:

| Mode | Loop mean (ms) | GPU query mean (ms) |
|---|---:|---:|
| Legacy 1 | 282.108 | 271.366 |
| Curved 1 | 272.620 | 263.102 |
| Curved 2 | 316.180 | 304.494 |
| Legacy 2 | 298.459 | 288.213 |

239 GPU queries each, identical submitted count digest
10174699211597706291, actor/vegetation/static counts, grass peak
2,460 instances and 22,777 triangles, and route endpoint x=2.318,
z=2.613, yaw=1.467, defeated=1. Mean loop/GPU times are about
1.4% higher in the drifting software environment, comparable within
the observed spread. Geometry and resource counts are unchanged;
keep the curved High template as the default and retain the
exact diagnostic. No demonstrated physical-device speed gain or
120 FPS certification.
Two extra 60-frame/30-warm-up checks confirm the independent
`--legacy-grass-light` still draws the modern high shape with 21,423
peak grass triangles and lighting disabled, and `--no-dense-grass`
submits zero dense instances/triangles/draws. Both complete.

### Original dressed tower mouldings and battlements

The experimental dressed-trim variant of the high-detail field-test ruin's existing recessed photo-faced shafts
and 13 beveled arch voussoirs remain unchanged. Replace the nine plain
open-bottom trim boxes per tower with stepped cut-stone plinth/cornice,
three beveled shaft bands, four octagon-cornered merlons and four low
parapet links between the merlons. The authored maximum tower height
9.75 m, coping width/depth 3 m, base 2.9×3.1 m, shaft joins and original
visual footprint remain unchanged. The new trim uses the already
supported CutStone material and actual sloped surfaces for lighting,
rather than coplanar decoration or more photo texture charts. This is
original decorative scenery, not an assertion of canonical gate art or
new collision, traversal or tower gameplay.

Each component is a closed rectangular/octagonal profile with convex
quad caps and consistently outward render normals. The two towers'
closed authoring kit has 920 triangles. The 84 hidden lower-cap
triangles (their supporting ground, shaft or cornice already occupies
that plane) are omitted from the runtime scene and static caster
meshes, leaving 836 triangles versus the earlier 180 open-bottom
box triangles. The added 656 static triangles introduce no extra
shader, texture, dynamic geometry, or driver call. The low tier and
the earlier full gate diagnostic remain unchanged. Use
`--dressed-trim` for the new experimental trim and `--legacy-trim`
(the default) for the exact original trim while retaining the refined
shafts and arch.

The native UBSan stone/facing test validates closed component edge
pairs, both triangles' winding/area, exact original profile envelope,
shaft joins, band heights, material/photo flags, 42 buried cap quads,
the original 84 shaft photo vertices and existing arch/shaft checks.
The actual final high screenshot with buried caps omitted matches
the all-caps development render byte-for-byte, and reduces 252
unused static vertices while retaining the visible profile.

At the sampled 960×600 high frame, the final scene submits 22,812
static vertices rather than 20,844 (same 29 spans, three driver
calls); the static scanned-rock-plus-scene shadow caster count is
38,076 rather than 36,108. The cached static shadow map still handles
the architecture, without changing actor casters or dynamic workload.

Strict C++17 native client, UBSan stone/facing regression, eight Node
tests and isolated legacy smoke pass. Actual final high screenshot
matches across GLES3 and forced GLES2, including the all-caps test
frame (44469335330eff5960b9482d5e292c226c52587180661ff0bd10d978326bfc84).
`--legacy-trim` matches preceding main byte-for-byte; GLES2 85→70
touch and SDL touch are unchanged. The new straight 960×600 capture
changes 8,700 pixels by more than five channel values, mean absolute
RGB channel difference .3797/255. A temporary close-camera QA view
of the left tower using the real renderer/materials (not a shipped
camera change) changes 24,728 pixels above five, mean 1.0297/255.
The sloped plinth/bands, larger cut-stone cornice, corner bevels
and low parapet are clearly distinguishable from the old square
boxes while the photo shaft, recessed slit, arch curve and landscape
remain unchanged.

Mesa/llvmpipe High, 960×600, 60 warm-up and 240 measured frames,
uncapped/no VSync, legacy/dressed/dressed/legacy:

| Mode | Loop mean (ms) | GPU query mean (ms) |
|---|---:|---:|
| Legacy 1 | 291.894 | 280.241 |
| Dressed 1 | 330.481 | 317.438 |
| Dressed 2 | 295.942 | 283.799 |
| Legacy 2 | 288.479 | 276.785 |

Every run yielded 239 GPU queries, identical route endpoint x=2.318,
z=2.613, yaw=1.467, defeated=1, and unchanged actor/vegetation workload.
Static caster vertices rose from 32,328 to 34,296 in the high source
(the scanned-rock path replaces its static rock representation). All
four measured 240 static shadow copies and no static rebakes/full
rasterizations. Submitted count digest is stable for each geometry
(legacy 10174699211597706291, dressed 13006855500896752819).
Mean loop/GPU increased about 7.9% on this variable software host.
Keep the detailed trim opt-in (`--dressed-trim`) until a compact
distance-tier or physical-device test supports enabling it. The
previous high art remains default, and the art upgrade is available
for close inspection. No physical-device speed or 120 FPS claim.

### Ground-level masonry weathering

The original stone facing, dressed blocks and procedural masonry fallback
now share a continuous world-space rising-damp and moss treatment. One
smooth bounded two-dimensional lattice noise projected across all faces
breaks up the height limit; existing surface luminance provides finer
crevice variation. The material darkens and slightly softens wet mineral,
while matte green moss increases roughness and modestly deepens occlusion.
The shader preserves geometric normals, visibility and the underlying
photo/stone detail. No new texture sampling, samplers, UV charts,
vertices, draw commands, collision or shadow geometry are required.
Weathering fades from 26 to 48 m and is zero above 3.4 m; the height
envelope varies with the patch. High-detail stone enables it by default;
`--legacy-stone-weather` renders the previous dry material and
`--weathered-stone` explicitly enables it. Lower detail, actors, and the
SDL debug rasterizer retain the original path.

The actual GPU material A/B diagnostic samples the photo, masonry and
CutStone programs at ground level, above the weather limit, beyond its
distance fade, with medium/low detail, and with unrelated rock/grass.
High near stone changes 25,120 pixels across three rendered test quads;
13 dry control cases have no channel deviations greater than one.
The no-photo/unified fallback diagnostic changes 16,772 pixels across
two near stone quads with 10 unaffected control cases. GLES3 and forced
GLES2 high frame captures match exactly
(`d87173239bb2e88b283ca4d6fe4c8ce61b4a635b5a8b5d8c17818a2d47cf51bc`).
The legacy capture matches the preceding main byte-for-byte
(`ecfd203b7f66febe0f389992eca922c995b7ad39ae4774c0718148b61814016e`).
The 85→70 touch smoke and SDL touch captures also match previous main.
The ordinary high frame changes 12,265 pixels by more than five RGB
channel values, mean absolute difference .4299/255. A temporary close
camera QA frame with dressed mouldings changes 13,310 pixels above five,
mean .4428/255. The photo-facing stones retain their fine relief as
the lower portion and plinth show irregular damp green/brown shading.
Strict C++17 client, UBSan material and stone/facing tests, eight Node
tests and isolated legacy smoke pass.

Mesa/llvmpipe offscreen High at 960×600, 60 warm-up / 240 measured
frames uncapped/no VSync (dry/weather/weather/dry):

| Mode | Loop mean (ms) | GPU query mean (ms) |
|---|---:|---:|
| Dry 1 | 310.103 | 298.734 |
| Weather 1 | 312.496 | 299.911 |
| Weather 2 | 300.164 | 290.386 |
| Dry 2 | 307.487 | 295.520 |

All four runs recorded 239 GPU queries, the same submitted-count digest
10174699211597706291 and 240 static shadow copies with no static
rebakes or full rerasterizations. The mean loop and GPU differences
(about -0.8% and -0.7%) are within this software host's variability,
not a speedup claim. The material is enabled for High because there
is no measured consistent regression and no new render resources.
No physical-device performance or AAA-fidelity milestone is claimed.

### Eroded hillside palette and static sample reuse

The original non-playable scenic rings now have an authored High
palette based on terrain curvature, slope, aspect and altitude. Three
metre finite-difference curvature identifies hollows, warped
soil/moisture fields vary weathered slopes, and dry grass gives way
to ochre and light mineral on the steeper faces. The old color fades
into this palette over the first 14 m outside the flat field. The
playable boundary remains exactly RGB (94,126,65) and all landscape
positions, normals, UVs, topology, scenery anchor heights and collision
are unchanged. High uses the new palette by default;
`--legacy-hill-palette` restores dry original colors and
`--eroded-hills` explicitly requests it. Lower tiers and the
`--legacy-landscape` geometry are unchanged. Both the GLES and SDL
paths consume the same authored vertex colors, without a new shader,
texture, GPU memory layout, draw, or dynamic operation.

A short-lived CPU cache shares every 2 m-grid sample across adjacent
faces during each static mesh build, in both palettes. The 2,088
triangles originally evaluated 6,264 samples (including expensive
height and normal noise); 1,104 exact unique grid samples suffice
(82.38% fewer evaluations). The cache holds at most 145×145 samples
and validity bytes, allocated on the heap and released after the
static mesh is built. The UBSan landscape test compares every cached
and uncached value, positions, normals and RGB exactly, preserving
the complete stitched-area, root-height and seam tests. 1,056 of
1,104 unique colors differ in the new palette; mean green-minus-red
contrast for steep vs gently sloped control samples is -1.69 vs 17.90,
showing increased exposed mineral without changing mesh shape.

The optional strict C++17/O2 CPU microbenchmark (build
`engine/tests/landscape_test.cpp` and run with `--benchmark`) rebuilds the 6,264
sample stream 50 times per run (3 warmups, dry/cached/cached/dry for
each palette, identical output digests). Milliseconds per build:

| Palette | Direct 1 | Cache 1 | Cache 2 | Direct 2 |
|---|---:|---:|---:|---:|
| Original | 22.1678 | 4.4982 | 6.6221 | 30.7039 |
| Eroded | 41.1614 | 7.6231 | 12.3755 | 41.0286 |

The direct/cached digests are identical for the original palette
(16290954401230015667) and eroded palette (13169062551018715327).
This is static sample-generation work only, not whole-application
startup time or frame performance. The early actual straight capture
changes 46,183 pixels by more than five RGB channel values, mean
absolute difference .8823/255. Folds now have subtle darker vegetation
and warm slopes, while the existing field, stone gate and horizon
remain intact. The scene is still an original bounded development
test with no new canon floor or physical-device FPS claim.

The final strict native build's High default straight capture matches
the uncached early version and forced GLES2 exactly
(`dc02de54c1dc63cce2dc909613d97775b0afe79e0e316ef8b2fde0be7d0315d7`).
The final cached legacy-palette capture matches the preceding main
byte-for-byte (`d87173239bb2e88b283ca4d6fe4c8ce61b4a635b5a8b5d8c17818a2d47cf51bc`).
In the actual orbit capture the new palette changes 20,280 pixels by
more than five channel values, mean .3834/255. The actual 85→70 touch
smoke and SDL touch captures match previous main exactly. Strict native
client, UBSan landscape, all seven GPU/SDL interaction runs, eight
Node unit tests and isolated legacy smoke pass.

Mesa/llvmpipe offscreen High 960×600, 60 warm-up / 240 measured
frames, uncapped/no VSync (original/eroded/eroded/original palette):

| Palette | Loop mean (ms) | GPU query mean (ms) |
|---|---:|---:|
| Original 1 | 338.197 | 327.658 |
| Eroded 1 | 306.838 | 296.696 |
| Eroded 2 | 311.741 | 301.188 |
| Original 2 | 316.079 | 304.529 |

Every run recorded 239 GPU queries, identical route endpoint x=2.318,
z=2.613, yaw=1.467, defeated=1, identical submitted-count digest
10174699211597706291 and 240 static-shadow copies with no static
rebakes or full rerasterization. The straight frame retains 20,844
submitted static vertices in 29 spans/three driver calls, and 36,108
static shadow caster vertices. The roughly 5% lower measured mean is
not a frame-speedup claim: the palette changes only static color
values and this software host varies substantially. Keep the new
High palette enabled because it has no added per-frame workload.

### Natural distant woodland impostor foliage

The far woodland color/normal atlas can now bake from much richer
original trees rather than the six shared low-poly live forest
templates. The broadleaf source uses the existing organic, connected
trunk, root-flare and nested/fringed crown model (1,614 source triangles).
The new conifer has nine irregular whorls of tapered branch sprays,
inner buds, bark branches and a small terminal leader (6,098 source
triangles). Its needles and gaps are actual bake-only geometry, not
painted transparent pyramids. The original conifer and broadleaf
mid/near meshes remain unchanged. Both bake sources fit the prior
mid-tier radial and vertical envelope; quad extents, root anchor,
placement, direction count, LOD bounds and live geometry stay the same.

The existing supersampled atlas still uses eight directions per species,
64×64 tiles in two premultiplied 256×256 RGBA textures, identical
coverage/depth discard, texture units, mip levels, instance layout,
and two runtime triangles per ultra tree. No extra live geometry,
texture memory, sampler, shadow, physics or draw is required. The
natural foliage atlas is the default when instanced impostors are
available. `--legacy-forest-impostors` restores the previous bake,
`--natural-forest-impostors` explicitly selects this one, and
`--no-forest-impostors` remains the six-mesh fallback. Invalid new
coverage automatically falls back to original views.

The native UBSan forest test verifies new source triangle areas,
deterministic bytes, finite unit normals, exact old atlas extent,
both directional premultiplied atlases through all aligned mip
levels, and unchanged 160 placements/LOD. All 16 tiles have viable
coverage and transparent gutters; 8,022 alpha texels change from
the old atlas. Conifer partially covered texels increase from 1,034
to 1,750, with total coverage similar to the original. The
actual enlarged source atlas reveals more rounded broadleaf edges,
an irregular branching crown and a less geometric evergreen
silhouette. The tiny far trees in the normal development view
remain stylized and this is not an AAA or complete-world milestone.
The actual GPU diagnostic renders two ultra trees with 2,283 green
pixels vs 2,115 for the old atlas, verifies repeated frame equality,
rotation changes, zero repeated instance upload bytes, four triangles
and no GL errors; GLES3 and forced GLES2 agree. High straight
visible changes are subtle: 374 pixels differ by more than five RGB
channel values, mean .01185/255, while the much larger mid-range
meshes are unchanged. The native client, UBSan forest, eight Node
tests and isolated legacy smoke pass.

The actual High new capture has identical bytes on GLES3 and
forced GLES2 (`6c5b21edb51735ae8946e1795086001e638cab1bc9ac20fb2ef854522882f411`);
the original-atlas capture is identical to the preceding main
(`dc02de54c1dc63cce2dc909613d97775b0afe79e0e316ef8b2fde0be7d0315d7`).
The actual orbit view changes 607 pixels above five levels, mean
.01821/255. The 85→70 touch and SDL touch frames remain byte-identical
to preceding main. The no-impostor fallback smoke passes with the
two ultra trees rendered as 120 triangles and zero impostors
rather than four triangles and two impostors. The sampled real
high scene still submits 43 distant trees, 4,192 triangles and
five draws (11 impostor instances), unchanged from previous main.

An isolated C++17/O2 bake microbenchmark (one warm bake per type,
five bakes per measured run, validates the atlas and hashes every
byte) measured original/natural/natural/original: 206.376 / 294.629 /
270.814 / 222.729 ms mean per bake. Repeated digests agree within
each source (7948706268629550746 and 17964255316930015260).
This roughly 68 ms mean one-time CPU overhead is not live frame
work. Temporary bake meshes are discarded after atlas generation;
the uploaded two RGBA base levels remain 512 KiB in total
(about 683 KiB with mipmaps). The separate final strict default
and explicit legacy builds reproduce their tested high captures
byte-for-byte. No physical-device startup or FPS estimate is made.

Mesa/llvmpipe offscreen High 960×600, 60 warm-up / 240 measured
frames uncapped/no VSync, original/natural/natural/original:

| Atlas | Loop mean (ms) | GPU query mean (ms) |
|---|---:|---:|
| Original 1 | 259.594 | 250.032 |
| Natural 1 | 256.001 | 246.352 |
| Natural 2 | 279.389 | 268.359 |
| Original 2 | 293.089 | 281.351 |

Every run recorded 239 GPU queries, identical route endpoint x=2.318,
z=2.613, yaw=1.467, defeated=1, render-count digest
10174699211597706291 and 240 static-shadow copies without rebakes
or full rerasterizations. The mean loop and GPU query differences
are about -3.1% on this variable software host, not a speedup claim.
The richer atlas is enabled because it preserves the same live
resource/draw workload and improves the ultra source silhouettes
without a measured consistent frame regression.

### Bounded natural-atlas mid-distance band

The richer natural foliage atlas can also replace a limited fraction
of the medium woodland mesh bucket. The original 32/42-pixel
hysteresis and 62/84-pixel near-tier hysteresis remain as a separate
baseline state. The wider High-detail band enters a card below 50
projected pixels and keeps it until 62; a high mesh is never replaced
by the wider band. The 64-pixel tiles hold about 56 visible texels.
This uses the already allocated natural atlas, quad buffers and
instance streams, never adds a shader/sampler/texture or per-instance
GPU attribute, and conservatively includes the camera-facing radius
when culling. The extra history is one CPU byte per placement,
independent of original tier history. It clears when leaving the
wide path, so low/medium quality, disabling vegetation LOD,
full-forest LOD, legacy atlas and missing-impostor fallback retain
their original decisions. The wide band is enabled by default for High when the natural atlas is ready, and explicitly selectable with
`--wide-forest-impostors`; `--legacy-forest-band` restores the former
range with the natural atlas still enabled.

The native UBSan forest test exercises transition hysteresis in
both directions, preservation of the baseline state, switching
quality/path, and conservative instance visibility. At the fixed
real forest frustum it replaces medium meshes with more cards:
19→29 cards, 3,800→2,698 triangles, 48→49 visible instances (one
additional conservatively intersecting card; no original visible
instance lost). The actual GPU diagnostic renders both species at
the same fixed view, samples 45/55/64/55/48 projected-size inputs,
returns to the baseline path, verifies exact repeated readbacks,
zero repeated uploads and expected mesh/card triangle counts.
Actual medium/card covered pixels are 2,411/2,564, with 2,713
visibly changed pixels across the two isolated views. The ordinary
High 960×600 field frame retains 43 woodland instances and five
draws, changes from 11 to 24 cards and 4,192 to 2,552 forest
triangles (-39.1%). The straight frame difference is subtle,
1,351 pixels changing by more than five channels, mean .04470/255.
Existing static shadow, landscape, actor and collision geometry
are unchanged. This is a bounded visual/geometry optimization,
not a physical-device performance or AAA-fidelity milestone.

The actual wide High capture is byte-identical across GLES3 and
forced GLES2 (`edcf07f174269fa9d131bd1b70086f44c827e0a2626ff019dc1d9671bcd87513`).
The original-band comparison is byte-identical to preceding main
(`6c5b21edb51735ae8946e1795086001e638cab1bc9ac20fb2ef854522882f411`).
The orbit frame changes 1,343 pixels above five levels (mean
.03247/255). The actual 85→70 touch and SDL touch frames are unchanged;
explicit legacy atlas plus the wide request and no-impostor fallback
plus the wide request are both identical to their earlier reference
captures. The strict native build, UBSan forest test, eight legacy
Node unit tests and isolated smoke pass. No new full-LOD or
no-LOD path is created; those decisions are exercised in the
independent CPU hysteresis test.

Mesa/llvmpipe offscreen High at 960×600, 60 warm-up / 240 measured
frames uncapped/no VSync, original/wide/wide/original:

| Band | Loop mean (ms) | GPU query mean (ms) |
|---|---:|---:|
| Original 1 | 143.375 | 136.514 |
| Wide 1 | 148.997 | 142.227 |
| Wide 2 | 159.257 | 151.175 |
| Original 2 | 175.539 | 168.461 |

Each run has 239 GPU query samples and identical route endpoint
x=2.318, z=2.613, yaw=1.467, defeated=1, 240 static-shadow copies
and zero static rebakes/full rasterizations. Peak woodland inputs
remain 57 instances and five draw calls, with peak impostors
20→37 and peak forest triangles 5,112→3,024 (-40.8%).
Total instance upload bytes rise slightly from 37,224 to 42,408
over the 240 measured frames (5,184 additional bytes);
the submitted-count digest is stable within each band
(10174699211597706291 original, 4541105663901163638 wide).
The mean loop and GPU time differ by about -3.3%/-3.8%, but the
individual software host results vary substantially; this is not
a physical FPS or speedup claim. The wider band is enabled for
High because the visible change is small and the measured triangle
reduction is substantial without a consistent frame regression.

The final strict binary reproduces the tested wide and original
band High captures byte-for-byte. The no-culling reference also
matches the new default exactly; final full-forest-LOD and
no-vegetation-LOD captures match the previous main under the same
flags (`66120874e5e60777c73c21d2639f87a441cfcfecfce375861c5c9bd94605a914`
and `24fb4223e0630311cbc244ffc8bd1129b04d494f181d98b872b8ad5b3e2a6d23`).
All actual entry-point smokes passed.

### Layered live conifer meshes

The High-detail scenic conifers no longer need to be stacks of solid
triangular pyramids. The new original conifer geometry has tapered
opaque branch sprays arranged in irregular overlapping whorls,
a narrower dense interior, bark trunk and top leader. High scene
medium trees use a compact 238-face mesh (five whorls); the actual
near forest tier uses 426 faces (six whorls) instead of 138.
The five original shared template buffers other than high conifer
are unchanged. An additional medium conifer buffer is used only for
the High scene; ordinary low/medium presets retain the original
102-face medium mesh. Both refined models use the exact original
union of local bounds and ground anchor, so no placement, culling,
collision, existing near/medium thresholds or shadow caster changes.
The reference medium mesh remains the source for atlas extents;
both legacy and natural impostor atlases match their prior bytes
exactly. Runtime draws, instance layout, lighting shaders, texture
units and material textures are unchanged. Additional static
vertex storage is 56,808 bytes (the 238-face template and the
288 extra high faces at 36 bytes/vertex).

The `--layered-conifers` option requests the refined models,
and `--legacy-conifers` restores the original templates.
The shared eight-face spray helper is also used unchanged by the
much denser bake-only conifer source, rather than copying its
normal/UV generation.

The strict UBSan forest test validates deterministic new mid and
high mesh bytes, exact bounds, finite unit normals, nondegenerate
triangles, preserved root/crown extent, all five untouched
templates, exact 160 original placements, both unchanged atlases,
and the existing wide-band/culling/mip tests. The new high conifer
has 14 wood and 412 foliage faces. An enlarged source-render QA
of eight view directions shows individual uneven branch tips and
gaps rather than straight pyramid skirts. The actual High scene
crop on the right horizon confirms the compact live mid mesh
also renders those uneven tips and branch lobes. The ordinary
High field frame changes 2,808 pixels above five RGB values
(mean .11372/255), and retains 43 woodland instances, five draws
and 24 impostors. The per-frame forest geometry changes from
2,552 to 3,096 triangles (+544, four refined medium conifers);
this is still below the 4,192 triangle workload before the
wider natural atlas band. The actual high/medium/ultra diagnostic
continues to pass the repeated/cache/rotation checks. The
wide-band actual mid/card diagnostic with the new medium mesh
has 2,174/2,564 covered pixels and 2,528 changed pixels,
with unchanged hysteresis and repeated upload checks.

The actual layered High frame agrees byte-for-byte across GLES3,
forced GLES2 and the no-culling reference
(`872db2001f3e25c13392e975c4ab4821569ed3753d54aa7f3d1b20b9534c9a6d`).
The legacy conifer frame is identical to preceding main
(`edcf07f174269fa9d131bd1b70086f44c827e0a2626ff019dc1d9671bcd87513`).
The ordinary orbit endpoint, 85→70 touch smoke and SDL touch
frames also match the prior captures exactly (no refined conifer
visible in that orbit endpoint). The actual isolated High conifer
diagnostic green coverage changes from 1,011 to 787 pixels
with the narrower irregular silhouette, while medium/lower
and ultra reference paths pass. Strict native build, UBSan
forest test, eight Node unit tests and isolated legacy smoke pass.

Mesa/llvmpipe offscreen High 960×600, 60 warm-up / 240 measured
frames uncapped/no VSync, original/layered/layered/original:

| Conifer meshes | Loop mean (ms) | GPU query mean (ms) |
|---|---:|---:|
| Original 1 | 158.574 | 150.639 |
| Layered 1 | 171.332 | 163.716 |
| Layered 2 | 156.402 | 149.143 |
| Original 2 | 147.181 | 139.783 |

All four runs yielded 239 GPU queries, identical route endpoint
x=2.318, z=2.613, yaw=1.467, defeated=1, 240 static shadow copies
with no static rebakes/full redraws, and the same peak 57 forest
instances, five draws, 37 impostors and 42,408 uploaded instance
bytes over 240 measured frames. Peak forest triangles change
from 3,024 to 3,840, with stable submitted-count digests
4541105663901163638 and 10229813651130466446. The measured average
loop and GPU times rise about 7.2% and 7.7% on this variable
software-only host. The more natural silhouette is useful, but
keep it opt-in via `--layered-conifers` while a compact
branch-volume variant or physical-device tests are evaluated.
The original live models remain the default, and the refined
High foliage is available without changing atlas/LOD settings.
No physical-device FPS or AAA quality claim is made.

### Compact closed conifer branch volumes

The layered live conifer option has a more economical alternative.
Each branch spray retains its root, tip and elevated ridge, but
uses a triangular cross section with lowered side shoulders:
six triangles and five vertices forming a closed volume rather
than the eight-face diamond. The narrow inner core uses a
three-sided tier instead of five sides. Branch counts, directions,
anchors and the main whorl height/shape stay consistent. This
reduces the High-scene medium conifer from 238 to 176 faces and
the near conifer from 426 to 320 faces (26.1% and 24.9% fewer).
The original 102/138-face mesh pair and the more detailed
238/426-face pair remain available. The compact pair stays within
the exact original bounds, including crown height and ground
anchor; both original and natural impostor atlases retain exact
previous bytes. There is still only one draw per populated
medium/near mesh bucket, with no change to instance format,
textures, shaders, shadows, LOD policy or lower presets.
Additional static vertex memory versus the original meshes
is 38,664 bytes instead of 56,808 bytes for the full layered
option.

Use `--compact-conifers` to choose the six-face spray option,
`--layered-conifers` for the fuller eight-face sprays, or
`--legacy-conifers` for the original pyramids. The UBSan native
test validates the standalone compact spray closes all nine
edges with two consistently outward faces, every source
triangle is nondegenerate, deterministic finite unit normals,
exact envelope, unchanged five reference templates and all
160 placements, and byte-identical atlas generation. Actual
High GPU diagnostic green coverage of the near conifer is
777 pixels vs 787 for layered and 1,011 original. The actual
wide-band medium/card diagnostic renders 2,137/2,564 covered
pixels (2,573 changed), with exact repeated reads and unchanged
hysteresis. In the ordinary High field, the four visible
medium conifers add 296 triangles versus the original 2,552
forest triangles (2,848 total), saving 248 triangles versus
the layered 3,096. The direct compact/legacy image difference
is 2,605 pixels above five channel values, mean .10948/255;
compact/layered is 1,097 pixels, mean .02996/255. The enlarged
real horizon crop retains the staggered irregular branch
silhouette very similarly to the fuller option.

The compact High capture agrees exactly on GLES3, forced GLES2
and no-culling reference
(`b4ccfe1200bb70132599bbf3defcd1ada5d6b3c5ba31b8f0a5f827dcf9f7da9d`).
Both explicit layered and legacy captures reproduce their prior
main images byte-for-byte
(`872db2001f3e25c13392e975c4ab4821569ed3753d54aa7f3d1b20b9534c9a6d`
and `edcf07f174269fa9d131bd1b70086f44c827e0a2626ff019dc1d9671bcd87513`).
The orbit endpoint (no refined conifer in view), actual 85→70
touch and SDL touch captures remain unchanged. Strict native,
UBSan forest, all GPU/SDL interaction runs, eight legacy Node
unit tests and isolated legacy smoke pass.

Mesa/llvmpipe offscreen High 960×600, 60 warm-up / 240 measured
frames uncapped/no VSync, original/compact/layered/layered/compact/original:

| Mesh option | Loop mean (ms) | GPU query mean (ms) |
|---|---:|---:|
| Original 1 | 288.975 | 278.085 |
| Compact 1 | 300.957 | 288.238 |
| Layered 1 | 255.552 | 242.755 |
| Layered 2 | 309.653 | 296.960 |
| Compact 2 | 290.704 | 278.619 |
| Original 2 | 297.352 | 283.188 |

All runs record 239 GPU queries, the same final route x=2.318,
z=2.613, yaw=1.467, defeated=1, 240 static shadow copies with no
static rebakes/full redraws, peak 57 distant woodland instances,
five draws, 37 impostors, and 42,408 bytes of instance uploads over
240 measured frames. Peak woodland triangles are
3,024 original / 3,468 compact / 3,840 layered (geometry digests
4541105663901163638 / 13906998343046022048 / 10229813651130466446,
stable for each). The compact mean loop and GPU difference versus
original is about +0.9%/+1.0%, within the software host's run-to-run
variation; the layered runs vary even more. This is not evidence
of a speedup over layered, nor a physical-device performance
qualification. The compact models are the High default because
they retain a similar natural silhouette to the detailed layered
models with fewer triangles and no consistent measured frame
regression versus the original. The two reference options are
preserved. The scene remains a bounded stylized development test.

### Bounded High crafted-alloy reflection

Forged metal on the original player armor, blade and bronze
fittings can now use a rough microfacet-inspired lighting lobe.
The existing authored tint is mapped to bounded approximate linear
conductor reflectance; Schlick color Fresnel, a clamped GGX-style
distribution and Smith-Schlick visibility produce narrower
roughness-dependent direct highlights. The direct term still
uses the ordinary shadow visibility. A low-frequency analytic
sky/ground reflection supplies a cool broad metallic response
with a grazing Fresnel edge and a small diffuse contribution
for worn alloy. This is an original stylized LDR approximation,
not a measured conductor spectrum, reflected-environment
cubemap, HDR tone mapper or physically complete renderer.

The shader branches only on High ForgedSteel pixels. Legacy
Steel, skin, woven cloth, tanned leather, fur, environment
materials, medium/low tiers and SDL retain the previous light
path. The specialized environment shader contains no new alloy
function; the actor and unified variants share the same
implementation. There are no new textures, samplers, buffers,
geometry, vertex attributes, draw calls or shadow casters.
The new branch is enabled in High by default. Select
`--microfacet-metal` explicitly, or
`--legacy-metal-light` for the original.

The actual GPU A/B diagnostic compares two metal tints at
three normal incidences, sampling the same material map and
geometry with the previous and new shader. The six High forged
test cases changed 31,104 central pixels above three channel
levels; 27 lower-detail/unrelated-material controls had zero
unexpected differences above one channel level. No fully
white-clipped central pixels; 18,432 incidence-sensitive pixels
change. Specialized/unified common lighting comparison is
exact across 5,308,416 channels. The ordinary High frame
changes 727 pixels above five channels (mean .02244/255).
A temporary actual close-player camera QA changes 12,356
pixels above five (mean .34978/255); the breastplate and
shoulders display a tighter coherent directional highlight,
the blade reflects cool blue and warm bronze fittings retain
their hue instead of all metal reading as white diffuse
surfaces. The character and scene remain stylized original
development art, not a completed AAA renderer or licensed
reproduction.

The actual High new-light capture matches across GLES3 and
forced GLES2
(`543858ce13fd7b4083912a8eda868039938c7f90cbd164c3d618034ab3c4ec79`).
The explicit legacy-light capture matches preceding main
(`b4ccfe1200bb70132599bbf3defcd1ada5d6b3c5ba31b8f0a5f827dcf9f7da9d`).
An actual orbit frame changes 1,500 pixels above five channel
levels, mean .03642/255. The 85→70 touch and SDL touch are
unchanged. The isolated close-camera captures use the same
world and actor pipeline, not an illustration or shipped
camera change.

The actual unified-material shader fallback gives the same
High screenshot as the split shaders, and the final strict
binary's default and explicit legacy-light smokes match their
respective benchmark-option captures byte-for-byte. The
native entry point, actual GLES3/GLES2/unified/SDL interaction
checks, eight JavaScript regression tests and isolated legacy
smoke pass.

Mesa/llvmpipe offscreen High at 960×600, 60 warm-up / 240 measured
frames uncapped/no VSync, original/microfacet/microfacet/original:

| Metal light | Loop mean (ms) | GPU query mean (ms) |
|---|---:|---:|
| Original 1 | 325.239 | 311.759 |
| Microfacet 1 | 297.002 | 283.104 |
| Microfacet 2 | 305.926 | 292.155 |
| Original 2 | 287.029 | 272.327 |

All four runs yielded 239 GPU query samples, identical route endpoint
x=2.318, z=2.613, yaw=1.467, defeated=1, submitted-count digest
13906998343046022048 and 240 static shadow copies with no static
rebakes/full rasterizations. The mean measured loop and GPU time
differences are about -1.5% and -1.5%, within the variable software
host's results, not a speedup or physical-device FPS claim. Enable the
bounded High branch because it retains existing geometry and resources,
improves the visible authored alloy response and has no consistent
measured frame regression.

### High crafted alloy: mip-filtered directional micro-normal grain

The High forged-alloy reflection path can now use a bounded stochastic
micro-normal approximation, reusing two channels of the same directional
grain lookup already used for surface color and roughness. The measured
normalized red/alpha tile means (.7912/.7003) center the perturbation
as the mip chain converges. No new texture, sample, geometry, vertex
attribute, draw, shadow pass or extension is needed. This is not a
reconstruction of a physical height field: it approximates the fine
directional light variation of worked metal. Vertical/circumferential
axes are perpendicular to the geometric normal and rotate with actor
yaw; they smoothly lose amplitude at the poles rather than introducing
a tangent discontinuity. A 7–16 m distance fade limits distant detail.
The geometric normal remains the shadow receiver; redistribution of
direct light is restricted by the original geometric sun gate. Environment
shaders exclude the new branch. Medium/Low, ordinary Steel, skin, leather,
cloth and fur are unchanged. `--legacy-forge-detail` retains the preceding
High forged lighting exactly; `--legacy-metal-light` still disables both
High alloy modifications.

The actual GLSL A/B compares two crafted metal tints at three nonpolar
incidences. 12,332 central pixels differ by more than three channel levels;
30 controls (lower tiers, unrelated surfaces, both polar normals and fully
faded depth) have zero unexpected differences above one level. No fully
white-clipped central pixels; incidence-sensitive count 17,192. The
existing microfacet test still passes with 31,104 affected pixels and
27 controls. Split/unified specialization compares exactly across
5,308,416 channels. GLES3, forced GLES2 and unified actual High screenshots
share SHA-256
`1b1b2b3fbfa496ea8ee9313ef91586ff41c553bd16b690dda568f57823339733`.
Explicit legacy-detail reproduces the prior main capture
`543858ce13fd7b4083912a8eda868039938c7f90cbd164c3d618034ab3c4ec79`;
legacy-metal-light still reproduces its older capture
`b4ccfe1200bb70132599bbf3defcd1ada5d6b3c5ba31b8f0a5f827dcf9f7da9d`.
The straight/orbit images change respectively 30/96 pixels above five
channel levels (mean .001720/.003850 of 255). A temporary close-player
camera using the actual world/actor pipeline changes 2,099 pixels above
five levels (mean .050944 of 255). The breastplate, arm and skirt plates
now show fine directional glints and brushed grain rather than broad
smooth patches, while warm fittings remain distinct. This is still
stylized original development art, not AAA-equivalent fidelity.
The camera edit was QA-only and is not shipped.
Strict C++17 native build, UBSan material/periodicity test, eight isolated
JavaScript regression tests, isolated legacy smoke, actual GPU
GLES3/GLES2/unified/straight/orbit/85→70 touch, and SDL software touch
pass. All playable bounds, input, and simulation remain unchanged.

Mesa/llvmpipe offscreen High, 960×600, 30 warm-up / 120 measured frames,
uncapped/no VSync, legacy/detail/detail/legacy:

| Alloy micro-normal | Loop mean (ms) | GPU query mean (ms) |
|---|---:|---:|
| Legacy 1 | 309.078 | 298.033 |
| Detail 1 | 286.208 | 274.855 |
| Detail 2 | 305.365 | 290.696 |
| Legacy 2 | 290.021 | 277.388 |

All four runs have 119 GPU samples, the same submission digest
17361882572901724176 and route end x=0.000, z=4.300, yaw=.733, defeated=1.
The means differ by approximately -1.3% loop/-1.7% GPU, within the
software host's variability, not a proven speedup. Keep the new branch
enabled on High by default because its visible near-player quality
improves without new resources or a consistent measured regression.
The 85→70 touch and software touch captures are byte-identical to the
preceding main. These are not physical device measurements.

### High original player: swept short-hair sculpt

The original player head now has a subtly asymmetrical, softer hairline
and rounder raised swept locks. The existing 24 circumferential sectors
and five bands (150 local vertices, 216 faces) are retained exactly. The
new sculpt uses the existing triangulated scalp projection, a smoothly
tapered swept ripple and localized pigment variation, with the eyebrows
left clear. The offset hair surface, rather than the underlying skin,
supplies area-weighted normals. Duplicated seam normals are merged and
the collapsed crown shares one normal and color. Both shapes are cached
as local CPU sculpts; there is no added per-frame tessellation, material,
texture, draw, triangle, vertex, or caster count. No source likeness or
art assets are reproduced. `--legacy-hair-shape` selects the preceding
sculpt; `--legacy-head` still selects the older simplified head. Lower
presets and all other actor geometry are unchanged.

The actual sculpt test confirms 141 local hair vertices shift by over
one millimeter, all 150 change position/normal/pigment across each of
eight high-detail yaw/step/attack poses (1,200 total). Topology, UVs,
face and facial features, unrelated player vertices, both seam geometry
and normals/colors, finite unit normals and lower-detail geometry are
exact. Both hair choices meet the same head envelope and winding tests.
The 96-pose actual High/Low CPU/indexed/cache parity and 384 mixed-LOD
fixed-caster parity tests pass; total full/compact actors remain
8,483/6,056 triangles. Actual adaptive-actor smoke also passes.

GLES3, forced GLES2 and unified High images match SHA-256
`3f0c0267cb2190363939fd0d378a0ffdc767a4e3e221d66e99a559d6e2febd1b`;
the explicit legacy-shape High image reproduces preceding main
`1b1b2b3fbfa496ea8ee9313ef91586ff41c553bd16b690dda568f57823339733`.
Straight/orbit images change 79/53 pixels by more than five channel
levels (mean .004546/.003628 of 255). In an actual temporary 1.10 m
close-player camera comparison, 4,158 pixels differ by more than five
levels (mean .265144 of 255); the fuller hairline, directional waves
and actual surface normals improve the head silhouette, though the
development art remains stylized and lacks individual hair strands.
The close camera is QA-only, not shipped. The 85→70 touch and SDL
software touch captures match previous main byte-for-byte. Strict C++17,
UBSan mesh/profile and pose tests, eight JavaScript tests, isolated
legacy smoke, actual GPU GLES3/GLES2/unified/orbit/touch/actor-LOD
and software touch all pass.

Mesa/llvmpipe offscreen High 960×600, 30 warm-up / 120 measured frames,
uncapped/no VSync, legacy/swept/swept/legacy:

| Hair shape | Loop mean (ms) | GPU query mean (ms) |
|---|---:|---:|
| Legacy 1 | 295.683 | 285.235 |
| Swept 1 | 321.845 | 309.797 |
| Swept 2 | 311.425 | 299.999 |
| Legacy 2 | 318.757 | 303.770 |

All four have 119 GPU samples, identical submission digest
17361882572901724176, 120 static shadow copies/no rebakes, and route end
x=0.000, z=4.300, yaw=.733, defeated=1. The averaged sweep is about
3.1% slower in loop cadence and 3.5% slower in GPU queries, but the
paired results change sign, within the variable software host range.
There is no measured physical-device performance claim. Keep the
swept shape as the High default given unchanged geometry/dispatch
budget and the fuller original silhouette; preserve the legacy
diagnostic for future physical-device A/B.

### High original human skin: bounded soft-light approximation

The sculpted original player's face, neck and ears use a distinct
`HumanSkin` surface tag on High. The old `Skin` material is retained
for boar ivory, the simplified legacy head and deliberately pigmented
facial-feature patches. The new material has the exact original UV
frequency and roughness. In the actor/unified shader it first maps to
the previous Skin color path; only High tagged human skin receives the
extra light response. A restrained warmer bounced component and
geometrically gated diffuse wrap soften the lit/shaded transition;
the direct wrap contribution is multiplied by the existing geometric
sun gate and shadow lookup so it cannot light an unlit backface or
bypass an occluder. A restrained dielectric grazing term softens the
older white highlight. This is a bounded single-layer approximation,
not true subsurface scattering, scene HDR or a measured skin BRDF.
The environment shader excludes the new branch; no additional
texture, samples, geometry, attributes, draw or caster count are needed.
`--legacy-skin-light` retains the old material assignment and lighting;
`--human-skin-light` is High default.

An actual mesh A/B normalizes only the new surface tag and compares
every indexed attribute, topology, bounds and range across eight poses,
lower/high and legacy/sculpted head choices. 3,760 new tags on the High
face/ears/neck (470 per pose); ivory, other surfaces and lower tiers
are exact. The 96-pose CPU/indexed/profile-cache and 384 mixed-LOD
fixed-caster parity checks remain intact.

An actual GLSL same-shader A/B uses three skin tints at three normal
incidences. 20,535 High central pixels change by more than two channel
levels, all 18 lower controls match exactly; no white-clipped central
pixels. An actual raised occluder substantially shadows 169 pixels
while the added warm bounce stays bounded. Split/unified material
comparison is exact on 5,603,328 channels, including the new material
with shadows on/off and all haze tiers. The prior forged-metal and
micro-normal isolation tests pass unchanged.

GLES3, forced GLES2 and unified High screenshots all match SHA-256
`96a4b8217d0a35f521a3c0334eb15dde1355e0cbd9657d6219db38ceeed39557`.
Explicit legacy-skin-light reproduces preceding main
`3f0c0267cb2190363939fd0d378a0ffdc767a4e3e221d66e99a559d6e2febd1b`
and the preceding orbit and close-QA captures match exactly. The
straight/orbit images change 107/146 pixels by more than five channel
levels (mean .001929/.002567 of 255). Actual temporary 1.10 m close
player QA changes 11,148 pixels above five levels (mean .205240 of
255): warmer, softer complexion and more coherent transition around
the cheek and neck, while eyes, brows, lips, hair, armor and ivory
remain authored separately. Art remains stylized original development
content and the close camera is QA-only. The 85→70 touch and SDL
software touch remain byte-identical to the preceding main. Strict
C++17, UBSan material test, eight JavaScript regressions, isolated
legacy smoke, actual GLES3/GLES2/unified/orbit/touch and software
touch pass.

Mesa/llvmpipe offscreen High 960×600, 30 warm-up / 120 measured frames,
uncapped/no VSync; compare the previous main binary against the new
default, ABBA followed by BAAB to account for host variation:

| Binary | Loop mean (ms) | GPU query mean (ms) |
|---|---:|---:|
| Previous 1 | 261.678 | 246.681 |
| New 1 | 254.720 | 242.496 |
| New 2 | 285.757 | 271.417 |
| Previous 2 | 247.280 | 234.843 |
| New 3 | 255.883 | 244.418 |
| Previous 3 | 238.225 | 227.007 |
| Previous 4 | 269.059 | 255.174 |
| New 4 | 265.255 | 250.989 |

All eight runs have 119 GPU samples, identical digest
17361882572901724176, 120 static shadow copies/no rebakes, and route
end x=0.000, z=4.300, yaw=.733, defeated=1. Across both groups the new
mean is about 4.5% higher for loop cadence and 4.7% higher for GPU
queries, with the adjacent pairs changing sign. This modest possible
regression/noisy software result warrants continued performance
measurement rather than claiming a speedup. Enable on High for the
visible near-face improvement and unchanged resource/geometry budget;
preserve the legacy color path for diagnosis. No actual hardware
120 FPS or AAA fidelity claim.

### Opt-in bounded GPU pass timing

The normal benchmark retains its one nonblocking elapsed query per
measured frame. Use `--benchmark-gpu-passes` with a benchmark to
replace that query with twelve labelled, nonoverlapping intervals:
frame setup, actor upload, shadow, scene setup, sky, static opaque +
rocks, opaque vegetation + woodland, actors, dense grass, leaves +
ferns, resolve, and overlay. Empty/disabled stages still have a slot,
and sky can be submitted first or last. Stage boundaries include the
actual associated setup and draw commands, not just shader execution.
Ordinary gameplay/warmup and the default full-frame timer never issue
per-pass query calls.

For less intrusive diagnosis, `--benchmark-gpu-pass <key>` uses only
one selected elapsed query in each measured frame, instead of a full
frame or twelve stage queries. Accepted keys:
`frame-setup actor-upload shadow scene-setup sky static vegetation actors
dense-grass leaves-ferns resolve overlay`. The two pass modes cannot be
combined with each other or the disabled-timer option.

The frame-oriented ring has 16 frame slots: 16 query IDs for normal
or selected-pass mode, 192 for the all-pass diagnostic. A slot uses one
ID per label in all-pass mode. Never nest `GL_TIME_ELAPSED_EXT`
queries; end each before beginning the next. A saturated ring drops
an entire frame, and no pass result is consumed until every query for
that frame is AVAILABLE. All twelve series share the same complete
frame set and skip/pending accounting. Disjoint clock state, invalid
or incomplete stage sequence invalidates and clears the entire series.
No glFinish, spin, blocking result waits, extra draw or readback are
introduced. SDL and unsupported GLES drivers retain clean fallback.
The labelled sums are diagnostic: queries may perturb scheduling or
include idle/driver time; especially on software drivers their elapsed
intervals may not be additive. If the sum significantly exceeds loop
cadence with high coverage, the program explicitly warns against
calculating percentages; use targeted single-query runs and controlled
workload/quality A/B instead. Never infer physical display FPS from this.

Example:

```sh
SDL_VIDEODRIVER=offscreen ./project-aincrad --gpu --benchmark 120 \
  --benchmark-warmup 30 --benchmark-size 960x600 --scale 100 \
  --benchmark-cap 0 --benchmark-no-vsync --benchmark-gpu-pass static
```

Strict C++17/UBSan timer tests verify default query capacity, nonblocking
availability, frame-level saturation/wrap, label identity independent
of order, whole-frame alignment, one query per selected stage, interval
closure, disjoint invalidation and unsupported/malformed sequence
handling. The actual offscreen integration covers no-timer/software
fallback, all/selected pass timing, sky-first, scaled and direct render
targets, controlled high detail at 70/85%, fixed and adaptive LOD,
identical route/digest where applicable, and argument rejection. The
integration's stale fixed-LOD text assertion is updated to handle the
already existing actor-LOD field without weakening the expected tier,
height or fixed-LOD value. UBSan benchmark route tests, eight isolated
JavaScript tests and legacy smoke pass. Real GLES3/GLES2 default High
captures remain byte-identical to preceding main
`96a4b8217d0a35f521a3c0334eb15dde1355e0cbd9657d6219db38ceeed39557`;
orbit, GPU touch 85→70 and SDL software touch are also byte-identical.

Initial Mesa/llvmpipe 960×600 High diagnostic, uncapped/no VSync,
30 warm-up / 60 measured frames:

| Mode/stage | Loop mean (ms) | Query mean (ms) | Query frames |
|---|---:|---:|---:|
| All-pass sum | 270.957 | 544.286 | 59 |
| Static opaque + rocks (selected) | 237.302 | 181.711 | 59 |
| Shadow (selected) | 287.195 | 69.355 | 60 |
| Opaque vegetation + woodland (selected) | 280.119 | 55.089 | 59 |
| Dense grass (selected) | 287.272 | 42.933 | 59 |
| Sky (selected) | 253.357 | 41.674 | 59 |
| Static with relief disabled (selected) | 287.816 | 225.509 | 59 |
| Ordinary full-frame query | 294.539 | 279.490 | 59 |

All eight runs complete the same route (x=0, z=4.300, yaw=0,
defeated=0), submission digest 14432407398819864740 and zero skipped
ring frames. All-pass static interval is the largest (212.344 ms),
but its sum is twice the actual loop, and even the unscaled resolve
stage reports 36.867 ms despite having no blit. This is direct
evidence of nonadditive software-driver intervals, not a valid
breakdown of GPU percentages. The warning is emitted. The selected
static interval is also the largest of the tested individual stages;
investigate static ground/terrain/rock shading and overdraw first
with repeated controlled A/B. This single no-relief run was slower,
not evidence that disabling relief improves speed. No actual
hardware measurements, no performance gain claim for instrumentation.

### Optional terrain-only static opaque specialization

The pass diagnostic identifies the static opaque interval as the
largest measured candidate. The broad opaque world shader supports
many materials which never occur on most of the ground: stone, bark,
canopy, rock and character surfaces. The new optional
`--terrain-shader` specializes the shared world fragment source for
whole immutable Grass/Earth triangles. It retains the exact gravel,
meadow, verge, photo/normal/ARM, fallback, shadow and aerial equations,
while compiling out nonterrain paths. The packed relief lookup uses
only the ground sampler and chooses the existing RG/BA channel for
Grass/Earth; the generic color fallback retains the same two channel
and strength values. No new texture, vertex buffer, geometry, lighting
model or shader extension is introduced.

CPU initialization scans each existing static vertex buffer (original
High, rock-filtered, fern-filtered) in triangle-aligned groups.
A triangle is eligible only if all three material tags match the
exact Grass or Earth enum. Mixed/other tags retain the general program.
The immutable marks intersect only visible static spans, including
the existing stone-facing split. Ground vertices keep original relative
order and use the same VBO and texture units; remaining opaque
spans retain their original program. This may add a program switch and
multi-draw submission; compare actual performance rather than promise
a gain. Low/Medium, the unified material reference/fallback, shadow
casters and all actors/vegetation remain unchanged. Optional compilation
or asset/path failure keeps the original shader; the explicit
`--legacy-terrain-shader` selects that path.

The actual GLSL A/B compares the terrain-specific program against the
ordinary environment shader for Grass and Earth across 40 cases:
procedural/photo modes, Low/Medium/High, near/fade/far and verge
samples, sloped normals, and shadows enabled/disabled. All 655,360
readback channels are exact. The UBSan span/stone-facing test validates
whole-triangle tags, mixed-material exclusion, incomplete geometry
fallback, and exact visibility partition. Strict native and eight
isolated JavaScript tests plus legacy smoke pass.

Before implementing this, an exploratory previous-main 60-frame
static interval ablation with the same submission digest
14432407398819864740 gave the following pairs. Some later measurements
overlapped compilation and host load fluctuated, so these are
directional observations, not a controlled speed claim:

| Previous main option | Loop means (ms) | Selected static means (ms) |
|---|---:|---:|
| Baseline | 317.226 / 357.332 | 250.679 / 294.660 |
| No photo meadow | 319.411 / 332.302 | 249.684 / 264.183 |
| No photo ground | 279.462 / 323.306 | 222.260 / 267.010 |
| No shadows | 198.390 / 188.210 | 74.363 / 73.625 |

All maintain the same count digest and route. Shadow-disabled runs
harvested 56/60 frames, others 59/60. The substantially smaller
shadow-disabled loop suggests the shadow render/sampling path also
deserves a controlled optimization pass; disabling shadows is a
visual loss, not an acceptable default optimization. Selected
static queries can include driver scheduling/backlog, so do not
interpret these as exclusive shader times.

Controlled High Mesa/llvmpipe 960×600, 30 warm-up / 120 measured
frames, uncapped/no VSync, one selected-static-stage query per frame,
legacy/narrow/narrow/legacy (no concurrent compile or smoke):

| Terrain shader | Loop mean (ms) | Selected static mean (ms) |
|---|---:|---:|
| Legacy 1 | 297.538 | 232.259 |
| Narrow 1 | 261.546 | 208.308 |
| Narrow 2 | 288.314 | 227.863 |
| Legacy 2 | 290.593 | 229.751 |

All four runs have 119/120 complete GPU query samples, zero skipped,
the same submission digest 17361882572901724176 and route. The
specialized shader covers a peak 2,952 visible submitted vertices in
one multi-draw API call, without changing the total workload. In these
two pairs the average loop and selected-static means decrease by
about 6.5% and 5.6%, although the second pair is nearly tied and
software timing is variable. This supports enabling the optional
resource on High by default provided actual readbacks stay exact.
No physical-device speedup claim.

Final High default, forced GLES2, no-cull, explicit legacy and
unified-material reference captures are all byte-identical to prior
main `96a4b8217d0a35f521a3c0334eb15dde1355e0cbd9657d6219db38ceeed39557`.
The orbit capture matches prior main
`9c738f99b9e3b9f0892455c9f51372600c93f5576691c91f9079e36b5a605aff`;
GPU touch 85→70 and SDL touch also match exactly. A combined original
static/ground fallback (no photo ground, photo meadow, scanned rock
or photo fern) matches with narrow shader enabled/disabled
`11708dde3b520c5c3d0229ebfaa5f1af5a90d39b4df6895fbf3b11abdb97edca`.
All actual entry-point and isolation checks pass. Enable narrow
terrain by default on High only; general path remains available.

### Conservative partial restore of retained static shadow maps

The existing GLES3 static-shadow cache retains both the packed RGBA
shadow color and D16 depth attachments. Instead of restoring all
1024×1024 texels on each dynamic-caster refresh, the optional
`--partial-static-shadow` restores just the prior rendered dynamic
caster's conservative orthographic light-space rectangle, then
rasterizes the entire current caster geometry as before. The static
layer, shadow resolution, filtering, bias, sampling, and original
sub-texel caster-reuse rules are unchanged. Source and destination
blits use identical integer coordinates, NEAREST and both color and
depth, never color-only. This introduces no texture, draw mesh, shader
lookup or changed shadow quality.

All last-rendered caster positions are already retained for the reuse
key. Their projected XY extrema bound every triangle, including
unused indexed vertices conservatively. Projection mirrors
`lightCoordinates` (fixed 68 m light footprint), with double arithmetic,
a four-texel guard, half-open integer bounds and clipping to the live
target. Unknown/nonfinite, very large future coordinates or unsupported
target dimensions force complete restore. Empty/offscreen previous
caster rect is a valid no-copy case. The first render, static key/size
change, cache toggle, unsupported/blit failure or any direct target
mutation invalidates the retained live-region state. A new rect is
recorded only after a successful static seed followed by an actual
dynamic draw; reused maps retain the *last rendered* bound, not a
new unrendered pose. GLES2 and unavailable static cache retain the
original full static-caster raster fallback. `--full-static-shadow-copy`
selects the prior retained-cache copy behavior. Counters report full
plus partial copy calls, partial/empty restores, and restored texels
(color+depth pixels, not measured physical transfer bytes).

Strict C++17 and UBSan mesh tests exercise projection, conservative
clipping, empty and nonfinite/unknown fallback, key/size/toggle and
state invalidation. Actual GLES cached color/depth tests compare
nine full shadow map readbacks in sequence after moving/removing
casters, a farther caster reoccupying the former near caster region
(which would fail with color-only restoration), out-of-map geometry,
static key change and shadow target resize. All maps are exact,
612 observed changed texels are inside projected dirty rectangles,
four partial plus two empty restorations reduce copied texels from
122,880 to 38,512 in this synthetic sequence (68.7%). Existing
independent/shared packed caster stream, caster reuse, static
cache, depth/occlusion and mixed actor LOD regressions still pass.
Eight JavaScript regression tests and isolated legacy smoke pass.
The actual initial High scene with partial restore matches preceding
main byte-for-byte
`96a4b8217d0a35f521a3c0334eb15dde1355e0cbd9657d6219db38ceeed39557`.

Controlled Mesa/llvmpipe High 960×600, 30 warm-up / 120 measured
frames, uncapped/no VSync, one selected-shadow query per frame,
full/partial/partial/full:

| Static-cache restore | Loop mean (ms) | Selected shadow mean (ms) | Restored texels |
|---|---:|---:|---:|
| Full 1 | 294.445 | 77.091 | 125,829,120 |
| Partial 1 | 289.521 | 72.805 | 4,226,082 |
| Partial 2 | 281.467 | 76.109 | 4,226,082 |
| Full 2 | 304.512 | 83.241 | 125,829,120 |

All runs have 120/120 query samples, no skipped frames, 120 shadow
updates and retained color+depth copies, zero static rebakes/full
rasterizations during the measured segment, identical digest
17361882572901724176 and route endpoint. The warmed partial path
restores 96.64% fewer texels (exact logical pixel counts, not actual
measured bus traffic). Mean loop/selected-shadow intervals decrease
roughly 4.7%/7.1% in this software run, both adjacent pairs favorable
but host timing remains variable and selected intervals can include
driver scheduling. This supports enabling the feature by default
while retaining the full-copy diagnostic; no physical device speedup
or 120 FPS claim.

Final default High, explicit full-copy, forced GLES2 (full raster
fallback), and no-cache actual screenshots match preceding main
`96a4b8217d0a35f521a3c0334eb15dde1355e0cbd9657d6219db38ceeed39557`.
Orbit matches the previous
`9c738f99b9e3b9f0892455c9f51372600c93f5576691c91f9079e36b5a605aff`,
and GPU touch 85→70/SDL touch are byte-identical. Independent
actor-LOD geometry/packed-caster partial and full restore captures
match each other
`3242c9078f166428f578e9c8e307d869a9c29c781c44f89e36faa433e86a0a68`.
Actual benchmark integration verifies warmed full/partial copy counts
and lower texel counts with identical route/submission digest, in
addition to CLI, fallback, pass timing, scaling and LOD tests. Default
partial restoration is enabled for the retained static shadow cache
on compatible GLES3 devices; original full-copy switch remains.

### Local validated CC0 human-head asset pipeline

The stylized procedural head remains a reliable fallback, but is not
a realistic face mesh. The native client now has an optional
`--imported-head` path for the original armor-clad player on High.
It uses a locally decoded compact indexed head asset derived from the
verified CC0 MakeHuman hm08 base mesh at immutable revision
`a8bc2d54ff0ac92e78ff71431b1023eda42bf482`; source hashes and
the source's explicit bundled-asset license are in
`engine/assets/README.md`. No upstream program logic, full-body
mesh, helper assets, SAO likeness or other expressive asset is
included. Blender is used for offline mesh simplification only;
the runtime remains independent native C++/SDL/GLES.

The original converter crops the source head/neck, gently opens
the neutral eyelids around the verified eye helper centers, tapers
the neck rim below the armor collar, fits the original cropped
scalp shell, and generates original colored eye geometry and
skin/hair pigment. Offline decimation gives 1,507 vertices and
2,734 triangles across three parts (skin 913/1,799, scalp 224/359,
eyes 370/576). The single 70,704-byte local asset has a checksum,
hard size/part/index budgets and validated finite bounded coordinates,
unit normals, UVs, opaque colors, triangle area/winding and exact
file length. No runtime OBJ parser, external download, engine or
extra texture sampling is needed. The reader and CMake local-asset
copy have corruption/path tests; missing/invalid asset or
`--procedural-head` uses the preceding original head. Lower presets,
legacy simplified player/head and existing body/armor remain
unchanged.

The current native pose model reuses the imported head/ear/neck
geometry and existing head bob/yaw; this asset has no facial animation
or independent skeletal skinning yet. CPU and indexed render paths
use the same compact decoded data, and the alternate fixed caster
stream shares the imported player geometry. The actual eight
High/Low pose grid checks unchanged unrelated actors and lower
geometry, stable indexed topology, CPU/indexed triangle parity,
and fixed-caster path. The imported High full actor scene is 10,221
triangles (legacy 8,483, +1,738), within an explicit bounded 11,650
triangle test limit only when the imported asset is active; the
legacy 8,500 bound remains unchanged. The asset loader checks malformed
magic, checksum, length, count/tag, float bounds, NaN normal, alpha,
index and degenerate triangle. Strict native/UBSan loader tests and
eight JavaScript/isolated legacy smoke pass.

Actual temporary 1.10 m camera QA shows a substantially more
anatomically shaped nose, lips, eyelids, jaw, ears and neck than
the preceding stylized ring/painted-feature mesh. The taper places
the neck cut inside the existing collar. Eye/hair detail, skin
texture, expression, clothing, anatomy and animation still need
substantial work; this is a CC0-derived original character pipeline
test, not AAA-quality art. The QA camera is not committed.

Controlled High Mesa/llvmpipe 960×600, 30 warm-up / 120 measured
frames, uncapped/no VSync, standard full-frame elapsed query,
procedural/imported/imported/procedural:

| Head path | Loop mean (ms) | GPU query mean (ms) |
|---|---:|---:|
| Procedural 1 | 277.492 | 267.234 |
| Imported 1 | 301.945 | 291.128 |
| Imported 2 | 298.163 | 287.402 |
| Procedural 2 | 314.801 | 300.948 |

All four runs yield 119 GPU samples, same route endpoint x=0,
z=4.300, yaw=.733, defeated=1. Submitted count digest intentionally
changes from 17361882572901724176 to 5192095771925946968; camera/light
actor index sum from 2,881,560 to 3,507,240 (same path and simulation
but more head geometry). Average loop/GPU query time increases
roughly 1.3%/1.8%, adjacent pairs reverse sign on the variable
software host. The actual close comparison with preceding main
changes 12,432 pixels above five channel levels (mean .653188 of
255). Given the substantial anatomy improvement, bounded asset and
no consistent observed regression, enable the imported head by
default on High when the validated asset is present, preserve the
procedural reference and lower tiers. No physical FPS claim.

The offline converter was rerun from the pinned source in the same
Blender version and produced byte-identical output (70,704 bytes).
For eventual Apple bundle packaging, verify **all then-required art
payloads** in the actual installed bundle at the loader-relative
`SDL_GetBasePath()/assets/` path, with matching hashes and decoded
active High renderer/asset status, before timing physical devices.
A missing-art negative control must demonstrate the fallback can
boot but fails visual-integrity acceptance. SDL base path may be the
resource directory inside a macOS/iOS bundle, not the executable
directory. Pair that check with drawable size/rotation/resume and
multi-touch verification; no native iOS package or device trace
is claimed here.

Final High default and forced GLES2 actual captures match
`368bae6ae8ee9c3f2cd266d5fafce03dd86c9daa7d08544f350d7b2ec844ffb9`;
orbit capture
`ab383f03df66503ea5f7bc7ed835fe1eeb0b243350721f528b7f5f8c82c9820c`
passes. The explicit procedural flag and an actual copied install with
only the head asset omitted both reproduce the preceding main
`96a4b8217d0a35f521a3c0334eb15dde1355e0cbd9657d6219db38ceeed39557`.
GPU touch 85→70 and SDL software touch match preceding main exactly.
The asset loaded/fallback markers, actual imported pose grid and
input/scene/shadow tests pass. CMake stages the new file beside the
other assets; CMake itself was unavailable in this build environment,
so the strict direct native build and local asset staging were tested.

### Imported head depth-independent LOD

The same verified CC0-derived head now has a byte-reproducible compact
tier: 694 vertices/1,200 triangles instead of 1,507/2,734 (56.1% fewer
head triangles, 53.9% fewer local vertices). It keeps the original skin
silhouette, tapered collar, sculpted eyes and hair shell. The native
selector projects a conservative heading-independent bounding box
including locomotion bob into actual drawable pixels. It uses 44 pixels
to leave full and 54 to re-enter it; nonfinite/near-plane-crossing input
selects full. At the normal 600-pixel-height field camera every orbit
angle uses compact; 1080-pixel-height uses full. Close views retain full
detail. Medium/Low retain their established procedural geometry.
The fixed light mesh uses compact independently of camera size or orbit
(and preserves the existing boar shadow policy). Where camera and light
agree the existing shared geometry path is used; in differing tiers
the light player is regenerated. This means a close or high-resolution
camera can incur extra CPU mesh work; profiling on physical hardware is
still required. `--full-head` restores the prior full imported head
for both passes; `--adaptive-head` selects the adaptive path;
`--procedural-head` restores the previous procedural head.
The bounded loader, independent fallback, exact asset generation and
eight-pose CPU/indexed geometry checks apply to both tiers. Fixed
light geometry and bounds are byte-exact across camera tiers for normal,
adaptive and legacy boars. Projection tests cover boundary hysteresis,
actual 16-angle field camera selections, invalid/near-plane inputs and
preset resets. No additional runtime library or network is required.

Actual GLES3 and forced GLES2 field smoke captures match
`008dc80a0964e55ff5833ea5e1b8a129d909d1442ffc1649ffb13c66ccc8b1d6`.
The normal camera differs from the previous full-head capture at just 42
pixels by more than three RGB levels (mean absolute channel difference
0.00110 on the 0–255 scale), and the orbit at 56 such pixels (mean
0.00103); all confined to the head/neck screen region. Enlarged
side-by-side crops show the retained silhouette and hair/neck shape.
The High peak actor mesh falls from 10,221 to 8,687 triangles.
Explicit full-head and procedural screenshots match previous exact
captures, and scaled GPU touch and SDL touch captures are unchanged.
All eight JS tests and isolated save smoke, strict C++17 native build,
UBSan loader and projection tests, native scripted title/movement/combat,
shadow/geometry readbacks and pose tests pass.

A sequential ABBA comparison (full/compact/compact/full, 960×600 High,
uncapped, VSync off, 30 warm-up and 60 measured frames, Mesa llvmpipe
software) measured complete-loop means 363.634/352.935/348.417/377.120 ms
and render timer means 348.304/336.740/330.078/362.503 ms (59/60 queries
each). Same route endpoint and deterministic submission counts for each
tier. Geometry reduction is deterministic; mean loop/query improvement
of about 5.3%/6.2% in this software experiment is not evidence of
physical-device frame rate. All samples exceed the 8.33 ms budget.

### Original fitted cuirass geometry

High's old chest profile, two separately closed waist rings and four
small sphere fasteners are replaced by one cached original local sculpt:
a curved breast/back shell with a medial keel, scooped arm opening,
pointed overlapping lame hems and independent domed brass-colored
fasteners fitted to actual surface normals. The two normalized
longitudinal derivatives retain the narrow lip's bevel, and longitudinal
UV coordinates use physical row height rather than uniform ring index.
The shell openings overlap the existing tunic and belt. No change to
collision, combat, rig, equipment rules or the original/CC0 head assets.
The 238-vertex/384-triangle replacement saves 137 submitted vertices and
24 triangles versus the preceding pieces, uses the existing forged
material and is cached in local coordinates once. It is shared by the
indexed GPU and SDL mesh paths and by the fixed caster path; no copied
armor or external asset/library is needed. `--legacy-cuirass` restores
the prior chest, rings and spherical fasteners; `--fitted-cuirass` is
default. Medium/Low and legacy-player geometry are unchanged.

Strict native C++17 build and actual local-shape seam/normal/winding,
bounds/index/count and 32 pose/preset combinations pass; across eight
High crafted poses all non-forged-steel triangle streams are byte/field
exact and the player index topology is stable. Existing 96-pose,
384-combination actor/caster and imported head-tier tests pass; peak
compact/full imported actor counts are 8,663/10,197. Eight JS and
isolated save tests pass. At ordinary 960×600 High, the capture changes
339 pixels by more than three RGB levels relative to preceding main
(mean channel difference 0.01405 on 0–255 scale). An actual QA-only
1.40 m three-quarter camera view changes 23,893 pixels by more than
five levels (mean 1.28263), showing the new continuous panel, pointed
lames, visible rivets, and shaped collar without the previous bright
stacked rings. Still stylized; limb geometry, rig, and material pattern
repetition need further improvement. The QA camera is not shipped.

Actual GLES3 and forced GLES2 field captures match
`0a8d835cd134aca4f9f793fdaeae21d2e5126fab6faf5671d364b12bc16b01e1`;
orbit `0e7a63aa68103fc2844278a1babb97e709a6caff99f0f5cc4c1c80b6d9ee99b5`.
The explicit legacy flag reproduces preceding main exactly
`008dc80a0964e55ff5833ea5e1b8a129d909d1442ffc1649ffb13c66ccc8b1d6`.
GPU touch 85→70 and SDL touch remain unchanged. Current smoke runs
pass native title/movement/combat and directional/static/partial
shadow-map color and depth readback tests.

Sequential software ABBA (legacy/fitted/fitted/legacy, 960×600 High,
30 warm-up, 60 measured, uncapped/no VSync) means:
loop 309.325/293.459/329.576/347.605 ms, GPU elapsed-query
294.143/281.255/309.071/331.724 ms (59/60 each). Camera and light
index sums 1,563,660 → 1,559,340 each with stable respective
submission digests and identical route endpoint. Both comparisons
favored fitted; the ~5.2% loop/~5.7% timer averages are noisy software
observations, not an established general speedup or physical 120 FPS.
The deterministic geometry reduction and close-view panel quality
justify retaining the new sculpt.

### Distance-phased contact gait and leg IK

The original sinusoidal leg animation stretched the knee/ankle chain
and lifted both boots from a moving root without a contact interval.
The native client now has a shared, renderer-only human gait solver
(`human_gait.hpp`), using the same 1.5 m phase cycle already derived
from actual simulation movement. Each foot spends half a cycle planted:
at full stride during steady straight travel, local backwards motion
cancels the root advance exactly (0.75 m per stance). The swing is
cubic Hermite with matched contact velocities, a squared-sine lift and
bounded pitch (ankle/boot sole clearance). Both legs use an analytic
two-bone knee solution (0.432 m thigh, 0.443 m shin) and shared
reach-limited pelvis, without stretching or moving contact targets.
The upper-body bob is bounded by 0.02 m, and arm counter-swing follows
the leg's fore/aft position. Pitch is zero at contact. No changes to
gameplay movement, input, hit detection, combat, authoritative tick,
collision, terrain or interpolation scheduling. The visual solver
is used in all quality tiers of the crafted player; `--legacy-gait`
restores the prior visual poses, `--contact-gait` is default.
The legacy player and all enemies remain unchanged.

This is procedural flat-ground locomotion, not a skinned production
rig. When turning or entering/leaving motion the smoothed stride and
heading can still cause sliding; fixed world-space foot anchors and
terrain-adaptive foot contact/stride blending are future work.
Arms, shoulder plates, and tassets are still separately articulated;
attack recovery and material/mesh detail remain future work.

The standalone C++17 UBSan gait test samples 8,646 phase/stride
combinations across negative phase, wraps, all contact intervals and
invalid inputs. It checks fixed bone lengths, planted contact,
first-derivative continuity, conservative boot-pitch clearance and
idle safety. Actual player mesh smoke compares 64 pose/preset pairs
against the original gait: same geometry topology/counts, identical
enemy and legacy-player streams, exact CPU/indexed positions and
no player vertex penetration in the tested poses. Existing 96-pose,
384 mixed-actor, cuirass, imported-head, fixed-caster, shadow
readback and simulation/presentation tests pass. Strict native
C++17 and UBSan pose/presentation checks plus 8 JS tests and
isolated save test pass.

Actual native GLES3 and forced GLES2 High captures match
`1c6fd1e0ab8a6a7587e9b2c93ddb281617c4a1d6d44df0a9d17c58ff350a9b4a`;
orbit `e18e9aceecc909166358e3c278ee1a95ebd70bf2f7b174697563217c7c7b67db`.
The legacy gait reproduces preceding main's High capture exactly
`0a8d835cd134aca4f9f793fdaeae21d2e5126fab6faf5671d364b12bc16b01e1`.
GPU touch 85→70 and SDL touch pass, with intended new motion, as does
the actual 120-Hz *synthetic* presentation smoke (108 half-tick
movement samples, 108 orbit samples, 156 simulation ticks).
This is interpolation validation, not a measured 120 FPS on hardware.
Five actual native QA-only side-view samples through one stride,
compared to legacy at identical simulation ticks, show consistent
forward knee bends, alternating foot contact, cleared swing and
counter-swing rather than the former near-straight shuffling poses.
The QA camera is not shipped. Animation still has stylized volumes and
limited torso/arm articulation.

Sequential ABBA (legacy/contact/contact/legacy, llvmpipe 960×600 High,
30 warm-up, 60 measured, uncapped/no VSync) loop means
362.045/401.833/372.898/470.286 ms, GPU timer means
347.859/385.523/355.856/456.468 (59/60 each); mesh CPU medians
0.470/0.428/0.436/0.620 ms. The pairs disagree on full loop and
GPU improvement, and software scheduling variance is large; no speedup
or physical FPS claim. Route and submitted count digest
14737321819837352628 match exactly, camera/light index sums
1,559,340/1,559,340 all four runs. New visual behavior uses identical
geometry counts, not higher tessellation.

### Continuous visual attack response and fixed-length arms

The player now has presentation-only two-bone arm IK
(`human_arms.hpp`), with 0.305 m upper arms, 0.277 m forearms and
reach-clamped wrist targets. The outward/back elbow pole retains a
stable bending plane during walking, preparation, sweep and recovery.
Both arms participate (left counterbalance); the right hand follows a
continuous eased position and blade direction and its grip uses the
sword's own shaft/edge frame. The visible response blends in over
0.055 s, sweeps through 0.24 s and blends out by 0.36 s. At attack age
zero and at completion, all presented mesh vertices are exactly the
matching new walking/idle pose for the same heading, stride and bob.
The existing simulation still registers damage immediately, sets its
existing visual hit age and heading, and enforces the existing
cooldown; the visual response neither predicts nor delays or changes
the hit. The sword geometry and actual combat reach are unchanged.
The visual sweep therefore follows the already-observed hit and is
not a physics-driven damage contact, and the pre-existing heading snap
at a new hit is not changed here.

Same geometry counts and index topology, no new assets, shaders or
external engine. All crafted quality tiers use the solver;
`--legacy-arms` restores the former pose jump and old wrist orientation,
`--articulated-arms` is default, and legacy-player mesh and enemies
remain unchanged. Shoulder plates, elbow/forearm and sword remain
separately constructed volumes, not a fully skinned character rig;
torso twist, hand/finger shape and locomotion-to-combat anticipation
are future work.

Standalone strict C++17 + UBSan tests cover 19,362 samples at 1 ms
attack-age intervals, multiple walking steps, bob and both arms:
fixed bone lengths, normalized direction, conservative tip clearance,
no arm-basis helper switch, smooth start/recovery derivatives, finite
fallback and exact idle endpoints. Actual 144 pose/preset
comparisons preserve index/vertex counts, enemy and uncrafted
streams, exact CPU/indexed positions, ground clearance and exact
reset/recovered player mesh. Existing 64 contact-gait, cuirass,
96-pose and 384 mixed-actor tests, imported head/independent caster,
directional/static/partial shadow readbacks and pose/presentation
UBSan tests pass; eight JS and isolated save tests pass.

Actual GLES3 and forced GLES2 High field captures are identical
`e725fdc10d04e33b706331a8ec137757016f5c4bdcad2154a68e2897d6b2c823`;
orbit `0c765afddc5591d35f99e85adba0f0c5b3ebdd3201037a3980e7766455b4e35f`.
The legacy arms flag reproduces the preceding main default capture
`1c6fd1e0ab8a6a7587e9b2c93ddb281617c4a1d6d44df0a9d17c58ff350a9b4a`
exactly. New GPU touch 85→70 and SDL touch pass; synthetic 120-Hz
presentation smoke validates 108 half-tick movement and 108 orbit
samples over 156 simulation ticks (not physical FPS). Both native
close-view QA variants completed scripted movement/combat. At fixed
script frames 63/64/68/73/78/86 (attack ages 1/0/.066667/.15/.233333/
.366667 s), the old arms jump at the hit while the new arms retain
the corresponding walking pose, then sweep smoothly and return.
The underlying simulation route and health are unaffected. The
ordinary capture differs in 1,355 pixels above three RGB levels from
the old pose (mean absolute channel difference 0.04586), bounded to
the player's on-screen region. Actor peak 8,663 compact-head/10,197
full-head triangles and 6,012 final dynamic vertices are unchanged.
The QA camera and frame capture modifications are not shipped.

Two sequential comparisons (960×600 High, llvmpipe, 30 warm-up,
120 measured frames including attack/one defeat, uncapped/no VSync):
legacy/articulated/articulated/legacy loop means
233.941/278.597/261.208/252.998 ms; GPU query means
220.705/263.697/246.862/239.918 ms. Reverse order
articulated/legacy/legacy/articulated loop means
227.512/227.406/237.622/232.132 ms and GPU query means
216.977/217.607/225.781/218.531 ms. All eight queries cover 119/120
frames and the route endpoint (x=0, z=4.3, yaw=.733, defeated=1),
camera/light sums (2,946,360 each) and submitted-count digest
16176088354149499472 are identical. The first comparison is slower
with articulated arms while the inverse-order repeat is essentially
tied/slightly favorable; mesh CPU medians range 0.322–0.504 ms.
High software scheduling variance prevents a general performance
claim, and none is a physical-display 120 FPS measurement. The
visual improvement, fixed lengths and unchanged tessellation justify
the default, with explicit baseline available for physical testing.

### Coherent upper-body counter-motion

Walk and strike responses now rotate a shared upper-body rig in the
existing actor-root frame. The gait's distance phase counter-rotates
shoulders against the forward foot, with a modest forward lean;
during the already-observed strike response, a smooth weapon-side
load and through-center follow-through uses the same continuous
weight/sweep as arm IK. The tunic, chest and rivets, shoulder armor,
fixed-length arms, grip and weapon share one rigid local basis about
the waist pivot. The lower body, planted-foot solver, tassets, belt
and buckle remain root-aligned. The head counter-rotates about its
attached neck pivot, whose translation follows the upper-body rig,
so gaze stays largely root-directed without separating the collar.
No animation-driven root motion, collision/hit change, gameplay
heading change, input change, new geometry or new dependency.

The local bases and pivot translation are precomposed with the
actor's root transform once per pose, and then reused for positions
and normals. The identity path retains the original arithmetic.
`--legacy-torso` restores the preceding unrotated torso/head and
arms; `--coherent-torso` is the default for the crafted player in
all quality tiers. This is an incremental rigid hierarchy, not
a fully skinned production rig; it still needs original articulated
limb/boot/hand geometry, animation weight blending, deformation
and material quality improvements.

Standalone strict C++17/UBSan torso checks sample 119,860 combinations
of distance phase, stride and strike age, verifying finite angle
bounds, counter-turn, exact inactive endpoints and continuous response.
Existing 19,362 arm and 8,646 gait, pose/presentation UBSan tests and
eight JS/isolated save tests pass. The actual mesh pose grid compares
64 pairs: all triangles preserve individual squared edge lengths,
topology and enemy/legacy streams; 21,370 lower fabric/leather samples
are byte-exact, CPU/indexed positions match, and the player remains
above ground. The existing 144 arm, 64 gait, cuirass, 96-pose and
384-combination actor tests and independent fixed head/boar light
streams pass. Both imported head tiers stay inside the unchanged
conservative LOD envelope through 336 full-body poses each:
506,352 full and 233,184 compact actual head vertices checked,
so normal 600p compact/1080p full selection and fixed shadow tier
remain valid despite the head's motion.

Actual native GLES3 and forced GLES2 High field captures match
`fd4585e7c0374fc9e643283be3f6de8b5df8136fc24133091ae3a69924e8cc0c`;
the legacy torso flag reproduces prior main exactly
`e725fdc10d04e33b706331a8ec137757016f5c4bdcad2154a68e2897d6b2c823`.
The settled orbit capture is unchanged (identity motion):
`0c765afddc5591d35f99e85adba0f0c5b3ebdd3201037a3980e7766455b4e35f`.
GPU touch 85→70 and SDL touch pass with intentional pose changes,
and the actual synthetic 120-Hz presentation smoke passes with
108 half-tick moving samples, 108 orbit samples and 156 ticks.
The latter is interpolation validation, not a physical FPS result.
Native QA-only close-view captures compare identical movement and
strike ticks (30/40 walking, 68/73/78 during the sweep), with
12,492–24,867 changed pixels above five levels per image: the torso
participates in the blade trajectory, the head remains attached
and predominantly forward, and lower stance/belt remain unchanged.
The ordinary High field sample differs at 686 pixels above three
RGB levels (mean absolute channel difference 0.02268), confined to
the actor/shadow region. Geometry peak 8,663 compact-head or 10,197
full-head triangles remains the same; 6,012 final dynamic vertices.
The camera/frame QA modifications are not included.

Sequential ABBA (legacy/coherent/coherent/legacy, llvmpipe
960×600 High, 30 warm-up, 120 measured including combat, uncapped
and VSync off) loop means 373.242/319.800/333.753/339.462 ms;
GPU query means 360.597/306.951/321.779/325.391 ms (119/120
queries each). Mesh CPU medians 0.412/0.430/0.640/0.383 ms.
All runs have the same endpoint (x=0, z=4.3, yaw=.733, defeated=1),
camera/light index sums 2,946,360 each and submission digest
16176088354149499472. Both pairs favor coherent on overall software
timing (~8.3% average loop/query improvement), but the second pair
is near tied and local transform CPU is slightly higher. No general
speedup or physical FPS claim; visual improvement and unchanged
tessellation justify the default.

### Original fitted boots, greaves and knee guards

High's former shin tube, spherical knee pad and elongated ring foot
are replaced by cached local shoe/armor sculpts with a real shaped
heel/ball/toe outline, flat bottom, distinct sole bevel, vamp and
ankle opening. The tapered steel greave is one continuous shell
with leather backing and a keeled front, narrow ankle/flared calf
panel, shaped ends and a small raised shared seam. The knee guard
uses a pointed, bevelled and domed profile aligned to the shin,
rather than an independent sphere. The parts move with actual
shin and boot pitch. Longitudinal scaling fits both the existing
fixed-length gait and optional older gait; normals use inverse
longitudinal scale before the existing root rotation. The prior
unoriented sculpt emission path retains identical arithmetic.

Each local foot has 65 vertices/84 triangles, greave leather
40/48 and steel 20/24, knee guard 17/24. Relative to the old
pieces this is 26 fewer submitted vertices and 24 additional
triangles per full player (the total is bounded by the existing
procedural/High actor limits). No new imported asset or shader.
`--fitted-boots` is the High crafted default; `--legacy-boots`
restores the previous feet/leg pads. Medium/Low and the legacy
player are unchanged, as are collision, combat and locomotion
targets. Pure gait clearance envelope is unchanged.

Actual local-shape face winding, unit normals, index limits,
material seam matching, boot clearance, and 16 High pose/gait
combinations pass; actual CPU/indexed positions are exact,
upper material/geometry streams unchanged, and Medium/Low/
legacy toggles are identical. Existing torso/arm/gait, cuirass,
96-pose, 384 mixed LOD, head bounds and fixed-caster regressions
and 8 JS/isolated save tests pass. The execution environment was freshly
provisioned; SDL 2.32.4 headers pinned to official release commit
2359383fc187386204c3bb22de89655a494cd128, strict native C++17
build and local asset staging, same GLES llvmpipe renderer but
host capacity/timing is not comparable with previous iterations.

Actual GLES3/2 High captures match
`5d10d22910c42e08f0606eda844e06529b4493ca68aaad44a0ae9a7de458d2a2`,
orbit `991ab2bb10336d497fbfae94ff229709311716c79db4ad13b5cce23162f0d97b`,
and legacy boots reproduce preceding main exactly
`fd4585e7c0374fc9e643283be3f6de8b5df8136fc24133091ae3a69924e8cc0c`.
GPU touch 85→70 and SDL touch match preceding images exactly.
The actual native close-view comparison of five matching
walk ticks shows fitted greaves, attached articulated knee
guards, flatter soles and a better boot profile; still stylized,
needs finer seam, straps and leather/metal material work.
The QA camera is not shipped. Actor High peaks become 8,687
compact head / 10,221 full head and final dynamic vertices
5,986; 20,676 final indices.
The ordinary capture differs from old boot pose in 683 pixels
above three RGB levels (mean 0.01692); five native close frames
change 8,471–15,410 pixels each above five levels and retain the
same stance. No increase in simulation or world bounds.

Two sequential comparisons on the newly provisioned Mesa llvmpipe
host (960×600 High, 60 warm-up, 240 measured frames, no VSync/cap):
legacy/fitted/fitted/legacy complete-loop means
34.598/43.439/34.583/35.401 ms, GPU elapsed queries
33.634/42.004/33.431/34.243 ms. In inverse order
fitted/legacy/legacy/fitted loop means 37.729/51.684/43.717/33.939 ms,
GPU means 36.479/49.457/42.554/33.001 ms. All 239/240 query coverage,
same route x=2.318 z=2.613 yaw=1.467 defeated=1, camera/light index
sums 5,418,840→5,436,120 per pass, respective deterministic count
digests 8110307145428445392→13789253218560189584. Mixed first and
favorable second comparison show software load variance; no general
speed or hardware claim, all samples exceed the 8.33 ms target.

### Isotropic hammered alloy finish

High crafted metal no longer relies exclusively on the directional
red/alpha grass/bark channels for close microvariation. Their earlier
anisotropic lookup created strong vertical reflection streaks across
the original armor. The new near-detail branch instead samples the
existing original tile's isotropic green (broad/fine gravel noise)
channel at a local UV and its two one-texel forward differences.
The signed slopes are bounded to ±0.105, producing shallow coherent
micro-relief rather than the previous independent directional noise.
Integer circumferential repeats preserve the authored seam, the
unnormalized tangent axes stay bounded at the poles, and a smooth
polar/distance mix retains the old normal, tint and roughness at
full fade. A mild green-channel patina mix and satin roughness
(.37–.47) support the existing cool steel and warm brass vertex colors.
This is an original procedural height-like field and approximate
micro-normal, not a measured metal scan. It adds three local texture
samples only in the applicable High near-forged branch, but no new
textures, sampler slots, assets, geometry or material IDs. Medium,
Low, disabled relief, legacy metal lighting, far and polar surfaces
retain the prior path exactly. `--hammered-forge` is default;
`--legacy-forge-grain` restores the former streaked finish and
`--legacy-forge-detail` still disables the high normal detail entirely.
The actor and unified shaders share the same code.

The strict C++17 UBSan material test checks actual quantized 256×256
tile forward differences, periodic wrap, signed mean and isotropy:
RMS X/Y .06310/.06241, clipped 10,520/10,160 of 65,536 samples,
both centered within .002; existing material/relief tests pass.
Actual offscreen GLSL comparison against the former forged grain:
23,923 changed close steel/bronze pixels, 30 exact controls (lower
tiers, full-distance fade, vertical normals and other surfaces),
zero unexpected differences or white clipping, and 16,830 incidence
differences. Previous metal and micro-normal tests, actual specialized
vs unified comparison (5,603,328 channels exactly matched), native
pose/geometry/independent-caster/LOD readbacks and eight JS plus
isolated save tests pass.

Actual GLES3/forced GLES2 and unified High captures match
`de8ef311340da51ee05727c9140a33575e6b54f0da3831170527dcd35238a437`;
legacy grain exactly preceding main
`5d10d22910c42e08f0606eda844e06529b4493ca68aaad44a0ae9a7de458d2a2`.
Orbit `60915d26aee1950cc3883587384a6bfeea3b8d6776093a8bae24d0124dca34e8`;
detail-off and detail-off/legacy-grain exact
`86c6d9cccee584788c22ea35cdb38bb667343b1331ce1745862bf238469abed8`;
GPU touch 85→70 and SDL touch remain byte-exact to earlier main.
The normal screenshot changes only 227 pixels above three RGB levels
(mean absolute channel difference .00333); actual QA close-view
1.40m comparison changes 23,930 pixels above five levels (mean
.54025). The breastplate, shoulder and vambrace highlights show a
fine hammered satin finish instead of large streaks, while edges
and rivets retain their mesh-authored shapes. Existing pose and
animation are identical; the temporary close camera is not shipped.

Two sequential ABBA comparisons on the same newly provisioned
software host (960×600 High, 60 warm-up, 240 measured frames,
uncapped and VSync off). Legacy/hammered/hammered/legacy loop
means 48.249/36.899/37.949/33.298 ms; GPU query means
46.719/35.932/36.925/32.215 ms. Reverse order
hammered/legacy/legacy/hammered loop means
36.439/42.650/35.938/34.251 ms; GPU means
35.462/41.441/34.852/33.323 ms. All eight 239/240 query coverage,
camera/light indices 5,436,120 each, digest 13789253218560189584
and final route x=2.318 z=2.613 yaw=1.467 defeated=1 exactly.
First comparison mixed, second favorable, software variance high.
No general performance improvement or physical 120 FPS claim.
All measured frame samples exceed 8.33 ms. Visual quality is
substantially improved in the actual close view without additional
tessellation, texture memory or sampler slots.

### Fitted armored gloves

The original High-detail closed hand now uses a shared low-poly
leather/steel sculpt rather than a uniform oval. Seven perimeter
stations and four rings give an asymmetric thumb swell and squared
knuckle contour. Two rings of dorsal plate faces and the adjoining
leather share positions and normals; the mirrored left-hand shape
corrects winding, and neither shape requires a coincident second
shell, a new texture or a per-frame authoring pass. The right glove
uses the actual sword shaft/edge frame, including the old arm-pose
fallback. It is still a stylized closed glove, not individually
articulated fingers. Both poses keep sword geometry/hit timing
unchanged. High only; `--legacy-gloves` restores the previous
mesh, `--fitted-gloves` is the default. Medium, Low and legacy
player paths stay exact.

Validation: strict C++17 build and five UBSan standalone tests
(arms 19,362 poses; gait 8,646; torso 119,860; actor LOD and
indexed mesh); eight JS regression tests and isolated simulation.
Integrated skinning/mesh smoke compares 16 High walking/strike
pairs across articulated and legacy arms, both local mirrored
shells, eight exact shared seam vertices, bounded positions,
unit normals, UVs, face winding, both CPU/indexed paths and the
unchanged sword and every other triangle. Replaces each 48-triangle
oval with a 56-triangle shell; total player +16 triangles and six
fewer submitted vertices. Peak procedural 8,499 (within the
existing 8,500 test guard), compact imported 8,703 and full
imported 10,237 triangles. Actual GLES3/forced GLES2 normal
screenshots are byte-identical:
`1b89f5166012d6bb07a04652a7b3296544757b1c9d4306affe2268e03baa7cde`.
Legacy exact preceding
`de8ef311340da51ee05727c9140a33575e6b54f0da3831170527dcd35238a437`;
orbit `338ed4e44f1438b1583b19dcfee6816474ebe907ca691667de06defa2310bd92`.
GPU touch 85→70 and SDL touch are byte-exact to earlier main.
Normal screenshot changes 54 pixels above three levels (mean
absolute RGB difference .00129). Seven actual close QA captures
(1.25 m, same walking/strike ticks) change 1,348–3,761 pixels
above five levels: the visible dorsal steel and shaped glove
follow the wrist, the guard and blade are unchanged. The temporary
camera is not shipped. The closed-hand silhouette, gauntlet
overlap and fine leather details remain candidates for refinement.

Two sequential same-host Mesa llvmpipe ABBA comparisons, 960×600
High, 60 warm-up plus 240 full measured frames, uncapped/VSync off.
Legacy/fitted/fitted/legacy mean loop times 32.269/35.206/34.816/
36.726 ms, GPU 31.333/34.289/33.685/35.728 ms. Reverse
fitted/legacy/legacy/fitted loop means 32.889/31.591/33.188/
33.114 ms, GPU 31.874/30.607/32.086/32.098 ms. All 239/240 GPU
queries; endpoint x=2.318 z=2.613 yaw=1.467 defeated=1. Identical
counts within modes: digest 13789253218560189584→9858073322594663536,
camera/light index sums 5,436,120→5,447,640. Small average
software cost (~0.5–0.6 ms loop), within run variability; guard
preserved, no general performance improvement or physical
120 FPS proof. Every measured frame exceeded 8.33 ms.

### Near tanned-leather surface refinement

The High near leather path retains the authored brown base colors
and coarse dye variation but replaces exaggerated directional
bark-like stripes with low-contrast pebbled hide. Two scales of
the existing packed periodic G channel supply dye variation and
a smaller secondary field, with a single additional near-only
texture lookup using the original mip chain. Color and roughness
fade from 5–13 m and near degenerate profile poles; geometric
normals, diffuse and shadow lookup are exact. No new geometry,
texture memory or sampler. `--pebbled-leather` defaults on;
`--legacy-leather-grain` restores the previous path.

A tested three-fetch candidate also perturbed the normal, but
at gameplay scale it was not visibly useful. Its two ABBA full
route comparisons showed software loop means 32.998/38.599/
34.019/31.794 ms (legacy, candidate, candidate, legacy), then
32.607/29.804/34.642/34.715 ms (candidate, legacy, legacy,
candidate). Therefore use the one-fetch color/roughness path:
three matching actual close-view comparisons at 1.40 m show
zero pixels differing above five levels from the expensive
candidate (mean absolute RGB .00077–.00258); normal view
zero pixels differing above three levels (mean .000023).
It retains essentially all of the observed visual benefit
without the additional two texture accesses and normal/direct
math. This is not validated micro-normal relief.

Strict C++17; UBSan material periodicity and integer leather
profile seam tests, eight JS regression tests and the isolated
simulation. Real GLSL comparison spans two hide tints, three
normal incidences, Low/Medium, far, polar and nonleather
controls: 23,889 near changed pixels, 30 exact controls, zero
unexpected changes or white-clipped pixels, 18,432 incidence
differences, clean GL state. Metal, skin, stone/weather, actor
pose, caster, terrain and previous material tests pass;
5,603,328 channels compared between actors-only/unified
shaders are exact. Default normal screenshot hash
`e174c962124d88a683a085cee6c7c37bea93229cbb8dea958d851a4a973231a4`,
legacy exact preceding
`1b89f5166012d6bb07a04652a7b3296544757b1c9d4306affe2268e03baa7cde`.
Normal view vs legacy changes 82 pixels above three levels
(mean absolute channel difference .00140); actual close QA
at 1.40 m over three identical gait/strike ticks changes
2,403–3,559 pixels above five levels, mean .039–.055.
Subtle more even, coarse hide color and shading on grip,
gloves and straps. The still-stylized character needs more
geometry work, including visible tasset/thigh intersections.
Temporary QA camera not shipped; no gameplay or geometry
change.
Forced GLES2 and unified default hashes match GLES3 exactly;
orbit `5660e05dc980817115bb856cd15b64fe95690b67f65e856f42d87f4cd3e675e2`.
GPU touch 85→70 and SDL touch stay byte-exact to the preceding
version.

Two sequential ABBA full-route comparisons for the chosen
one-fetch path, same-host Mesa llvmpipe 960×600 High, 60 warm-up
and 240 measured frames, uncapped/VSync off. Legacy/one/one/
legacy mean loop 31.889/30.788/36.854/32.960 ms, GPU
30.897/29.774/35.600/31.830 ms. Reverse one/legacy/legacy/
one loop 30.526/33.755/34.644/33.884 ms, GPU
29.608/32.839/33.649/32.747 ms. All eight 239/240 query
coverage, same digest 9858073322594663536, camera/light
indices 5,447,640 each and endpoint x=2.318 z=2.613
yaw=1.467 defeated=1. Mixed first comparison, favorable
reverse; observed variability is large. No generalized
speedup or physical 120 FPS claim; every measured frame
exceeded 8.33 ms. The one-fetch change retains the observed
visual result while avoiding the rejected candidate's extra
samples and normal perturbation.

### Articulated thigh tassets and clearance

Actual prior 1.40 m close views revealed the upper thigh cutting
visible jagged holes through the root-fixed hip plates during
the walk. The new original High tassets follow the same real hip
and knee joints as the rendered legs rather than rotating
independently from the trousers. A shared two-lame curved shell
uses four angular stations in the upper plate, five in the
lower and three rings per plate, including the rolled edge.
The upper plate overlaps the lower one. Two leather hangers
per side connect the moving plate to the unchanged belt; the
waist, buckle, torso rig, animation, collision, movement and
attack mechanics stay unchanged. Both mirrored mesh shells
are cached and only their thigh-local transform is evaluated
each pose. No new texture or asset. Each side replaces 32
triangles with 28 steel triangles plus four hanger triangles:
same total and 114 fewer indexed vertices for the two sides.
`--fitted-tassets` defaults on for High; `--legacy-tassets`
restores the prior exact shape. Medium, Low and legacy player
remain byte-exact.

Strict C++17; four UBSan standalone tests (8,646 gait poses,
119,860 torso poses, actor LOD/index mesh), eight JS tests and
isolated simulation. The actual geometric clearance regression
samples 483,840 points across both plate modes, 32 phases,
three strides, both gait paths and both legs. It uses the
rendered thigh profile's 10-sided circumferential polygon
with its longitudinal radial interpolation, and the conservative
elliptical root pelvis envelope. Old/new points inside the
corresponding thigh 13,332/0, pelvis 0/0; new points inside
the opposite thigh 0. Each phase also verifies stable plate
and strap triangle counts. These are sampled geometric
tests, not an exhaustive collision proof. Integrated smoke
compares 16 High pose/preset pairs; only the 64 tasset
triangles change, all other indexed geometry and sword
unchanged, CPU/indexed positions exact; mirrored shell winding,
finite unit normals, UVs and unchanged lower/legacy paths.
Prior pose, imported head envelope, LOD, caster and shader
tests pass. Peak procedural 8,499, compact/full imported
8,703/10,237; final dynamic vertices 5,980→5,866 and
20,724 indices unchanged.

Actual GLES3/forced GLES2 normal screenshot identical
`1f1f5f15606913aff3fa173a31f707e6f1b4d8b031c577aa4d9bd688e4af91ab`,
legacy exact preceding
`e174c962124d88a683a085cee6c7c37bea93229cbb8dea958d851a4a973231a4`,
orbit `bf54760bfeeca86f2c5ba8da8343ce19d54dd34bcfdf2fb964406b45fdad13bd`.
GPU touch 85→70 and SDL touch exact to previous. Normal
455 pixels above three levels (mean absolute channel difference
.01342); six matching close QA gait and strike frames at 1.40 m
show 15,170–16,997 pixels changed above five levels, mean
.740–1.451. The jagged thigh-through-metal cuts visible before
are absent in the inspected frames; the two armored plates
follow the legs with visible belt hangers. This is original
stylized armor and not yet cinematic character fidelity. Work
remains on articulation, overlaps of other garments and
higher-fidelity detail. Temporary close camera not shipped.

Two sequential ABBA tests on the same Mesa llvmpipe host,
960×600 High, 60 warm-up/240 measured full route frames,
uncapped/VSync off. Legacy/fitted/fitted/legacy loop mean
31.584/33.132/32.832/37.976 ms, GPU
30.728/32.062/31.823/36.769 ms; reverse fitted/legacy/
legacy/fitted loop 35.210/35.295/35.049/32.762 ms, GPU
34.028/34.399/33.959/31.812 ms. Mesh CPU medians
.277/.273/.272/.280 and .316/.318/.331/.309 ms.
Both paired software loop means favorable (~5.2% and ~3.4%)
with substantial run variance; no general physical speed
claim. Every sampled frame exceeded 8.33 ms. Identical
digest 9858073322594663536, 5,447,640 camera/light
indices each and 239/240 valid GPU queries in every run.
Unchanged final route x=2.318 z=2.613 yaw=1.467 defeated=1.

### Fixed-tick short-press input regression

A real SDL event-queue regression reproduced 14 failures out
of 120 checks on the preceding client. Both a press/release
drained together and a press/release distributed across
presentation frames with no simulation tick vanished for
keyboard Space, mouse left button, gamepad X/right trigger,
and touch Attack. Keyboard R, gamepad Y and touch Respawn also
lost quick presses, and a pending keyboard tap did not
survive controller removal. There was no report of physical
device failure; these are synthetic, reproducible cases.

The client now keeps a single pending attack/respawn edge
per keyboard, physical mouse, controller and touch input
source, ORed with existing held controls and consumed at
the next real fixed 60 Hz simulation step. Fast repeated
presses before the same tick coalesce, not an event queue
that can replay attacks after cooldown. Trigger edges use
the existing remapped threshold; touch latches only accepted
new contact owners. Synthetic touch/mouse echoes, OS key
repeat and unknown controller IDs cannot introduce edges.
An OS key repeat also cannot revive a key cleared after
focus loss. Focus loss and session exit/start clear all
latches; controller removal clears only its own, and changed
touch layout clears touch's. Touch Menu still takes priority
and clears session controls. Zero/invalid dt does not consume
intent. Existing held repeats, weapon cooldown, respawn and
in-game permadeath rules, movement, orbit and presentation
interpolation are unchanged; no engine or gameplay timing
changes.

The new native `--input-edge-smoke` diagnostic (also registered
as a CTest test when the SDL client target exists) uses real
SDL_PushEvent/PollEvent and App::step with synthetic device
IDs and SimulationClock, but no window, renderer, actual
controller or save files. It passes 170 checks: five attack
sources, three respawn inputs, combined and split queue
drains, 120 Hz half-tick presentation, capped catch-up,
duplicate presses coalesced, cooldown consumption, held
repeat/release, no replay after focus/layout/menu/session
or pad removal, unrelated input preserved, ignored
subthreshold/unknown trigger and synthetic echo, permadeath
retirement and eligible respawn. An early respawn press while
alive is not queued for a later defeat. The tested timing is
synthetic; physical mobile/gamepad latency remains unverified.
Strict C++17 build; UBSan input, vertical slice and core
tests (including one-shot, owner-capacity and clear behavior),
eight JS regressions and isolated simulation all passed.
Actual native rendering smoke remains unchanged: default GLES3
and forced GLES2 keyboard screenshot match preceding
`1f1f5f15606913aff3fa173a31f707e6f1b4d8b031c577aa4d9bd688e4af91ab`;
orbit, GPU touch 85→70 and SDL touch match preceding bytes.
The original and updated binaries both pass the 120 Hz synthetic
presentation test (108 moving half-tick samples, 108 orbit
samples, 156 simulation ticks); exact screenshot
`b78a710903540ed75c800c6aa1eade157c058d7940db541044f06c4b6a172a4c`.
CMake is unavailable in this environment; the registered
diagnostic was run directly from the strict native build.

Two sequential ABBA full-route comparisons of the pre-fix
binary versus the fixed input binary, same host Mesa llvmpipe
960×600 High, 60 warm-up/240 measured frames, uncapped/VSync
off. Before/fixed/fixed/before frame loop means
40.327/40.976/59.855/54.016 ms, GPU
38.820/39.756/57.822/51.861 ms; reverse
fixed/before/before/fixed loop 41.004/36.704/39.654/36.108
ms, GPU 39.824/35.203/38.613/35.004 ms. Simulation CPU
medians .002/.003/.004/.004 and .004/.003/.004/.004 ms.
The route uses synthetic held states, so these timings do
not measure physical input latency. GPU/loop variance
is substantial, but no new geometry/material/render state,
dynamic allocation or waiting is introduced by the latches.
All eight runs 239/240 GPU query coverage, identical digest
9858073322594663536, 5,447,640 camera/light indices each,
route x=2.318 z=2.613 yaw=1.467 defeated=1. No general speed
claim; every frame exceeded 8.33 ms.

### Fitted open-sided shoulder armor

The previous High pauldron used two closed ring profiles
that appeared as stacked spheres. The original replacement
is a cached open-sided shoulder cap with a small closed
crown, two overlapping curved lames and actual rolled
bottom rims. The scalloped front/back edges and inward
opening leave the sleeve and armpit exposed rather than
closing a ball across the arm joint. All layers use one
rigid upper-arm transform and the same shoulder/elbow as
the cloth and arm pose; longitudinal scaling follows
shorter legacy-arm poses, with inverse-scaled normals and
identity at the authored .305 m upper-arm length. The
bottom edge stays above 60% of the upper arm length.
No new asset or texture, no game-state or arm timing change.
Replaces 140 triangles/121 vertices with 136 triangles/100
vertices per shoulder (player -8 triangles/-42 vertices).
`--fitted-pauldrons` defaults on for crafted High;
`--legacy-pauldrons` restores the previous topology and
image. Lower quality and legacy player remain unchanged.

Strict C++17; four UBSan tests (19,362 analytic arm samples,
119,860 torso samples, actor LOD and index mesh), eight JS
and isolated simulation, prior SDL edge diagnostic 170 checks
pass. Both mirrored local surfaces have finite unit normals,
clockwise face winding, bounded positions and UVs. 60,928
samples of actual shell triangles at eight arm lengths
(.14–.40 m, including fixed and old poses) have zero points
inside the continuous conservative sleeve envelope; the
rendered 10-sided sleeve lies within it. This is sampled
clearance, not exhaustive whole-character intersection proof.
16 actual High pose/preset pairs across both arm modes:
only two shoulder meshes change, all remaining geometry
including sword exact, CPU/indexed positions equal and
topology stable. Prior gait, fitted tassets/boots/gloves,
torso, LOD, imported head and casters pass. Peak procedural
8,491, compact/full imported 8,695/10,229. Final dynamic
indices 20,724→20,700; vertices 5,866→5,824.

GLES3 and forced GLES2 default identical
`c50544e41d7cc15e626522f788f51320fd738430f3c2ccaba80d21c61172cc53`;
legacy prior exact
`1f1f5f15606913aff3fa173a31f707e6f1b4d8b031c577aa4d9bd688e4af91ab`;
orbit `0f0561a284d88c93cb41192d0745a239479981a97b616c5847a2ef5b9514955b`;
GPU touch 85→70 and SDL touch prior exact. Normal
265 changed pixels above three RGB levels, mean .00913.
Six actual 1.30 m matching gait/strike QA views have
11,248–12,776 pixels changed above five levels, mean
.452–.684. The rounded but shaped overlapping lames follow
the upper arm from down swing to forward strike without
the old oversized sphere-to-sphere gaps. Temporary close
camera not shipped; still stylized and not cinematic.

Two sequential ABBA comparisons, same-host Mesa llvmpipe
960×600 High, warm-up 60/240 measured full-route frames,
uncapped/VSync off. Legacy/fitted/fitted/legacy loop
35.617/36.631/36.476/37.266 ms, GPU
34.621/35.693/35.355/36.323 ms; reverse
34.035/37.733/40.423/48.441 ms, GPU
32.984/36.624/39.210/47.196 ms. Mesh CPU medians
.358/.340/1.034/.329 and .323/.318/.298/.351 ms.
First effectively tied, second highly variable and slower
on the last fitted run; no generalized speedup or physical
120 FPS claim. All measured samples exceed 8.33 ms. All
239/240 GPU query coverage, identical within-mode digest
9858073322594663536→6334279981632609296, changed actor
camera/light index sums 5,447,640→5,441,880 as expected
and route endpoint x=2.318 z=2.613 yaw=1.467 defeated=1.
Fewer submitted vertices/triangles and sampled sleeve
clearance are verified; general frame benefit is not.

### Original eye-specific dielectric response

The existing CC0-derived adult head's authored eye spheres
used the same diffuse material as skin and boar ivory. The
new separate HumanEye tag is applied only to the two imported
eye parts in crafted High detail. Both head tiers retain
their exact geometry, normals, corner colors, UV repeats and
base roughness. In the near High shader, distinguish the
authored brown iris pigmentation from the dark pupil and pale
sclera with bounded color lifts, cool the sclera slightly,
add a small cool reflected upper-sky patch plus a tight neutral
direct-light glint, and attenuate the old broad skin specular
lobe. The directional glint uses the same geometric sun and
shadow visibility; the small ambient reflection also fades
under occlusion and at back-facing normals. This is an
approximate dielectric response with no added samples,
texture, vertices, tangent stream or runtime asset; not
a physically complete eye model. The effect fades from
3.5–9 m; Low/Medium and fully faded eyes remap to the
identical original Skin shading. `--eye-light` defaults
on, `--legacy-eye-light` restores the exact previous mesh
tag/render path. Procedural heads, skin, tusks, hair, pose,
gameplay and all other materials remain unchanged.

Strict C++17; UBSan material mapping/periodicity tests,
eight JS regression tests and isolated simulation; the
170-check shared SDL input edge diagnostic passes. Actual
GLSL readback on pupil, iris and sclera tints: 46,403 near
changed pixels; 28 exact lower, far and backface controls;
zero unexpected changes, zero white clipping, 2,636 pixels
verified shadowed with a real occluder and bounded shadowed
brightness. The specialized/unified shader paths match
all 5,898,240 compared channels. The actual mesh tag smoke
tests 32 poses/presets per imported tier, 2,960 full and
1,200 compact authored-eye-only vertices remapped, then
compares entire CPU/indexed streams with legacy, including
unchanged boars and other materials. Existing head envelope,
skin, metal, LOD, caster and pose regressions pass. Geometry
and actor bounds/counts are unchanged.

Default normal GLES3/forced GLES2, unified, and explicit
legacy screenshots all remain exact preceding
`c50544e41d7cc15e626522f788f51320fd738430f3c2ccaba80d21c61172cc53`;
orbit `0f0561a284d88c93cb41192d0745a239479981a97b616c5847a2ef5b9514955b`
and touch85→70/SDL prior exact. This is close-view rather
than ordinary third-person fidelity. Four matching actual
0.68 m face QA views show 696–744 pixels changed above
five levels, mean absolute .0138–.0159. Compared with
an earlier candidate that added only corneal sheen, the
final iris/sky-patch formulation alters another 443–467
pixels, giving more legible brown irises and a restrained
catchlight without copying a likeness or adding geometry.
The model is still stylized; further eyelid/face shape
work is not represented by this material improvement.
The temporary close camera is not shipped.

Performance check: same-host Mesa llvmpipe 960×600 High,
60 warm-up/240 measured full route frames, uncapped/VSync
off. Normal camera legacy/eye/eye/legacy loop means
32.928/36.316/37.043/33.943 ms, GPU 32.052/35.389/
35.930/32.713; reverse eye/legacy/legacy/eye loop
41.632/56.709/60.865/61.663, GPU 40.299/54.870/
58.761/59.818. Temporary 0.68m close camera QA route
legacy/eye/eye/legacy loop 37.923/62.656/69.405/52.801,
GPU 37.000/60.403/67.347/51.081; reverse eye/legacy/
legacy/eye loop 92.306/80.616/80.261/84.066, GPU
90.098/78.330/78.593/81.478. Same-mode counts and route
exact in all runs: standard digest 6334279981632609296,
camera/light indices 5,441,880 each; QA digest
11099617800243282307, camera 6,546,360/light 5,441,880
due to closer head LOD. All 239/240 queries; endpoint
x=2.318 z=2.613 yaw=1.467 defeated=1. Large host variance
even within legacy mode; standard comparisons mixed, close
route means slower with eye material, not a reliable isolated
shader-cost measurement.

A separate temporary same-process actual shader diagnostic
alternated 16 batches of 40 completed 96×96 draws with the
entire quad tagged Skin or HumanEye, same geometry/tint/
lighting and uploads outside timing. Skin median of batch
means 1.027 ms, tagged eye .836 ms (means 1.098/.860).
This does not prove a speedup or scale linearly to gameplay,
but does not reproduce a large isolated eye-shader cost.
Keep the bounded High near path and exact fallback, no
generic physical performance claim. All full-route samples
exceeded 8.33 ms. Temporary QA diagnostics not shipped.

### Neutral eyelids and softer original brow pigment

The previous imported generic adult head had a deliberately
opened eyelid rim; after the close eye-material refinement,
actual QA showed almost circular eyes and dark rectangular
brow patches. The offline converter now reduces the
symmetric eyelid lift from .053 to .025 source units,
tapers brow pigmentation with a shallower curved Gaussian
arch and reduces the old strong contrast. This preserves
the underlying generic CC0-derived neutral face rather
than trying to produce any particular character likeness.

The exact previously documented MakeHuman source was
retrieved at the same pinned commit, SHA-256
`8e761e6624b8f54536409135d1636da63b32486a90d4897f84e121d144f6fb4c`;
its own CC0 header was verified. Blender 4.3.2 reproduced
both preceding local assets byte-for-byte before the
converter change. The new converter also reproduced both
new local assets exactly on a second independent conversion:
full SHA-256
`253663bfd8df4cac062bb12ace07a25abaeda35633e51b9b1cefcb3560d7b9e6`
(70,704 bytes), compact
`4c49b233180836847b1ccc6a6962d02a80490b62f7c4064eb396314a65418d7a`
(32,232 bytes). Both hair and authored eye binary parts
are byte-identical to their previous counterparts; only
the skin part changes. EXACT same per-part vertex/triangle
counts, asset byte lengths, decoder limits and full/compact
LOD triangle savings. No new source shipping, runtime
dependency, texture, sampler or geometry budget.

A new UBSan asset regression rasterizes actual local
skin and eye triangles into a frontal orthographic
.25 mm grid, testing occlusion with interpolated depth
rather than mere helper bounds. Old/new visible eye area
samples full left 7,834→6,238, right 7,964→6,222;
compact 7,234→5,848 and 7,465→5,890. Frontal height:
full 84/85→68/66 and compact 79/75→68/64 cells, widths
stay about 123–127 cells. Both new tiers pass the bounded
aperture, symmetry, original exact counts, corruption,
bounds, winding/index/size decoder tests; both previous
assets deliberately fail the new aperture bound. This is
a front-view projection, not an exhaustive proof from
every possible angle or animation.

Actual same-camera 0.68 m QA walk/strike captures show
5,332–6,110 pixels changed above five levels, mean
absolute RGB .136–.192. The previously wide startled
eye opening becomes more almond-like and the blocky brow
pigment is softened while the authored iris/cornea shader
and hair stay intact. Still clearly a stylized generic
development head, not AAA. Temporary close camera not
shipped. Eight JS tests and isolated simulation passed.
Strict native C++17 application and both UBSan asset
diagnostics passed. Actual GLES3/forced GLES2 default
screenshot identical
`ef8ea401aec2e1eb19fc4c2c6c0a2fc20f8b2bee5163b0c968c14eb46d138d4a`
(4 pixels above three levels vs preceding, mean .0000718),
full-head `0de2fa66077b5faa706d3b7c2e361043feae3d76bbfcb82216d668cd73ccfda8`,
orbit `a141f2d3c4c1d498c707311c1970a46d30355e1493708b120d17e90901b7351c`.
GPU touch 85→70 and SDL touch remain exact to preceding.
Both imported tiers positively loaded and validated; prior
rigged envelope (506,352 full and 233,184 compact vertex
samples), pose, eye-tag, shadow/LOD/caster and 170-check
input regression all passed. The original procedural fallback
remains available; no license or loader behavior changes.

Same byte-identical native executable and assets other than
the two head files for both modes; Mesa llvmpipe 960×600
High, warm-up 60/240 measured full route frames, uncapped
and VSync off. Old/new/new/old standard loop
32.886/36.074/40.389/32.298 ms, GPU
31.890/35.052/39.030/31.376 ms; reverse loop
37.936/32.568/36.114/37.748, GPU
37.010/31.680/34.956/36.319 ms. Temporary same near-face
camera (0.68 m) old/new/new/old loop
37.130/40.222/50.666/41.539, GPU
36.290/39.168/49.418/40.383; reverse
45.726/42.771/45.569/41.078, GPU
44.880/41.532/44.374/40.156. Standard pairs slower
on this host, close pairs mixed, substantial variability
despite unchanged draw counts/asset sizes and identical
runtime code. No generalized speed claim or physical
120 FPS verification. All runs 239/240 GPU queries,
standard digest 6334279981632609296 and camera/light
5,441,880 each; close digest 11099617800243282307,
camera 6,546,360/light 5,441,880 each within mode, route
x=2.318 z=2.613 yaw=1.467 defeated=1. Every measured
frame exceeded 8.33 ms.

### High scenic hillside surface variation

The original non-playable scenic landscape now has finer patches of
grass and weathered soil at High, rather than relying exclusively on
interpolated terrain vertex color and the very broad grass noise.
The packed material lookup already performed in the meadow path is
reused: rotate its coordinate field and increase its frequency 3.4×
with a smooth transition from 24 to 38 m square radius, then use
the existing R/G grass/gravel channels to modulate the authored
slope/curvature palette. No additional texture fetch, image, sampler,
geometry, draw, or asset allocation. The bounded darker grass and
warmer highlights make the slopes read less like uniform green clay.
The photo-meadow distance fade and normal calculations are unchanged;
only its broad material color/patch field changes outside the flat
square. High with the photo meadow active enables the feature;
`--hill-detail` requests it, `--legacy-hill-detail` restores the prior
shader, and `--legacy-landscape` disables it. Lower settings, absent
meadow textures and software SDL renderer retain their original paths.
The static scenic mesh, placement, material identifiers, shadow casters,
camera, actor-only shader, gameplay and 48 m playable square are unchanged.

A real 96×96 shader A/B renders the same grass meshes at four signed
world coordinates and tests the shared terrain-only specialization.
The final bounded variant changes 14,276 pixels by over three channel
levels, with no newly saturated channels. Thirty-seven control draws
cover low/mid detail, texture-disabled/mid photo modes, Earth, and the
existing inner square; along with four far texture independence
comparisons, maximum control difference is one 8-bit value (Mesa
shader compilation rounding). Narrow vs environment shader comparison
is exact across 147,456 channels. The final variant limits the upper multiplier to keep the highlights
restrained; it passes the no-new-saturation guard. Strict C++17 and
UBSan material/stitched landscape tests, eight JS unit tests, and
isolated legacy smoke passed. In the actual straight High frame,
24,867 pixels changed by more than three levels, 13,291 by more than
five, mean absolute RGB .3132/255. The visible changes above the field
are confined to the scenic hills; the quality is incremental, not AAA.
Default GLES3 and forced GLES2 are byte-identical
(`5ca3e8be6f1625622bd9c4bb8069a0f0172c655ca9f58380dd8c4bf40368b806`);
legacy comparison matches prior main exactly
(`ef8ea401aec2e1eb19fc4c2c6c0a2fc20f8b2bee5163b0c968c14eb46d138d4a`).
The orbit view changes 12,308 pixels by over three levels, 5,684 over
five, mean absolute RGB .1760/255. The orbit legacy capture exactly
matches prior main; unified-material High matches the new specialized
High capture byte-for-byte. The GPU 85→70 touch and SDL touch captures
are also byte-identical to the preceding main, and all 170 synthetic
SDL input edge checks pass. These are actual offscreen GLES/SDL
entry-point tests, not physical-device frame or input latency tests.

Same executable, assets, Mesa llvmpipe 960×600 High,
60 warm-up/240 measured frames, uncapped/VSync off. Two interleaved
pairs (legacy/new/new/legacy then new/legacy/legacy/new):

| Mode | Full loop mean (ms) | GPU query mean (ms) |
|---|---:|---:|
| Legacy 1 | 40.321 | 39.261 |
| New 1 | 32.040 | 30.961 |
| New 2 | 31.641 | 30.743 |
| Legacy 2 | 34.734 | 33.478 |
| New 3 | 31.364 | 30.279 |
| Legacy 3 | 34.856 | 33.695 |
| Legacy 4 | 32.888 | 31.970 |
| New 4 | 36.760 | 35.442 |

All runs recorded 239/240 timing queries, identical submitted-count
digest 6334279981632609296, camera/light indices 5,441,880 each and
route endpoint x=2.318 z=2.613 yaw=1.467 defeated=1. First pair favored
the change, reverse was approximately tied; host variation precludes
a speedup claim. Retain the additional High detail with the legacy
switch because it adds no texture fetch or draw and the full-route
tests did not demonstrate a consistent regression. Every measured
frame exceeded 8.33 ms; no physical 120 FPS verification.

### Release regression harness and copied head assets

The recommended native Release entry point now protects the new eye
aperture and asset decoder assertions. The human-head test target gets
the same test-only `/UNDEBUG` (MSVC) or `-UNDEBUG` (other compilers) as
adjacent targets and a compile-time guard if NDEBUG survives. Argument,
asset open, bounds and complete file read failures are explicit;
the read is no longer inside an assertion. The runtime library/client
retains the ordinary Release flags. When the graphical target exists,
two CTests compare its full and compact copied head payloads against
the exact source files. Headless-only configuration keeps its two
source-head tests but does not pretend to test client packaging.
README distinguishes headless tests from an explicitly built client.

Reproduced the regression first: CMake 3.31.10, GCC 14.2,
`-S engine`, Release, baseline head test compiled with
`-O3 -DNDEBUG`. Both exact previous round-eye assets incorrectly
reported PASS (left/right apertures 7,834/7,964 and 7,234/7,465).
After the change the compile command ends in `-UNDEBUG`, both
current assets pass, and both prior assets fail the aperture
assertion (exit 134 with core dumps disabled); missing asset and
invalid option give exit 1 and 2. A direct NDEBUG-only compile
fails the intentional guard; strict C++17 UBSan tests pass with
assertions enabled. All tests used isolated old asset files, never
replaced source assets.

Clean Release configure explicitly built `project-aincrad` and all
test targets. This cloud Debian host has SDL2 runtime 2.32.4 and
matching verified release headers from SDL tag `release-2.32.4`
(2359383fc187386204c3bb22de89655a494cd128); a scratch-only CMake package
adapter bound the exact headers and installed shared library, without a
system install or project dependency changes. Header and linked runtime
versions agreed. All 40 CTests passed in 1.52 s, including
`cardinal-input-edge-smoke`, both source-head and both copy checks.
Replacing only the scratch output full head with the old asset and
temporarily removing the compact copy made both copy tests fail; after
restoring they both passed, hashes match the current source:
full `253663bfd8df4cac062bb12ace07a25abaeda35633e51b9b1cefcb3560d7b9e6`,
compact `4c49b233180836847b1ccc6a6962d02a80490b62f7c4064eb396314a65418d7a`.
The separately configured headless Release target also passed both
source tests. Eight JS unit tests and isolated legacy smoke passed.

Actual offscreen GLES3 High Release client smoke positively loaded the
copied CC0 head assets, passed prior 336-pose envelopes for each LOD and
new hillside shader isolation, and reproduced the preceding screenshot
byte-for-byte (`5ca3e8be6f1625622bd9c4bb8069a0f0172c655ca9f58380dd8c4bf40368b806`).
No runtime graphics behavior, game state, or assets changed; no physical
device performance or latency claim.

### Baked scenic terrain sky visibility

The original scenic rings now carry a separate baked ambient sky
visibility term, rather than painting more darkness into the terrain
albedo. For each shared vertex, eight azimuths sample actual triangulated
terrain at 4, 8, 16, 32 and 48 m. The maximum positive horizon slope
relative to the local tangent is converted to squared sine, averaged
across directions, and artistically amplified into a bounded 8-bit
visibility. Fade the term over 14 m outside the playable boundary;
no change to the flat field or areas outside the existing mesh. This
is an approximate, art-directed broad sky-occlusion bake, not exact
hemispherical integration or a new terrain shadow ray tracer.

Store the factor in the previously opaque Grass vertex alpha; High
terrain's shader multiplies only its ambient occlusion coefficient
by that value. Direct light, specular, shadow-map visibility, material
albedo, normal, final opacity, geometry and all asset/texture layout,
draw counts and placement stay unchanged. The actor-only shader
does not include this path. SDL's blended terrain already outputs
opaque RGB and ignores this baked alpha; lower settings retain 255.
High defaults to `--terrain-sky-occlusion`;
`--legacy-terrain-sky` disables the bake and the previous legacy
landscape likewise keeps its original alpha. No added sampler, texture,
vertex stride or dynamic horizon evaluation.

Strict C++17 UBSan landscape regression confirms exact topology,
positions, normals and RGB for every cached/uncached sample, 2,088
triangles and 1,104 unique vertices (no seams). Visibility differs
on 1,048/1,104 samples, minimum 119/255, mean 205.784, with inner
boundary exactly 255 and all prior geometry/root-height tests passing.
Synthetic level/sloping plane/convex ridge/concave bowl sky obstruction
0/3.23e-16/0/.427425 isolates the geometric horizon term. Optional O2
static generation A/B (12 measured rebuilds per run, three warm-ups,
direct/cache/cache/direct, digests now include alpha):

| Palette | Direct 1 ms | Cache 1 ms | Cache 2 ms | Direct 2 ms |
|---|---:|---:|---:|---:|
| Original | 5.3052 | .9878 | .9682 | 5.4093 |
| Eroded | 13.5492 | 2.1659 | 2.2782 | 9.9184 |
| Eroded + baked sky | 132.3685 | 21.7803 | 22.0416 | 126.5509 |

Exact direct/cache digests 8802325657746037723, 15757366061537905411,
9553146958182615427 respectively. About 20 ms extra cached scenic
initialization on this CPU, not per frame. Actual 64×64 shader A/B
with synthetic sky factor .6 vs 1 changes all 8,192 Grass pixels,
zero brighter/incorrect-opacity channels, 16 exact other-material
and lower-tier controls. Relative RGB loss .17623 on unlit and
.07013 on directly lit controls, as expected from the separate ambient
term. Specialized vs ordinary environment readback exact.

Actual straight High view changes 21,178 pixels by over three RGB
levels, 693 by more than five; mean .2301/255. Actual orbit changes
4,173 by over three, mean .1228/255. The effect is intentionally
subtle at the regular camera and existing aerial distance. A temporary
close scenic QA camera at (16,31,93), looking toward (16,19,128),
shows substantially better grounded, darker ambient valleys while
preserving their lit slopes: 277,742 pixels change by over three,
258,277 over five, mean 4.0800/255, maximum 15. The QA camera is not
shipped and does not extend the gameplay world. Still original
bounded stylized scenery, not AAA.

Strict native build, eight JS unit tests, isolated smoke, and actual
GLES3 and forced GLES2 default straight captures match one another
(`8155f6242bf6615d5a0d0cbd697f6eed68711c485c9ce70c5e754eb2af850c29`).
Legacy straight matches preceding main exactly
(`5ca3e8be6f1625622bd9c4bb8069a0f0172c655ca9f58380dd8c4bf40368b806`),
and legacy orbit matches prior orbit byte-for-byte. Actual unified
High matches the specialized High capture; 85→70 touch and SDL touch
remain exact to preceding. No protected geometry or assets added.
All 170 synthetic SDL input checks passed.

Mesa llvmpipe 960×600 High, 60 warm-up/240 full route frames,
uncapped/no VSync. Same executable (new shader) and assets;
legacy alpha/new alpha/new alpha/legacy alpha followed by the
reverse order:

| Mode | Full loop mean (ms) | GPU elapsed mean (ms) |
|---|---:|---:|
| Legacy 1 | 70.059 | 67.526 |
| New 1 | 44.529 | 43.340 |
| New 2 | 66.878 | 64.636 |
| Legacy 2 | 63.314 | 61.356 |
| New 3 | 38.865 | 37.619 |
| Legacy 3 | 60.800 | 59.093 |
| Legacy 4 | 59.972 | 57.827 |
| New 4 | 61.124 | 59.133 |

Each run recorded 239/240 GPU queries, submitted-count digest
6334279981632609296, camera/light indices 5,441,880 each, and final
route x=2.318 z=2.613 yaw=1.467 defeated=1. Both grouped measurements
favored baked alpha on this highly variable software host; same
shader means this controls the asset alpha/geometry path, not the
incremental shader multiplication itself. No cross-host or overall
speedup claim.

A separate prior executable/new executable/new/prior A/B on the same
host controls the actual added shader calculation and static bake
together (same route and assets):
loop means 63.127/63.334/55.107/75.790 ms,
GPU means 60.764/60.984/52.830/73.336 ms. Same digest and camera/light
index counts. The first pair was about tied and the second favored
the new build; software scheduling noise is substantial. Keep the
bounded High lighting refinement and explicit fallback because the
tests do not show a consistent regression. All measured frames were
slower than 8.33 ms; no physical 120 FPS validation.

Clean CMake 3.31.10 Release explicit client target and all test targets
built with the matching SDL 2.32.4 scratch adapter documented above;
40/40 CTests passed (3.43 s), including expanded landscape test,
client copies and input queue. No new dependency or project setting.

### Clustered live distant broadleaf crowns

The existing distant broadleaf High templates now break up some large
single crown masses into a principal clump and a smaller overlapping
satellite. Preserve the original bough/trunk geometry and colors
byte-for-byte. High uses 20+8 foliage faces per cluster instead of
one 28-face lobe. Medium splits two alternate branch clumps into a
closed rounded 12-face principal volume and inset 8-face satellite;
the other three clumps retain the original 20-face rounded lobes.
Thus both live tiers retain the same 136/192 total faces respectively.
The compact rounded volume has two staggered rings without pointed
end poles; four/five stations generate 12/16 closed triangles.
Fit the foliage independently to the exact old union culling
envelope with inverse-scale normals, preserving trunk positions,
overall height, all 160 placements, projected size, LOD thresholds and
both directional atlas variants.

The new High-only live medium buffer adds 136×3×36 = 14,688 static
bytes; the existing high broadleaf buffer is simply replaced.
No extra faces, instance data, draw calls, textures or shader work.
Lower presets, ultra geometry and both legacy/natural atlas source
meshes remain unchanged. `--clustered-broadleaf` is the High default,
`--legacy-distant-broadleaf` restores the previous live meshes.
Existing optional forest/no-instancing fallback unchanged.

Strict C++17 UBSan forest tests: deterministic exact face budgets,
bounds, bark bytes and all five unchanged templates; the rounded
four/five-station shapes have closed edge incidence and outward
winding, all seven split clumps overlap their principal volume
(4–12 satellite vertex occurrences inside the principal face
half-spaces per group), no detached crowns. All 160 placement bounds,
original/natural impostor bytes, culling, mip and LOD checks pass.
Actual instanced GLSL A/B: four yaw angles and both live tiers
(8 comparisons) preserve exact triangle/instance/draw counts,
coverage 11,613 prior vs 10,874 new across captures;
4,652 pixels changed by over three channel values, 1,199 silhouette
coverage pixels changed. Four lower-tier controls byte-exact.
Per-angle coverage within the bounded 80–125% guard. An initial
double-bipyramid candidate failed the per-angle coverage guard
(11,613/10,055 overall); a second all-rounded staggered two-ring
candidate passed but appeared overly box-shaped in the scene.
The final hybrid retains rounded principal clumps and only adds
inset satellite shapes where their overlap is verified.

Actual High straight capture changes 1,188 pixels by over three
levels (976 over five, mean .0400/255), and orbit changes 2,237
(1,583 over five, mean .0837/255). In a temporary closer QA view
from (-2.8,8,38) toward the original broadleaf at (-2.81335,8.7,56.2945),
there are 45,132 pixels changed by over three values (35,906 over five,
mean 1.8647/255); visible smaller clumps break up the uniform large
crown silhouettes without changing branches, terrain or trees'
positions. Still stylized distant meshes, not a high-detail nearby
tree system; the temporary scenic camera is not shipped and does
not add traversable area.

Default GLES3 and forced GLES2 match exactly
(`501334cd30f847ff4a247cd51ad4b0becdd30539dc83251b6689691b534b6107`).
Legacy straight is byte-identical to preceding main
(`8155f6242bf6615d5a0d0cbd697f6eed68711c485c9ce70c5e754eb2af850c29`).
Orbit legacy also exact; new orbit
`fb4a609fe54c2434f3a2fc6a3d3c35f8171f3bfcfba6fcb8ed36344d463222bb`.
GPU 85→70 touch and SDL touch match prior main; the no-atlas geometry
fallback, 170 input queue checks, eight JS unit tests and isolated smoke
also pass. Actual default/legacy straight forest counts remain
43 instances, 2,848 triangles, five draws, 24 impostors and zero
steady instance upload bytes.

Mesa llvmpipe 960×600 High, 60 warm-up/240 full route measured frames,
uncapped/no VSync; same binary with legacy/new/new/legacy and reverse:

| Mode | Full loop mean (ms) | GPU query mean (ms) |
|---|---:|---:|
| Legacy 1 | 34.145 | 33.206 |
| New 1 | 31.780 | 30.896 |
| New 2 | 32.241 | 31.247 |
| Legacy 2 | 38.429 | 36.930 |
| New 3 | 32.775 | 31.780 |
| Legacy 3 | 37.195 | 36.064 |
| Legacy 4 | 39.090 | 37.558 |
| New 4 | 37.885 | 36.883 |

All runs recorded 239/240 GPU queries; submitted-count digest
6334279981632609296, 5,441,880 camera/light actor indices each,
57 peak woodland instances, 3,468 peak triangles, five peak draws,
42,408 total instance upload bytes and 37 peak impostors, with exact
route x=2.318 z=2.613 yaw=1.467 defeated=1. Both grouped comparisons
favor the new mesh on this variable software host, but identical
geometry counts and considerable scheduling variation warrant no
general speedup claim. All measured frames exceed 8.33 ms; no
physical 120 FPS proof. Keep the same-count clustered silhouette
option enabled at High with explicit legacy fallback.

Clean CMake 3.31.10 Release built the explicit SDL client and all test
targets using the previously verified matching SDL 2.32.4 headers/runtime
adapter. All 40 CTests passed in 1.91 s, including forest attachments,
asset copies and input edge regression.

### 128-pixel native forest impostors and expanded High band

The original natural woodland atlas can now bake its existing 16
directional views at 128×128 pixels per tile, twice the linear
resolution of the previous 64×64 tier. Both versions use the same
original rich bake-only geometry, view directions, world extents,
color/normal premultiplication and 2×2 coverage supersampling.
The old 256×256 pair stays available for lower presets and fallback;
the new High pair is 512×512 each (2,097,152 extra base RGBA bytes;
2,796,200 bytes including complete mip chains, about 2.67 MiB).
No extra live shader texture lookup or sampler unit, draw or instance
format. The existing vertex shader receives the tile resolution
uniform and samples half-texel-inset bounds of the correct tile.

Power-of-two tile alignment keeps mip footprints independent through
the 4×4 atlas (one texel per view). For the new High pair only,
override the final cross-view 2×2 and 1×1 mip levels with transparent
texels; ES2 retains a complete mip chain, and subpixel trees fade
instead of blending with neighboring directional views. The same
premultiplied coverage and normal validation applies to both atlas
sizes, with scaled gutter/coverage bounds. GPU capacity and upload
errors fall back to the original 64px atlas without losing forest
meshes. High uses the 128px natural pair by default;
`--legacy-forest-atlas-resolution` restores the 64px pair,
`--high-forest-atlas` explicitly requests High. Non-natural
and disabled-atlas paths remain unchanged, and lower presets always
bind the original pair.

High 128px permits a wider mid-mesh-to-card hysteresis band:
enter below 72 projected pixels, retain until 84 (formerly 50/62);
near meshes selected by baseline hysteresis are **never** reduced.
Switching atlas resolution resets only the expanded-band card history,
not baseline tier history. Same instance coordinates, culling bounds,
view extents and world/game state. In the actual fixed test frustum,
29→47 cards, 2,698→422 triangles, 49→49 visible instances and
baseline near selection unchanged. The ordinary straight gameplay
capture has 43 forest instances, 2,848→410 triangles,
5→4 draw calls and 24→41 impostors, with zero additional steady
instance upload bytes; this is optimization of the scenic pass,
not the full frame budget.

Strict UBSan forest tests preserve both old atlas variants' exact
bytes, deterministic 128px bake (including when clustered live
meshes are selected), all sixteen direction extents, complete
premultiplied coverage/mip checks, placement/cull/LOD regressions.
Partial coverage samples 2,902→7,090; 3,914 downsampled texels differ
by over three coverage levels, maintaining per-view coverage bounds.
O2 CPU bake timings on this host (64/128/128/64/64/128):
76.114/132.220/125.823/72.341/66.045/128.985 ms. Deterministic
base-map digest 4199892822873015996 (64) and 5842206564373573007
(128). This is a one-time optional High initialization cost, not
per-frame work. Actual GPU 64/128 card readback for both species
and two angles: coverage 5,038/4,906, 1,662 pixels differ by over
three levels; four exact lower-preset comparisons and 28 actual
band/draw-count checks pass, including switching back to the
legacy band after a High card and preserving a near-tier mesh.

Actual High straight capture differs above three levels on
6,064 pixels, 5,227 above five, mean .1720/255. The original
far woodland seen through the gateway has more detailed irregular
leaf silhouettes and less faceted canopy volume (same original
rich bake, now shown at appropriate projected size). The new
High screenshot `a4495a217fbb8c28bdbc4019040ec13f0d33d72f0fd5c1804d03e8905fff4762`
and legacy `501334cd30f847ff4a247cd51ad4b0becdd30539dc83251b6689691b534b6107`
show the retained explicit fallback; the legacy frame matches the
preceding main byte-for-byte. Still a bounded stylized original
development scene, not photorealistic or AAA; directional cards
retain eight azimuths per species and are not appropriate for
the existing near mesh tier.
Forced GLES2 matches High GLES3 exactly. Orbit High
`54928e26dc708d0f0e89877783c166390a2b384cd5fd65f6ad3b86375659ff74`
differs on 2,696 pixels above three levels, 2,008 above five,
mean .0706/255; legacy orbit identical to prior main. GPU 85→70
touch and SDL touch captures unchanged. No-impostor and legacy
atlas-art smoke paths pass. Strict native C++17, eight Node tests,
isolated legacy smoke and all 170 synthetic input edge checks pass.

Mesa llvmpipe 960×600 High, 60 warm-up/240 measured route frames,
uncapped/no VSync. Same executable, 64/128/128/64 followed by reverse:

| Mode | Full loop mean (ms) | GPU query mean (ms) |
|---|---:|---:|
| 64px 1 | 32.622 | 31.679 |
| 128px 1 | 33.095 | 32.036 |
| 128px 2 | 32.410 | 31.419 |
| 64px 2 | 32.946 | 31.918 |
| 128px 3 | 34.647 | 33.552 |
| 64px 3 | 32.715 | 31.730 |
| 64px 4 | 35.671 | 34.359 |
| 128px 4 | 30.840 | 29.933 |

Each run has 239/240 GPU queries, unchanged actor camera/light
indices 5,441,880 each, fixed route x=2.318 z=2.613 yaw=1.467
defeated=1. Per-mode submitted-count digest 6334279981632609296
(64px) and 574601944808059608 (128px); forest-specific change
reduces peak triangles 3,468→1,212 (65.1%), peak draws 5→4,
same 57 peak instances, 37→53 peak cards. Instance uploads
42,408→56,184 bytes over the route as more objects cross the new
band. First grouped frame times are effectively tied, second
slightly favorable for 128px, with substantial host variation.
Retain High visual improvement and measured reduction in forest
geometry/draws, but do not claim universal or full-frame speedup.
All measured frames exceed 8.33ms; no physical 120 FPS proof.

Clean native Release CMake build explicitly compiled the SDL2 client
and all test targets with the verified matching SDL2 2.32.4 adapter.
All 40 CTests passed (2.29 s), including the expanded forest test,
input queue and runtime asset copy checks.

### Grounded woodland ambient light

The first-field woodland now attenuates ambient sky beneath its eleven
existing tree anchors. A bounded original canopy/root approximation fades
to full sky at the paved road and the exact 48 m field boundary. This is
not simulated global illumination, a directional cast shadow or new
collision. All ground positions, slopes, material colors and directional
shadow maps are unchanged. The high meadow carries the factor in the
existing opaque Grass vertex alpha. Every dense tuft obtains the same
quantized triangular interpolation from a 208-byte cached grid, using
the existing instance color alpha (32 bytes/instance, unchanged). A
packed RGB+sky varying attenuates only the ambient lobe of both blade
shader variants. No new geometry, texture lookups, passes or per-instance
upload bytes; the small shader arithmetic and startup bake are measured
rather than assumed cost-free. The low/medium meshes, SDL fallback,
legacy meadow and untextured paths remain unmodified. The RGB-only
blade shader remains available if the optional compiled path fails.
Use `--legacy-woodland-sky` for the original rendering or
`--woodland-sky` to enable the default feature explicitly.

The CPU regression verifies the exact mesh diagonal on both sides of
the field, boundary/grid seams and unchanged patch topology, transforms,
RGB and bounds; 7,280 of 11,035 tufts receive a nontrivial sky factor
(minimum 138, mean 220.34 of 255). The actual GPU blade readback covers
both template tiers and both lighting variants; 2,332 covered pixels
are darker, no coverage/alpha change or brightened pixels, four exact
disabled controls. The existing terrain readback establishes that the
same alpha affects ambient, not direct light or other materials.

Actual 960x600 GLES3 and forced GLES2 smoke captures match across
backends; the explicit legacy capture is byte-identical to the prior
main (SHA-256 a4495a217fbb8c28bdbc4019040ec13f0d33d72f0fd5c1804d03e8905fff4762).
High default changes 28,367 pixels by more than three RGB levels.
The medium touch capture is also byte-identical to the prior build.
Clean native Release CMake compiles the SDL client and all 40 tests
pass (2.04 s). The strict UBSan dense-grass check and eight JS unit
tests/isolated smoke pass.

A warmed 30-field generation sample, repeated in alternating order,
shows original 2.72–3.10 ms versus sky 3.10–3.45 ms per field;
this is a bounded startup-only cost on the test host.

Same-host uncapped 960x600 Mesa llvmpipe ABBA, 60 warm-up/240
measured frames each:

| Mode | Mean loop ms | GPU query mean ms |
|---|---:|---:|
| Original | 33.173 | 32.176 |
| Sky | 36.309 | 35.414 |
| Sky | 30.556 | 29.631 |
| Original | 33.996 | 32.925 |

All four routes have equal submitted-count digest 574601944808059608,
actor indices, final state, 2,460 peak grass instances, 22,777 peak
grass triangles, two peak grass draws and 9,918,048 total instance
upload bytes. Each has 239/240 GPU queries. The averages are effectively
tied relative to host variation; no demonstrated full-frame speedup.
Every measured frame exceeds 8.33 ms, and this is not physical 120 FPS
qualification. The bounded visual improvement does not expand the world
or change game state.

### Original worn gravel road

The flat field lane gains an original, irregular warm/dusty compacted
footpath and patchy loose gravel, not a modern painted road or canonical
location. Its exact original 7.2 × 48 m footprint and material UVs
remain. High only re-tessellates the twelve road triangles to 192
triangles (117 shared color samples); they remain flat, uncastered,
and connected to the same road/verge boundary. The new RGB palette
is deterministic with smoothly fading road and field ends. The
existing Earth vertex alpha 104–216 tags compaction, while legacy
alpha 255, all unrelated materials, and lower meshes remain unchanged.
The existing gravel photo diffuse is tinted by those samples; the
existing normal/roughness/occlusion sample is gently attenuated under
compacted patches without new textures or fetches. The existing stock
photo UV and directional shadow lookup are untouched. Procedural
fallback still sees the tessellated color, and rendering remains
opaque. Use `--legacy-road-wear` for the previous mesh and
`--worn-road` for the new High default.

The authoring check verifies 77 of 117 changed color samples, 34
strongly compacted, actual encoded alpha 126–216, exact shared edge
color and bounded no-hole footprint. The actual geometry smoke
compares all non-road triangles byte-field-for-field, low meshes,
caster flags, flat positions, UVs, exact samples and total area.
Actual GLES readback: 4,096 colored-gravel pixels changed, zero
alpha errors, 23 exact material/tier/neutral-edge controls; maximum
terrain-specialized/unified shader difference zero. Strict UBSan
regression and all 40 clean Release CTests (2.11 seconds), eight JS
unit tests and isolated smoke pass. In the ordinary 960×600 capture
94,452 pixels change by more than three RGB levels, 81,306 by more
than five. No simulation state, walkability, floor size or
licensed content is changed.

Ordinary High GLES3, forced GLES2 and clean Release screenshots are
identical (SHA-256 eb32a8c053d2020951c7dc734e7df0ffe044f28df6ce33d37aa022a84489f098).
Explicit legacy capture is byte-identical to prior main
(358aabcef8c2ed1e11a425a5582269407500fbf55845e2fa382b74e97e0b353b).
Medium touch capture remains exact; SDL touch and High orbit smoke pass.

Same-host uncapped 960×600 llvmpipe alternating ABBA/reverse, 60
warm-up and 240 measured frames per run:

| Mode | Mean loop ms | GPU mean ms |
|---|---:|---:|
| Legacy | 31.014 | 30.066 |
| Worn | 35.260 | 34.136 |
| Worn | 35.404 | 34.146 |
| Legacy | 34.551 | 33.501 |
| Worn | 37.071 | 35.876 |
| Legacy | 34.543 | 33.637 |
| Legacy | 32.244 | 31.225 |
| Worn | 29.838 | 28.769 |

First group suggests additional software cost; reverse group is
effectively tied. Retain the visible High improvement with an explicit
legacy option, not a performance claim. Static caster vertex counts
29,892/32,328, actor indices, grass traffic, route and gameplay state
are exact. Peak specialized terrain vertices 3,060→3,414, one draw
each; static high storage 56,508→57,048 vertices (30,240 additional
bytes at 56 bytes/vertex). Digests 574601944808059608 and
4680290600330545648 reflect only static submitted geometry. All 239/240
queries and 240/240 frames over 8.33 ms; physical hardware timing
still required.

### Grounded beveled roadside stones

The 32 original green, floating rectangular curb blocks are replaced
in High by individual weathered cut-stone pieces. Each retains the
original center, width and length envelope and stays at or below
the old .125 m top. Its five-corner cross section includes a genuine
road-facing sloped chamfer and a slightly battered outer face. The
ends are individually tapered/chipped, and the seeded top heights
and stone color are varied. The lower edge now meets the existing
flat ground at y=0 instead of hovering 2.5 cm above it. A closed
authoring mesh excludes its two buried bottom triangles from rendering
and shadow casters, just as the original open-bottom box omitted them.
No added texture, photo dependency, collision, traversable terrain,
or game-state changes. The existing CutStone material replaces the
unrealistic repeating masonry joints; no new rendering pass.
Use `--legacy-curbs` for the previous boxes and `--beveled-curbs`
for the High default; low/medium geometry is unchanged.

All 32 authored shells have closed, consistently oriented edge
pairs and bounded positions. The exact visible budget is 14
triangles per stone (448 vs 320), including 64 genuine chamfer
triangles, 31 distinct seeded top heights. Actual static geometry
comparison verifies 320 new ground-contact faces, all other
triangles, road surface and lower meshes exact. All faces remain
opaque and cast their existing static directional shadow; the
additional 128 visible/caster triangles are bounded and not
uploaded per frame. Strict UBSan stone-facing regression and
eight JS unit tests/isolated smoke pass. The 960×600 normal view
changes 10,386 pixels by more than three RGB levels, 9,665 by more
than five. A temporary low camera at (2.65, .90, -2.15) looking
toward the curb at (3.72, .085, -1) shows the actual stone facets
and elimination of false masonry seams; 44,755 pixels change by
more than three levels and 44,129 by more than five. This is QA
only, not a gameplay camera change.

Clean native Release CMake client and all 40 CTests pass (3.24 s).
Normal High GLES3, forced GLES2 and Release captures match
(af5ac2abb470c26a5f41eb51d9bf1472d3a65884e4afdf477099a84059936cbc).
The explicit legacy capture matches the prior main exactly
(eb32a8c053d2020951c7dc734e7df0ffe044f28df6ce33d37aa022a84489f098);
medium touch capture exact, SDL touch and High orbit pass.

Alternating same-host uncapped 960×600 Mesa llvmpipe bench, 60
warm-up and 240 measured frames per run:

| Mode | Mean loop ms | GPU query mean ms |
|---|---:|---:|
| Legacy | 32.266 | 31.182 |
| Beveled | 34.224 | 33.240 |
| Beveled | 33.439 | 32.523 |
| Legacy | 33.655 | 32.638 |
| Beveled | 32.005 | 31.112 |
| Legacy | 32.799 | 31.791 |
| Legacy | 31.716 | 30.826 |
| Beveled | 30.899 | 30.002 |

The first group is slightly slower, the second slightly faster,
effectively tied relative to software variation. High static scene
storage increases 57,048→57,432 vertices (+21,504 bytes), and
static high caster vertices 32,328→32,712; cached shadow restore
texels unchanged at 7,856,628. Both modes retain same terrain
specialization peak (3,414 vertices, one draw), same actor indices,
grass traffic and final state. Digests 4680290600330545648 and
1478813884987944404 account for the bounded curb geometry difference;
239/240 GPU queries each, all frames >8.33 ms. Do not claim a speedup
or physical 120 FPS qualification.

### Same-budget fine meadow blades

The near instanced grass template keeps the four original curved
core strips byte-field-for-field while reallocating the outer nine
triangles into three narrower lanceolate ribbons and three fine
upright/leant wisps. Ten original leaves instead of seven, still
exactly 21 triangles/63 vertices with the same 28-byte BladeVertex,
32-byte instance, local bounds and wind model. The three old outer
tip positions and mid centers are retained; all low vertices and
lighting samples remain exact. The new ribbon and wisp normals
are attached to their geometry, no new texture, shader, draw,
per-instance buffer or gameplay change. Use `--legacy-meadow-blades`
for the previous High template, `--fine-meadow-blades` for the
default; `--legacy-tufts` also retains the old geometry.

Strict UBSan verifies unchanged core and low samples, deterministic
fine mesh, exact old outer tips/mid centers, narrower widths, unit
normals, positive triangle areas and conservative instance/wind
bounds across all 11,035 existing tufts. Actual GPU readback of both
templates into the same instanced shader, camera and colors across
four angles and two wind phases measures 6,871→6,179 occupied pixels
(89.9% coverage retained, 1,558 mask differences, 368 common color
differences); no triangle count or new draws. The ordinary view
changes 7,590 pixels by more than three RGB levels, 7,304 by more
than five. Temporary close camera at (3.8, .70, -2.2) toward
(5.55, .21, -.9) shows thin secondary leaves between broader core
strips (37,517 pixels >3, 35,171 >5); this is QA, not a modified
gameplay camera. The result is still stylized foliage, not
photorealistic grass. Eight JS unit tests and isolated smoke pass.

Clean native Release client and all 40 CTests pass (2.45 s).
Normal High GLES3, forced GLES2 and Release screenshots match
(30972bc905e696106c4bee7929275dfcc0ef0e73554a25a5086cf0264feb4c1f);
explicit legacy is byte-identical to prior main
(af5ac2abb470c26a5f41eb51d9bf1472d3a65884e4afdf477099a84059936cbc).
Medium touch is byte-identical; SDL touch and High orbit smoke pass.

Alternating same-host uncapped 960×600 Mesa llvmpipe, 60 warm-up
and 240 measured frames each:

| Mode | Mean loop ms | GPU query mean ms |
|---|---:|---:|
| Legacy | 36.265 | 35.354 |
| Fine | 38.297 | 37.274 |
| Fine | 35.134 | 33.782 |
| Legacy | 38.314 | 37.336 |
| Fine | 37.071 | 35.559 |
| Legacy | 33.332 | 32.225 |
| Legacy | 33.856 | 32.742 |
| Fine | 33.433 | 32.490 |

First group slightly favorable, reverse group slightly unfavorable;
aggregate difference small relative to noisy software runs. Same
submitted-count digest 1478813884987944404, 2,460 peak grass
instances, 22,777 peak grass triangles, two peak grass draws,
9,918,048 total instance upload bytes, static/actor counts and route.
All runs have 239/240 GPU queries; all measured frames >8.33ms.
No demonstrated overall speedup or physical 120 FPS proof.

### Conservative empty-shadow-cell rejection for High terrain

A fresh selected-static-pass probe on the preceding main, uncapped
960×600 software GLES with 40 warm-up/120 measured frames, found
baseline static intervals 30.212 and 30.908 ms (loop 35.812 and
37.161 ms). Disabling shadows as a diagnostic gave static 8.322 ms
(loop 27.873 ms); no-gravel-photo 29.786/36.017 ms, no-meadow-photo
26.762/32.422 ms, and removing scanned rock templates 33.099/38.602
ms with changed geometry. The selected-pass driver intervals are
not exclusive GPU work, but suggest testing the shadow sampling
path while preserving the rendered shadow. None of those visual
ablations is a proposed default.

The specialized terrain draw can now use a static 64×64 conservative
light-space occupancy mask, made once from each existing high
caster stream. Each input triangle's projected bounding box is
inflated by five texels of the smallest supported 512×512 shadow
map, including raster rounding and the full four-tap sample
footprint. Marking a cell means nothing about its actual shadow
depth; unmarked means all its possible static samples are clear.
The previous rendered dynamic actors are independently bounded
by the existing guarded light rect, reusing partial-restore
provenance when available rather than the latest camera mesh.
If and only if both tests are empty, the original comparisons
would all return fully lit, so the specialized shader skips them.
Occupied/dynamic cells retain the exact original four-tap receiver
bias, filtering and fade. Unknown or nonfinite geometry,
missing texture/unavailable precision, unusable rect or changed
caster key disables rejection; the full shader remains available.

The two immutable masks cost 32 KiB RGBA total; the rock-filtered
caster stream has 2,066 / 4,096 marked cells, the original high
stream 2,096 / 4,096. Their texture reuses existing unit 4 only
during the terrain-specific draw (wall relief restored thereafter).
No additional draw, frame upload, caster mesh, shadow resolution,
sampling change in occupied cells, gameplay or lower-tier changes.
This adds one cheap occupancy lookup on candidate terrain pixels;
whether it saves time depends on the covered view and GPU. Explicit
`--legacy-terrain-shadow` retains the prior specialization; toggle
with `--terrain-shadow-reject`.

The strict UBSan coverage regression checks 17,601 independently
projected triangle/tap neighborhoods including clipped boundaries
plus empty, malformed and nonfinite controls. The actual shader
readback compares 40 static-mask / dynamic-rect enabled renders
against the full real shadow map; zero mismatched channels. An
intentionally invalid empty-negative changes 16,539 channels,
confirming the test really exercises shadow rejection. Ordinary
High actual capture matches prior main (30972bc905e696106c4bee7929275dfcc0ef0e73554a25a5086cf0264feb4c1f).
Eight JS tests and isolated smoke pass.

Controlled same-host ABBA/reverse benchmark on the actual candidate,
selected static (40 warm-up / 120 frames, 119/120 queries each):

| Mode | Loop mean ms | Static interval mean ms |
|---|---:|---:|
| Legacy | 32.033 | 26.536 |
| Reject | 34.089 | 28.511 |
| Reject | 34.237 | 28.602 |
| Legacy | 41.047 | 33.372 |
| Reject | 29.911 | 25.174 |
| Legacy | 37.688 | 31.529 |
| Legacy | 31.037 | 25.858 |
| Reject | 33.469 | 28.353 |

Full-frame comparison (60 warm-up / 240 frames, 239/240 queries each):

| Mode | Loop mean ms | GPU query mean ms |
|---|---:|---:|
| Legacy | 38.576 | 37.482 |
| Reject | 34.056 | 33.041 |
| Reject | 33.592 | 32.558 |
| Legacy | 31.204 | 30.255 |
| Reject | 37.963 | 37.016 |
| Legacy | 30.856 | 29.855 |
| Legacy | 34.295 | 33.424 |
| Reject | 32.688 | 31.746 |

Selected intervals favor the candidate on the mean, while the full
frame groups disagree and aggregate full-frame timing is slightly
slower. Host variation is substantial. **Retain as an opt-in
experiment**, not a default optimization or speedup claim. Default
continues to use the previous terrain shader with no coverage
allocation, texture binding or comparison branch. The optional
path is available for representative physical-GPU evaluation.
Same route and count digests 9827822887549885489 (120-frame) and
1478813884987944404 (240-frame); all frames >8.33ms. Legacy, full
candidate, forced GLES2, Release and ordinary orbit capture are
byte-identical to prior main. Both original/scanned caster variants
are tested: combined no-scanned-rock and no-static-cache fallback
A/B is byte-identical (3088196c6ff53cf5402cf139a03f8dffba7a9e584aa7261bc845596988b76223).
Medium touch unchanged; low, disabled shadows and unsupported
precision paths do not enable rejection.

After switching the experiment to opt-in, a clean Release client
rebuild and all 40 CTests pass (2.57 s). Both the actual default
(with no occupancy allocation) and the explicit enabled capture
match 30972bc905e696106c4bee7929275dfcc0ef0e73554a25a5086cf0264feb4c1f.
The enabled path again reports 40 exact comparisons and the
16,539-channel negative control; strict final compilation passes.

### Analytical meadow tangent frame

The original High meadow relief transformed its photo-normal XY into
a tangent frame by normalizing two basis vectors for every affected
fragment. For a unit geometric normal n, the projected world X axis
is proportional to (ny²+nz², -nx·ny, -nx·nz) and its cross direction
to (0, -nz, ny); both share length sqrt(ny²+nz²). The meadow branch
already requires ny>.15, so this is numerically well-conditioned.
Reuse one reciprocal square root and normalize the final perturbed
normal as before. The same branchless formula reduces exactly to the
original world X/Z axes for an upward flat surface. The existing
normal-map value, relief fade, verge, shadow sample/receiver, direct
gate, ambient, albedo, roughness and all geometry remain. Only the
specialized High terrain shader with high fragment precision uses the
candidate. Low precision and the original general shader retain the
legacy formula; `--legacy-meadow-frame` selects it explicitly and
`--analytic-meadow-frame` selects the new branchless formula.
No new sampler, data, texture, draw or frame upload.

Strict UBSan compares 12,800 independently computed original and
analytical unit normals on flat/gentle/near-limit slopes and
representative signed texture values: max vector error 8.28054e-7.
Extended actual GLSL terrain-specialized/general readback covers 64
cases, adding five near-axis / near-threshold slopes and an almost-flat
case: 54 of 1,048,576 channels differ by one level, zero differences
above one. Ordinary 960×600 actual capture differs from prior main
by one RGB channel of one pixel, maximum one level. Eight JS tests
and isolated smoke pass.

The first candidate used a separate exactly-flat conditional. Two
ABBA/reverse groups on the same uncapped 960×600 Mesa host showed
mixed but aggregate slower timings: mean selected-static loop /
interval 36.539/30.433 ms original versus 39.225/32.763 ms with
the branch (eight 120-frame runs, 40 warm-up); full 240-frame
loop/query averages 33.688/32.661 versus 34.864/33.674 ms
(eight runs, 60 warm-up). Reject that branch rather than retaining
an unproven optimization.

The branchless analytical candidate removes the exact-flat
conditional, retains the same readback bounds and actual capture,
and gives the following ABBA observations:

| Mode | Selected-static loop ms | Selected static interval ms |
|---|---:|---:|
| Legacy | 34.198 | 27.597 |
| Analytical | 31.731 | 26.171 |
| Analytical | 38.268 | 31.282 |
| Legacy | 44.071 | 37.223 |

| Mode | Full loop ms | GPU query mean ms |
|---|---:|---:|
| Legacy | 34.882 | 33.994 |
| Analytical | 32.210 | 31.398 |
| Analytical | 32.231 | 31.103 |
| Legacy | 32.759 | 31.627 |

Both selected and full pairs favor the branchless form, with the
first full pair ~7.7% and second ~1.6% lower loop means; aggregate
full loop 33.821→32.221 ms (~4.7%). Selected pass intervals and
host jitter are not exclusive costs or hardware guarantees.
Same submitted count digests and route in each series; all
119/120 and 239/240 query coverage, all measured frames >8.33 ms.
Retain branchless on High with the legacy switch. This is a
software-host measurement only, no physical 120 FPS claim.

The final branchless source repeats the strict UBSan checks with the
same maximum error. Clean Release rebuild: SDL client and all 40
CTests pass (1.96 s). Actual GLES3/forced GLES2 candidate capture
d7688a647e86f77027c14aceecb01913feb24425253c94f8b76da86f9236d239
(max one channel level at one pixel vs prior); orbit differs by
one RGB level at one pixel. With the prior opt-in terrain shadow
reject enabled, the same candidate image is retained, now with
64 actual static/dynamic coverage A/B checks, zero mismatches and
19,323 deliberate-negative changed channels. Lower touch and SDL
touch remain unchanged.

The branchless ABBA series uses one strict O2 executable for both
flags (the rejected conditional series used the Release executable).
Final Release default capture matches the branchless O2/GLES2
capture; explicit legacy is byte-identical to prior main
30972bc905e696106c4bee7929275dfcc0ef0e73554a25a5086cf0264feb4c1f.

### Adaptive contiguous static range refinement

Retain the original 16 m centroid cells and exact vertex byte/order
stream. When constructing the High GPU static buffer and each
rock/fern-filtered variant, recompute bounds from kept triangle
positions, removing stale extents of filtered-out geometry. Within
each original cell, consider contiguous child ranges using prefix
and suffix AABB unions and weighted half-surface area. A split is
accepted only with a 20% proxy-cost reduction, at least 24
triangles on both sides, a 64-triangle parent and a maximum depth
of three (at most eight leaves per original cell). No triangle is
relocated, no centroid-culling shortcut or separate VBO is used.
Range order is exact, child bounds include every position, and
existing adjacent-visible coalescing/multi-draw remains. Invalid
or incomplete units revert to their prior range. Only immutable
High camera ranges change, not low/medium, SDL, static shadow
casters, terrain/stone membership, vertex data, collision or
gameplay. Use `--legacy-static-ranges` for the original coarse
AABBs or `--refined-static-ranges` for the High candidate.

Strict UBSan checks contiguous split order, complete ranges,
conservative bounds, overlapping groups/no gratuitous split,
invalid/empty handling and recursion bound. Actual scene smoke
compares original/filtered vertex bytes and stone spans and
independently verifies per-triangle conservative visibility for
288 synthetic views (12 yaws, three positions, both landscape
and portrait, four static variants). Range counts original
324→406, fern-filtered 324→413, rock-filtered 324→361, both-filtered
324→359. In 278/288 views selected vertices decrease, total
3,840,762→2,835,891 (~26.2% reduction in this synthetic culling
workload, not frame-time speed). Every individual visible triangle
is retained; disabled culling merges to the same full stream.
Ordinary actual High capture is byte-identical to prior main
(d7688a647e86f77027c14aceecb01913feb24425253c94f8b76da86f9236d239).
Clean native Release client and all 40 CTests pass (3.66 s),
eight JS unit tests and isolated smoke pass.

Actual High GLES3, forced GLES2, clean Release, explicit legacy and
no-culling screenshots are byte-identical, as is the prior orbit
capture (00af0c4cf8c966803c0619adb2b886dceb407d1e1c2080384e6820608705ebe9).
Combined no-scanned-rock and no-photo-fern fallback A/B also
matches byte-for-byte
(1a0bf704c09eeea9f8f8335c47ad9be7ec5b0b9de6bbd3db05eae34532596f1d).
Medium touch capture is exact and SDL touch smoke passes.

The real 240-frame motion/combat route also materially reduces
submitted geometry: non-vegetation static vertex sum
2,354,778→1,928,463 (-18.1%); combined static/vegetation draw
spans 10,267→10,208 and actual API draws 885→860. Identical actor,
grass, forest, fern, rock and shadow-caster workloads, route and
game state. Submitted-count digests 1478813884987944404 and
18324052444151847631 reflect conservative range changes only.
No VBO or asset bytes are changed. Additional bounded metadata
is kept in the existing range arrays.

Uncapped same-host 960×600 llvmpipe ABBA/reverse, 60 warm-up
and 240 measured frames each (host unusually slow/variable):

| Mode | Mean loop ms | GPU query mean ms |
|---|---:|---:|
| Coarse | 63.762 | 60.932 |
| Refined | 62.082 | 59.094 |
| Refined | 48.245 | 46.042 |
| Coarse | 60.048 | 57.515 |
| Refined | 66.765 | 63.826 |
| Coarse | 46.124 | 44.020 |
| Coarse | 61.706 | 58.639 |
| Refined | 57.377 | 55.085 |

The first group favors refinement, the reverse group does not;
aggregate frame time is effectively tied relative to host
variation. Keep the conservative High refinement enabled for
the repeatable 18.1% reduction in static submissions and fewer
API draws, without claiming full-frame speedup. Every run has
239/240 GPU queries and all frames exceed 8.33 ms. This is a
software-host result, not physical 120 FPS qualification.

### Exact actor-world and stationary enemy mesh reuse

The GLES actor builder now retains the last complete camera and
optional fixed-caster streams and their bounds when **all**
mesh-relevant snapshot fields and generation options match exactly.
Camera yaw and meadow wind are not actor geometry inputs; camera/head
LOD selection still runs on every frame. Finite float comparison is
bitwise (including signed zero), not a positional tolerance, and the
key includes player life, position and pose, visible enemy identities,
positions, poses and max HP, camera/caster tier, asset identity and
all model switches. New solo sessions and the SDL path invalidate
the reuse state. No simulation or presentation interpolation is changed.

Even when the complete actor payload changes, an enemy whose exact
pose and tier are stable can reuse its previously tessellated chunk.
The cache is bounded to three enemy slots, two camera/caster geometry
tiers per slot. Only a second consecutive identical key promotes
a chunk, so a moving enemy does not copy a changing mesh into storage
on every frame. Reuse appends original vertices and rebases local
16-bit indices to the current actor order, preserving range bounds
when preceding enemies disappear and independently selected caster
tiers differ. This is CPU mesh reuse only: existing GPU uploads,
shadow updates, materials, LOD policy, and draw order are unchanged.
The legacy direct builder is available using
`--uncached-actor-world`; `--cached-actor-world` restores the default.

The headless `--actor-world-cache-smoke` test compares full vertex
bytes, indices and range bounds against direct generation for 651
cases, including exact camera/wind-only reuse, every mesh-relevant
field, signed zero, visibility, rebasing, option changes, mixed
camera/caster geometry, session resets and 480 actual interpolated
route samples. It verifies 67 whole-world hits and 880 boar chunk
hits; normal asset-backed smoke also checks both imported head tiers.
There are 41 passing clean Release CTests, eight JS unit tests
and the isolated JS smoke.

Actual High 240-frame GLES route: 288 of 568 enemy chunk requests
reuse cached geometry (50.7%), 280 build, only two promotions.
The entire actor world changes on each of these latest-tick draws
(240 builds, zero complete-payload reuses). Complete scene and light
index sums remain 5,441,880 each, submitted-count digest remains
18324052444151847631, and the final simulation state is identical.

Uncapped same-host 960×600 llvmpipe ABBA/reverse, 60 warm-up and
240 measured frames each:

| Mode | Mean loop ms | Mesh CPU mean ms | Mesh CPU p50 ms | GPU query mean ms |
|---|---:|---:|---:|---:|
| Direct | 39.641 | 2.338 | 0.294 | 38.587 |
| Cached | 36.355 | 2.173 | 0.198 | 35.205 |
| Cached | 36.878 | 1.976 | 0.203 | 35.499 |
| Direct | 37.842 | 1.927 | 0.241 | 36.720 |
| Cached | 35.592 | 2.245 | 0.188 | 34.597 |
| Direct | 34.725 | 2.634 | 0.258 | 33.722 |
| Direct | 36.218 | 2.223 | 0.295 | 35.170 |
| Cached | 45.844 | 1.405 | 0.219 | 44.538 |

Mesh CPU mean averages 2.281→1.950 ms (14.5% lower);
all four cached mesh p50 values are below all four direct p50
values (mean of run p50s 0.272→0.202 ms). Frame-loop timing is mixed,
with overall mean 37.107→38.667 ms and an unusually slow last GPU
run, so no whole-frame speedup is claimed. Enable for the repeatable
mesh-build reduction and consistent lower median mesh CPU cost,
not a universal FPS increase. Every run misses the 8.33 ms
full-frame target on this software driver; physical devices are
unverified.

Strict C++17 warnings-as-errors and UBSan headless regression pass.
Asset-backed smoke compares 655 complete mesh/range payloads with
67 whole-world and 890 enemy chunk reuses. Actual cache-on/off
normal High GLES3, forced GLES2 and previous-main screenshots
are byte-identical
(d7688a647e86f77027c14aceecb01913feb24425253c94f8b76da86f9236d239).
Orbit images are also identical
(00af0c4cf8c966803c0619adb2b886dceb407d1e1c2080384e6820608705ebe9);
experimental mixed actor LOD on/off cache matches
(35901e591df10565cc0d291be44b1a303c3d46f3f2aee24b8ab2340045b1b128).
Medium touch cache-on/off matches the prior image
(641941d8a02582a97b8e6df6ccd843909dd9f5bde7ee7ba778166314d8b4f378).
SDL renderer touch smoke passes unchanged.

### Player geometry chunk reuse and exact completed strike plateau

Extend the independent enemy chunk cache to the player. Two
least-recently-used slots hold the currently selected geometry
configurations (normally camera head and compact light head).
The complete key covers the position, heading, gait phase, stride,
life, immutable selected asset, detail tier and every model switch.
As with the boars, only a second matching request promotes a local
vertex/index chunk; subsequent requests append it with rebased
indices and exact complete bounds. The two configurations promote
independently. No additional draw, GPU upload, input, interpolation,
simulation state or shadow policy changes. `--uncached-player-chunks`
isolates the previous actor-world/boar-cache implementation;
`--cached-player-chunks` restores the player candidate. The master
`--uncached-actor-world` still disables all actor mesh reuse.

Player mesh comparisons have one **exact** visual equivalence
class: finite attack ages at or beyond the existing 0.36 second
strike duration. The legacy swing is literal zero and the
articulated sweep/ease reaches its clamped endpoint, so the
current geometry is identical after this boundary. No time or
pose quantization; any age below the boundary or invalid value
is not equated with the completed class. The stored pose and
simulation are never modified. The whole-world cache retains
its stricter key from the prior commit.

The regression independently generates 768 actual player meshes
for early-completed, next-representable, and later ages, across
High/Low, crafted/legacy, all eight arm/torso/gait flag sets,
four phases and representative stationary/partial/full strides.
Each completed age compares byte-for-byte to age 1; the
next-representable value below the boundary and NaN do not match.
The route regression forces enemy motion and visibility changes
while the player is stationary, including both independently
promoted head tiers, index rebasing and player-only disable/reset;
658 procedural and 662 asset-backed cases also cover the complete
interpolated route, with 175/322 player chunk reuses respectively.
Strict C++17, UBSan, all 41 clean Release CTests (2.18 s), eight JS
unit tests and isolated JS smoke pass.

An isolated instrumented CPU probe exercised the actual actor world
builder with the validated compact head, four repetitions of the 240
fixed-tick route at interpolation alpha .25 and .75 (1,920 samples
per run), warmed allocation, and both prior whole-world/boar caches
enabled. ABBA/reverse player-only timings (milliseconds, no GL calls):

| Mode | Mesh mean | Mesh p50 | Mesh p95 |
|---|---:|---:|---:|
| Previous | 0.135534 | 0.109844 | 0.245988 |
| Player chunks | 0.127836 | 0.105570 | 0.255563 |
| Player chunks | 0.127845 | 0.105510 | 0.241085 |
| Previous | 0.142008 | 0.112271 | 0.263593 |
| Player chunks | 0.128385 | 0.106214 | 0.254043 |
| Previous | 0.157815 | 0.109569 | 0.294456 |
| Previous | 0.241159 | 0.110284 | 0.594617 |
| Player chunks | 0.163079 | 0.106346 | 0.460837 |

Each cached run has 420 player chunk reuses, 1,500 builds and
eight promotions (21.875% fewer player tessellations). The average
run p50 is consistently lower; later runs have substantial host
variation in their means/tails. Additional allocated player mesh
capacity on the compact-head route is 170,528 bytes. This is
bounded to two slots; no unbounded pose history.

Actual GLES High 240-frame route, one latest-tick draw per
fixed tick: 188 player builds, 52 reuses and two promotions
(21.7% fewer player tessellations, versus 13 reuses in the
strict raw-age-only probe). The 280/288/2 boar build/reuse/
promotion counts, full world builds 240/0, camera/light index
sums 5,441,880/5,441,880, submitted-count digest
18324052444151847631 and final game state all match previous.

Uncapped same-host llvmpipe 960×600, 60 warm-up and 240 measured
frames, previous and player chunks ABBA/reverse:

| Mode | Mean loop ms | Mesh CPU mean ms | GPU query mean ms |
|---|---:|---:|---:|
| Previous | 42.142 | 1.271 | 40.668 |
| Player chunks | 38.217 | 1.639 | 36.848 |
| Player chunks | 38.675 | 1.937 | 37.317 |
| Previous | 30.996 | 2.497 | 29.947 |
| Player chunks | 35.624 | 2.107 | 34.496 |
| Previous | 35.069 | 1.922 | 33.940 |
| Previous | 30.390 | 2.326 | 29.540 |
| Player chunks | 31.896 | 2.748 | 30.976 |

Whole-frame and in-render mesh times are mixed; aggregate
loop 34.649→36.103 ms and mesh 2.004→2.108 ms, both worse
in this noisy software-driver sample. Keep the bounded
player CPU optimization enabled for the repeatable lower
tessellation count and isolated CPU p50 reduction
0.110492→0.105910 ms (4.15%), not a full-frame FPS gain.
Every frame misses 8.33 ms and all runs have 239/240 GPU
queries; no physical display or universal performance claim.

GLES3 cache-on/off and forced GLES2 normal High captures are
byte-identical to prior main
(d7688a647e86f77027c14aceecb01913feb24425253c94f8b76da86f9236d239).
Orbit (00af0c4cf8c966803c0619adb2b886dceb407d1e1c2080384e6820608705ebe9),
mixed actor LOD (35901e591df10565cc0d291be44b1a303c3d46f3f2aee24b8ab2340045b1b128)
and Medium touch (641941d8a02582a97b8e6df6ccd843909dd9f5bde7ee7ba778166314d8b4f378)
are also exact cache on/off; SDL touch smoke passes unchanged.

### Seamless meadow placement across computational patches

The original High instanced meadow left a .32 m inset on every
side of every patch, creating obvious straight .64 m-wide empty
corridors through the grass. Keep the exact 144 patch layout,
11,035 existing anchors, per-patch low/high counts, randomized
prefix ordering, yaw seeds, 32-byte instance layout and 4/21
triangle templates. Move the internal inset to .055 m and widen
the deterministic subcell jitter from .14–.86 to .035–.965.
Retain the .32 m outer insets at the road and field perimeters;
actual per-instance width and height still follow the existing
meadow ecology, and the woodland sky factor is sampled from the
same triangulated ground at the new root. All patch bounds are
recomputed from the moved anchors and the wind envelope. A separate
nominal LOD envelope preserves the original per-patch extent and
distance, rather than promoting whole patches because their
culling envelope grew. The legacy field uses the same original
box for both purposes. This adds one small bounds record per patch,
not per instance.

Only the optional High dense-instancing path uses this field.
No new geometry, texture, material, shader, dynamic data, static
caster or simulation/collision change. The low/medium and SDL
ground-cover paths and the natural-meadow-disabled fallback are
unchanged. Use `--legacy-meadow-anchors` to recover the exact
old root layout or `--seamless-meadow-anchors` for the new High
default.

The strict UBSan field regression compares deterministic instance
data and each low/high prefix with the old packing. All 11,035
roots relocate; among the internal seams' ±.20 m strips, roots
increase from zero to 1,603. All actual shared blade positions
(original, curved, and newer fine blades), including the wind
envelope, remain inside conservative recomputed patch bounds
and outside the reserved lane. No actual field-edge growth.
At 45 camera/preset combinations the unculled selected tier and
prefix spans are exactly the old ones; actual culling uses the new
conservative bounds. The initial trial that used the expanded culling
box for LOD unnecessarily raised the route peak from 22,777 to
32,679 grass triangles, so that candidate was rejected.
The non-natural legacy field matches exactly even when the new
option is requested.

A temporary controlled close camera over the meadow shows the
rectilinear empty corridors visibly broken up by the new root
placement. Final image and workload measurements below.

At the final nominal-LOD-matched close camera, comparison against
the same no-ground-cover control gives 107,293→109,038 pixels
differing by more than three RGB values. Within the cropped
meadow, inverse-projected ground-plane pixels within .15 m
of an internal patch seam are affected at 3,191→11,435 of
51,333 pixels; outside that strip 68,387→63,256 of 261,787.
The image has 178,303 pixels different from legacy placement.
These are screen-space grass/control differences, not true
projected blade area or new geometry count. The visible improvement
comes from redistributing the existing tufts. All 41 clean
final Release CTests pass (5.70 s); strict C++17, UBSan dense-grass
field regression, eight JS unit tests and isolated JS smoke pass.

Refine the actual culling envelope using extrema of the shared
original, curved, fine and low blade templates (including the
existing horizontal wind margin). The horizontal convex hull
is computed once, so each instance scans only hull vertices;
no per-frame work or buffer change. The independent nominal
LOD box remains the old radial box. Strict regression checks
every template vertex against the tight conservative box,
all 144 patches are narrower than the relocated radial
candidate, and within 45 synthetic camera/preset combinations
selected visible anchor sum is 74,857→74,489, with no increase
in any tested view. This preserves actual
visibility rather than culling the moved roots using the
under-sized old box.

Final actual High 240-frame route: nonvegetation static
vertices 1,928,463, static/vegetation spans/API draws
10,208/860 and actor camera/light indices 5,441,880 each
unchanged; all non-grass workloads and simulation route
remain identical. Grass peak instances 2,460→2,540, peak
triangles 22,777→26,174, still at most two grass API draws.
The old nominal box removes the first trial's gratuitous
tier promotion (peak 32,679). The tighter actual culling
box further narrows submissions from the nominal/radial
trial (peak 26,210 triangles, 10,139,872 uploaded bytes) to
the final 26,174 and 10,117,600 bytes, versus original
9,918,048 bytes. Upload/reuse draws 210/270→212/268.
Submitted-count digest 18324052444151847631→17363967459688416819
reflects the changed grass visibility only.

An independent headless replay of the identical warmed
240 fixed-tick camera route matched both GPU peaks exactly
and the final authoritative state. It counts total selected
anchors 507,581→515,071 (+1.48%) and total blade triangles
3,924,787→3,999,253 (+1.90%). This is the real bounded
workload cost of filling the visible corridors; the total
field and static per-instance/template budgets are unchanged.

Final uncapped same-host llvmpipe 960×600, 60 warm-up and
240 measured frames, ABBA/reverse on an unusually loaded
and variable host:

| Mode | Mean loop ms | GPU query mean ms |
|---|---:|---:|
| Legacy | 62.014 | 60.527 |
| Seamless | 53.314 | 51.829 |
| Seamless | 52.887 | 51.238 |
| Legacy | 63.970 | 61.663 |
| Seamless | 68.498 | 65.257 |
| Legacy | 56.163 | 54.344 |
| Legacy | 60.761 | 58.751 |
| Seamless | 78.367 | 75.748 |

The first group favors seamless placement; the reverse
does not. Overall loop mean 60.727→63.267 ms; performance
is mixed with a slower overall software sample. Keep the
High option enabled for the clearly improved root distribution
and limited additional scene workload without claiming an FPS
gain. Every run exceeds 8.33 ms; GPU queries 239/240.
Physical-device timing remains unverified.

Final actual Release High GLES3, forced GLES2 and disabled-culling
normal images are byte-identical
(478125bdd0c6883f6276adae040511c256d93811657f7497987239a14dc60cc3).
The orbit image with culling on/off is also exact
(c94b39c5dd01f4877f4847167c14fb56ad160a6d050301a7292f071d04e58a43).
The explicit legacy option matches previous main
(d7688a647e86f77027c14aceecb01913feb24425253c94f8b76da86f9236d239),
the no-dense fallback matches its prior on/off control
(08ef505cc9087fb7a434f436f3145d198fde317e1a70fd932881b19a59061747),
and Medium touch stays byte-identical to prior main
(641941d8a02582a97b8e6df6ccd843909dd9f5bde7ee7ba778166314d8b4f378).
SDL touch passes. The controlled QA image with the tight actual
bounds equals the earlier nominal/radial image byte-for-byte,
so the visual comparison and seam-coverage measurements remain
valid.

### Integrated fitted forearm vambraces

Replace each crafted High forearm's two intersecting tapered
leather/metal profiles (60 triangles each) with an original
closed 112-triangle shell. Seven shaped octagonal rings, two
end caps, a shallow raised outer spine, rolled edge silhouette
and narrowed wrist cuffs wrap the forearm in one contiguous
surface. The broad metal section covers six of eight perimeter
sectors across the central four bands; the inner opening and
end cuffs remain visible leather. The material pieces share
exact seam positions and normals (the one full perimeter UV
wrap is intentional), not coplanar overlay surfaces. Color
variation is intrinsic material tint; existing forged-steel
and tanned-leather material lighting/normal maps are reused.

The only pose transform is the actual elbow-to-wrist frame,
mirrored for the opposite arm and longitudinally scaled to
its existing reference length. Legacy swing, elbow/wrist
positions, glove/sword grip, gameplay, shadow policy and
animation state remain untouched. The `--legacy-vambraces`
option restores the old two profiles and `--fitted-vambraces`
selects the new High default. Low/Medium or non-crafted player
models remain unchanged. Both exact world and player chunk
cache keys include the new option, including alternate caster
geometry. The SDL path uses the same original sculpt.

Strict regression proves each mirrored local surface is closed
(two faces per unique position edge, Euler characteristic two),
nondegenerate with outward unit normals, and 52 matching material
seam vertex pairs. Sixteen High crafted walk/strike poses across
both articulated and legacy arm rigs retain the exact untouched
triangle streams, stable indices, and SDL/indexed vertex positions.
The other 48 preset/legacy cases are exact. The procedural player
mesh uses 2,494→2,448 vertices, 16 fewer triangles in total, with
no added material sampler or draw. Headless UBSan regression,
768 exact completed-strike plateau cases, 661 complete cached
world/range comparisons, and all 41 clean Release CTests (3.33 s)
pass. Eight JS unit tests and isolated JS smoke pass.

The controlled close camera confirms the result reads as a
broad, angular fitted arm guard with an underlying leather cuff
rather than a bulbous ring. A half-shell trial left the far
arm almost bare, so the final broader wrap retains the visible
metal coverage at modestly greater seam duplication (still
46 fewer player vertices than legacy). 4,643 RGB pixels differ
by more than three values in the full close comparison, with
the change confined to the forearms and their lighting geometry.

Actual High 240-frame route: camera/light index sum
5,441,880→5,430,360 each (-11,520 indices, 16 triangles per
frame). Exact boar and whole-world cache counts, 188/52/2
player chunk builds/reuses/promotions, actor LOD, static,
grass/forest/fern/rock workloads and final simulation state.
Retained compact-player cache capacity 170,528→167,952 bytes.
Submitted count digest 17363967459688416819→15119168481949482003
reflects the actor mesh change.

Uncapped same-host 960×600 llvmpipe ABBA/reverse, 60 warm-up
and 240 measured frames per run:

| Mode | Mean loop ms | Mesh CPU mean ms | GPU query mean ms |
|---|---:|---:|---:|
| Legacy | 39.846 | 1.775 | 38.692 |
| Fitted | 47.812 | 1.563 | 46.331 |
| Fitted | 37.626 | 2.026 | 36.343 |
| Legacy | 38.561 | 2.261 | 37.477 |
| Fitted | 42.182 | 1.957 | 41.004 |
| Legacy | 34.398 | 2.317 | 33.171 |
| Legacy | 40.754 | 1.779 | 39.309 |
| Fitted | 45.569 | 1.428 | 43.992 |

Recorded mesh CPU mean averages 2.033→1.744 ms (-14.2%),
but medians are nearly tied and overall loop mean
38.390→43.297 ms is worse in the variable software sample.
Keep the fitted original model for improved silhouette and
objectively smaller actor topology and cached mesh; no
claim of a whole-frame speedup. All frames exceed the
8.33 ms target and every run has 239/240 GPU queries.
Physical-device performance remains unverified.

Final actual High Release/GLES3, forced GLES2 and master
actor-cache-disabled captures are byte-identical
(c5ae9847be5f12b990e54fd39396b450dd8ea483d6561e368c2fd1e2209a3f42).
Explicit legacy is byte-identical to prior main
(478125bdd0c6883f6276adae040511c256d93811657f7497987239a14dc60cc3).
New orbit SHA 99a12dbc670d8a6c8c147e05b44567477ed044c8367b18b838964e306cc4975c;
legacy orbit exact previous c94b39c5dd01f4877f4847167c14fb56ad160a6d050301a7292f071d04e58a43.
Mixed independent actor LOD/cache-on/off matches byte-for-byte
(8fd49701ab0aeb29093662de8d4c7ac576ad7f6fc76852aa9213e8de4bfc602b).
Medium touch on/off is exactly prior main
(641941d8a02582a97b8e6df6ccd843909dd9f5bde7ee7ba778166314d8b4f378).
Actual SDL High normal and legacy both render successfully,
with distinct images demonstrating the feature in the software
path (8ed1a54c078e41f644ba3ef022b41a3601042dc028bcb18a1520b0bf185932f9
and dbd18f3ca7fef92ea7f1c7314dbfa206194036165743b3d9ff87c38f70543cca).
SDL touch passes. Asset-backed regression checks 665 complete
mesh/range payloads and both independent imported-head tiers.

### Original outer watershed silhouette

The existing 288 m wide scenic backdrop now has four oblique,
tapered ridge bands with asymmetrical flanks, curved spines and
weathered saddle variation. These are original non-playable art,
not a change to the canonical floor registry or to the 48×48 m
playable square. The previous height function stays exact within
60 m of the origin; a smooth envelope blends into the outer bands
over the next 35 m. The stitched 2,088 triangle mesh and its 1,104
unique grid samples are unchanged. The same common height and
triangulated-ground queries still feed both quality tiers, fallback
rendering, vegetation roots, scattered terrain props and distant
forest placement. No new per-frame geometry generation or shader
stage is introduced.

The strict UBSan landscape test verifies 608 exactly preserved
near-field heights, 315 outer samples displaced by more than 2 m,
peak 27.99→42.22 m, shared edges, continuous ring and envelope joins,
unit normals, actual triangle interpolation and deterministic sky
and material samples. The valley sky factor now averages 189.22
of 255 (minimum 119); the regression retains a minimum mean of
185 to allow that intentional visual change. The distant forest
tests still verify deterministic roots on the exact triangulated
surface and conservative transformed bounds across both tree types.
All 41 Release CTests (3.39 s), eight JS unit tests and isolated JS
smoke pass.

Actual controlled 960×600 normal and orbit captures increase the
distant ridge silhouette without altering the foreground: 28,152
and 51,202 pixels respectively differ by more than three RGB
values, and neither image changes that threshold in its lower
300 rows. The new normal GLES3 and forced GLES2 images agree
byte-for-byte; the orbit agrees with culling disabled. This is a
measured visual change within the existing scenic footprint, not
a new traversable region or a claim of physical 120 FPS.

Actual identical 240-frame route, software GLES offscreen:
static submitted vertex sum 1,928,463→1,921,422 (-0.37%);
static spans/API draws 10,208/860→10,838/860. Distant forest
peak instances 57→52, peak triangles 1,212→1,394, peak API
draws remain four, total instance bytes 56,184→38,376, peak
impostors 53→49. Near actor, grass, fern, rock, canopy,
shadow workloads and final simulation state match exactly.
Submitted count digest 15119168481949482003→16734382550157456304.
Normal GLES3/ES2 and uncull orbit captures pass, as do
GPU and software SDL touch smoke.

Uncapped 960×600 llvmpipe, 60 warm-up/240 measured frames,
ABBA and reverse:

| Mode | Mean loop ms | Mesh CPU mean ms | GPU query mean ms |
|---|---:|---:|---:|
| Old hills | 37.011 | 1.890 | 36.073 |
| Watershed | 37.640 | 1.860 | 36.472 |
| Watershed | 34.750 | 2.208 | 33.345 |
| Old hills | 50.967 | 1.154 | 49.528 |
| Watershed | 35.878 | 2.055 | 34.880 |
| Old hills | 34.488 | 1.935 | 33.491 |
| Old hills | 35.428 | 1.952 | 34.292 |
| Watershed | 39.199 | 1.964 | 38.034 |

Mean across runs trends 39.474→36.867 ms but median of run
means 36.219→36.759 ms and reverse order are unfavorable;
the old run with 50.967 ms is a noisy outlier. Mesh mean
1.733→2.022 ms is worse. Keep the ridge for improved original
scenic silhouette, unchanged mesh size, lower static vertex sum
and unchanged API draw count, **not** for a claimed whole-frame
speedup. All samples exceed 8.33 ms, with 239/240 GPU query
coverage, and real-device cadence is still unverified.

An isolated static-build run with horizon shading and the existing
sample cache measured old 27.38/42.18 ms versus new 46.15/49.69 ms
per build. The additional height evaluations therefore have a
modest one-time startup cost in this host measurement; the cache
still evaluates 1,104 unique samples instead of 6,264 per build.

### Original upper-watershed mineral strata

High-tier distant hillside color now includes an original, obliquely
layered bedrock palette. Slope and altitude expose warm weathered
stone, while concave folds retain more of the existing vegetation
color. A shared, continuous bent stratigraphic coordinate
creates broad mineral bands without an independent height checkerboard.
The exposure blends smoothly from the previous exact material at 60 m
square radius; the existing 48 m playable field, geometry, placement,
normal, material identifiers, sky alpha, GPU shaders and lighting are
unchanged. This is a static vertex-color refinement, not an added image,
texture lookup, pass, draw, vertex, or new source-derived location.
One shared curvature evaluation is reused for both color treatments.

Strict native landscape regression reports 608 exact near colors and
269 changed upper-watershed samples (maximum 61 levels, mean absolute
14.40 levels across changed sample channels). Existing topology (2,088
triangles), sky occlusion, shared caches, stitched boundaries and root
height tests pass; the new fade is checked immediately outside 60 m.
At 960×600 actual High normal/orbit captures, 5,504/14,821 pixels
change by more than three 8-bit levels (21,422/43,137 nonzero changes);
max RGB delta 14/18, limited to the upper 125/140 rows. The foreground
is byte-identical. The effect is subtle through existing atmospheric
haze but gives distant slopes warmer/cooler mineral variation.

Uncapped software GLES3, 30 warm-up/120 measured fixed-route frames:

| Mode | Loop mean ms | Loop p50 ms | Loop p95 ms | GPU query mean ms |
|---|---:|---:|---:|---:|
| Prior | 78.106 | 63.602 | 195.609 | 75.288 |
| Strata | 84.893 | 80.858 | 123.566 | 83.245 |
| Strata | 67.127 | 60.502 | 109.514 | 65.366 |
| Prior | 91.599 | 85.811 | 164.997 | 89.337 |

All actual submitted-count digests are exactly 726002799754149487:
1,103,115 static vertices and 6,031 spans/480 API draws, identical
actor, vegetation, rock, fern, shadow and route workloads. Final route
x=0.000 z=4.300 yaw=0.733 defeated=1 in every run. Timing is noisy
on the shared software host; retain the visual improvement, not a
claimed frame-speed gain. All 120 frames per run exceed 8.33 ms;
119/120 GPU query coverage, no physical-display result. No gameplay
or canon registry expansion.

CMake was unavailable on this host. All 36 native unit/asset cases were
compiled directly with strict C++17/UBSan and passed with the configured
asset arguments (including `--compact` for the compact head). The two
client head-asset copies compare exactly, and the three direct client
entry-point regressions (actor mesh benchmark, actor cache and input
edges) pass. Eight JS unit tests and isolated JS smoke pass as well.
The actual forced GLES2 and GLES3 High images are byte-identical;
Medium touch captures also match the preceding build byte-for-byte.
The software SDL touch path passed.
Cached high terrain creation with horizon shading measured 42.43/36.00
ms before versus 61.00/47.12 ms after (12 builds per run, host also
running QA). This is startup-only work with the same 1,104 cached
samples, not a reliable startup speedup; it does not execute per frame.
The `--legacy-hill-palette` High capture also matches prior main
byte-for-byte (`2ce9cf1653f1a4463aa38fe89856134a80d608ed2eae27b2885ad4180f44ca55`).

### Original padded under-jacket and rolled neckline

The High crafted character now wears an original fitted woven
under-jacket with a folded, asymmetric raised fabric collar, replacing
the solid capped torso profile. Six ten-sector rings join in one
surface; the front of the neckline sits lower than the back, and the
last inward ring forms a real open hem. The underlying garment follows
the existing upper-body rig while the head keeps its attached
counter-rotation. It has separate living and fallen tints, matching UV
seams and shared normals. The lower body, armor, weapons, head asset,
gait, collision and combat mechanics are not changed. Lower detail and
the non-crafted player continue through the prior exact profile path.

The original seven-ring profile submitted 77 vertices and 100 faces;
the padded mesh uses 66 vertices and the same 100 faces. Both life
variants are cached once; no added render pass, texture or shader.
Mesh validation checks exact UV seam, matching geometry in both life
states, bounded aperture and inward rolled lip, finite unit normals
and positively wound nondegenerate faces. The existing actual client
pose-grid, rig, CPU/index parity, imported-head and cache checks pass.
At 960×600 High the normal gameplay frame changes 85 pixels (81
above three RGB levels), localized to the 14×11-pixel upper garment
and neck. The raised woven collar is visible in the capture, not a
new player silhouette or a new source-derived costume. At this
ordinary distance the change is necessarily small; it is not a
major visual-fidelity milestone.

The actual High GLES3 and forced GLES2 captures agree byte-for-byte
(`f1105fc3591036da0ac1349e72aac0271b8f82e81847c30762f100205fb8a525`).
Medium touch remains byte-identical to prior main
(`1388b28032e3559448c2fe9c637528e7eb690da4681a36d04e6f14f0e438f4f7`).
Software SDL touch passed. The strict C++17 client was rebuilt; 36
unchanged native test/asset cases from the previously UBSan-compiled
parent were rerun, two asset-copy comparisons passed, and all three
direct client regressions (mesh benchmark, actor cache, input edges)
passed. Eight JS unit tests and isolated JS smoke passed. No CTest
claim is made on this host.

Paired offscreen Mesa llvmpipe GLES3 960×600 route, 30 warm-up and
120 measured frames, uncapped and VSync disabled:

| Mode | Loop mean ms | Loop p50 ms | Loop p95 ms | GPU mean ms |
|---|---:|---:|---:|---:|
| Prior | 62.847 | 53.669 | 140.474 | 61.922 |
| Jacket | 69.833 | 62.275 | 118.757 | 68.750 |
| Jacket | 87.234 | 79.226 | 146.868 | 85.107 |
| Prior | 87.656 | 81.846 | 135.684 | 86.549 |
| Jacket | 67.309 | 56.947 | 120.929 | 65.998 |
| Prior | 90.170 | 85.810 | 141.327 | 89.216 |
| Prior | 82.241 | 70.518 | 155.137 | 80.744 |
| Jacket | 91.857 | 88.567 | 136.471 | 90.737 |

Each run has the same submitted-count digest 726002799754149487,
camera/light index sums 2,952,120/2,952,120, 1,103,115 static
vertices, 6,031 spans and 480 API draws, route x=0.000 z=4.300
yaw=0.733 defeated=1, and 119/120 GPU query coverage. Retained
player-chunk mesh capacity decreases from 167,952 to 167,336 bytes.
Whole-loop means vary substantially even between identical builds;
the mixed comparisons do not establish a reliable speed change.
All samples exceed 8.33 ms, and no physical GPU or display timing
is claimed.

### Original woodland root-contact terrain

The coarse flat meadow grid sampled tree-containing cells only at
their distant corners. This flattened the existing sky-occlusion
field around real trunk bases. The optional High contact path refines only eleven cells
containing the existing nearby tree anchors. Each uses its four
unchanged boundary corners, four inner-ring samples and the actual
root coordinate. Twelve positively wound triangles replace the
two old faces per cell. The surrounding mesh, field boundary, road,
height, tree placement, collision and simulation stay exact.
Muted brown soil/litter colors blend into the existing meadow
palette at the ring and root. The existing quantized sky alpha is
sampled on the new surface rather than adding a new shadow texture.
All 11,035 dense tuft anchors, sizes, colors and LOD prefixes are
unchanged; only the shared ambient alpha changes in refined cells.
The same triangle barycentric interpolation is used when packing
tuft alpha, so grass and ground retain their contact alignment.
The coarse field remains the default after the measured performance
comparison below. `--woodland-contact` enables the refinement,
`--legacy-woodland-contact` explicitly disables it, and
`--legacy-woodland-sky` still disables the broader sky field.

The native unit test verifies 11 root coordinates, full old cell
areas, positive winding, independent triangle centroid interpolation,
and exact shared edge samples (within quantization). Anchor sky
reductions total 516 byte levels compared with the coarse field.
1,081 existing inset-layout and 1,085 default seamless-layout tuft
alphas change, with all other instance attributes exact; on the
inset layout, 9,949 samples outside the refined cells are exact.
The real static-mesh smoke verifies 22 -> 132 local triangles,
all other terrain/road/caster geometry exact, and lower/disabled
paths identical. No new texture, per-frame sampling, passes, or
grass geometry. Startup uses the existing cached coarse grid and
eleven cached root patches.

The actual 960×600 High gameplay normal/orbit samples differ from
legacy in 2,707/6,849 pixels (1,337/4,193 above three color levels).
A temporary fixed-camera root closeup showed a more continuous
litter/ambient contact around the trunk, with 123,390 pixels changed
(61,516 above three levels). The QA camera was not shipped; its
fixed view does not meet the moving-camera gameplay smoke
assertions, so those close captures are visual comparisons only.
The unmodified shipping camera passed normal, orbit, legacy, forced
GLES2, Medium touch and SDL software touch smoke. GLES3/GLES2 High
captures agree exactly (`4ad1b646141211e9b3ae5b2785b669cff4084b5fbd25ca3e49d4e4d74ec9eb5d`);
legacy contact matches previous main
(`f1105fc3591036da0ac1349e72aac0271b8f82e81847c30762f100205fb8a525`),
and Medium touch is also byte-exact to previous main.
The strict C++17 client and revised UBSan dense-grass test pass;
35 unchanged prior native unit/asset cases reran successfully,
two copied asset comparisons and three direct client regressions
passed. Eight JavaScript tests and isolated JS smoke pass.

Paired offscreen Mesa llvmpipe GLES3 960×600 fixed-route measurements,
30 warm-up and 120 measured frames, uncapped with VSync off:

| Mode | Loop mean ms | Loop p50 ms | Loop p95 ms | GPU mean ms |
|---|---:|---:|---:|---:|
| Coarse | 70.535 | 62.969 | 117.127 | 69.060 |
| Contact | 84.944 | 70.579 | 165.485 | 83.186 |
| Contact | 59.918 | 39.861 | 133.459 | 58.211 |
| Coarse | 54.037 | 44.957 | 94.875 | 53.091 |
| Contact | 69.785 | 64.400 | 121.968 | 68.587 |
| Coarse | 57.175 | 54.640 | 88.599 | 56.288 |
| Coarse | 61.064 | 54.588 | 102.190 | 60.042 |
| Contact | 56.526 | 53.717 | 78.464 | 55.687 |

Static submitted vertices rise from 1,103,115 to 1,121,616
(+1.68%), spans/API draws from 6,031/480 to 6,033/480; terrain
specialization peak vertices 3,384 -> 3,624. All actor index
counts, grass geometry/instance/upload counts, shadow/caster
workloads, and route final x=0.000 z=4.300 yaw=0.733 defeated=1
are identical. Submitted digest 726002799754149487 ->
370536949403650976. Timing is noisy, but compared across both
orders, the contact route averages 67.793 vs 60.703 ms and
three of four neighboring comparisons are slower; keep the
quality path opt-in pending further optimization and real-device
validation. All frames exceed 8.33 ms; coverage 119/120 queries,
no physical-device performance claim.

### Continuous four-tap directional shadow filtering

The previous High filter averaged four nearest-depth taps at fixed
offsets. As a receiver moved across the map, visibility changed
in discrete quarter steps, producing conspicuous rectangular shade
bands in close woodland views. The weighted variant chooses the
four surrounding **texel centers**, corrects the receiver depth at
the actual sample offset, then bilinearly interpolates the four
binary visibility comparisons. It does not interpolate encoded
depth. The receiver-plane gradient is evaluated once at the first
center and incremented for its neighbors. Opaque world/terrain,
actor, stone and grass use the same helper; the existing rock
comparison uses it with a zero gradient and its original bias.
Alpha-tested leaf cards retain their prior single tap.
All existing shadow map dimensions, caster geometry, static
cache, partial restore, lighting bounds, texture formats and
sampling count remain unchanged. High fragment precision is
required for reliable texel addressing; devices without it keep
the original filter, as do lower quality tiers. The new support
fits inside the existing conservative terrain coverage bounds.
`--legacy-shadow-filter` selects the original default, and
`--bilinear-shadow` enables the optional weighted comparison.

A dedicated actual GLES readback evaluates the shared helper
against a CPU reference on 12,288 samples of known 8×8 packed
depths, including two nonzero receiver gradients and edges with
clamped sampling. Definite comparisons match exactly. In 96
pixels a tap lay within 0.00025 depth units of its receiver;
the existing sampler precision can move the quantized threshold
within that interval (18 pixels initially differed from an
unqualified high-precision reference). The GPU results were
inside their independently computed weighted minimum/maximum
interval in every case, with no invalid samples. 11,027 pixels
had fractional visibility, 900 fully dark and 361 fully lit.
An existing no-highp fallback is explicitly exercised by the
test shader if that precision is unavailable; here both actual
GLES3 and forced GLES2 exposed highp. Directional shadow,
static/dynamic reuse and partial-restore readbacks passed;
the optional conservative coverage path passes 64 exact
static/dynamic comparisons and an exact gameplay image.

Normal and orbit gameplay captures change 12,669/7,165 pixels
(8,550/4,803 over three RGB levels), primarily around shade
boundaries. A temporary fixed-camera root view changes 20,300
pixels (15,880 over three levels); the previously rectangular
ground-shadow highlight bands become continuous transitions,
with no added depth-map resolution or extra samples. The
temporary camera cannot satisfy gameplay-camera smoke and is
not shipped. Actual moving-camera normal/orbit, legacy,
forced GLES2, Medium touch and SDL software touch passed.
The weighted GLES3/GLES2 normal output is byte-identical
(`12a5cdb70e9c7f394a3e0d4bc0bed2e07f018988089a93b9a197471f752f1930`).
The legacy normal image exactly matches parent main
(`f1105fc3591036da0ac1349e72aac0271b8f82e81847c30762f100205fb8a525`);
Medium touch is also exact
(`1388b28032e3559448c2fe9c637528e7eb690da4681a36d04e6f14f0e438f4f7`).
The strict C++17 client was rebuilt; 36 unchanged prior
UBSan native unit/asset cases reran, two asset copies and
three direct client regression cases passed. JavaScript
eight unit tests and isolated smoke also passed.

The actual uncapped 960×600 software GLES3 route (30 warm-up and
120 measured frames per run, VSync off) compared both orders:

| Filter | Loop mean ms | Loop p50 ms | Loop p95 ms | GPU mean ms |
|---|---:|---:|---:|---:|
| Original | 44.614 | 40.713 | 68.755 | 43.961 |
| Weighted | 45.825 | 37.167 | 86.626 | 44.710 |
| Weighted | 45.336 | 42.004 | 58.277 | 44.677 |
| Original | 57.818 | 53.251 | 94.465 | 57.143 |
| Weighted | 64.005 | 59.094 | 100.769 | 62.121 |
| Original | 42.767 | 39.675 | 71.536 | 42.233 |
| Original | 40.314 | 37.470 | 54.374 | 39.930 |
| Weighted | 58.516 | 56.926 | 82.047 | 56.854 |

All submitted workload digests remain 726002799754149487; static
vertices 1,103,115, spans/API draws 6,031/480, actor camera/light
indices 2,952,120/2,952,120, grass, forest, caster and route counts
unchanged. Final route x=0.000 z=4.300 yaw=0.733 defeated=1 in every
run; 119/120 GPU queries. Despite identical sample counts, whole
software loop averages are 46.378 vs 53.421 ms (mixed first group,
slower weighted in the reverse group). A separate ABBA selected
static-opaque-plus-rocks query measures 40.209/46.629/39.121/37.458
ms respectively; full loop means 44.506/53.379/43.799/41.710 ms.
Given the measured cost and lack of actual hardware timing, the
smoother filter stays opt-in rather than degrading the default.
These intervals are non-additive driver timings, not physical
display results. All samples exceed 8.33 ms.

### Finer canopy leaf scale without an increased render budget

The existing local CC0 photo leaf spray can be recomposed at startup
into four smaller, offset and rotated clusters (about half the
original linear leaf-image scale), rather than increasing billboard
count, texture resolution or crown geometry. Source RGB and cutout
come exclusively from the validated local Tree Small 02 derivative;
sampling and overlap composition use alpha-weighted color, followed
by the existing transparent RGB dilation and bounded coverage
correction. The source image remains unchanged. This is a new original
spray arrangement, not a new tree asset or a copied game texture.
The composed image replaces, rather than supplements, the original
256×256 image. Nine explicit mip levels retain the same 349,524
bytes of texture storage. The existing card mesh, bounds, placement,
shader, sampling count, shadow proxies, and every other material or
gameplay system remain exact. Lower tiers still omit the leaf cards.
`--legacy-leaf-spray` selects the original photo; a missing or
invalid photo and failed composition/upload retain the prior
fallback paths.

The strict UBSan photo-leaf test validates deterministic source-only
composition, invalid-size fallback, identical allocation/mip count,
and the original 22,206 covered texels versus 22,200 (difference
only six pixels), distributed 5,692/5,469/5,353/5,686 in the four
quadrants. All mips at least 8×8 remain within 5 percentage points
of original coverage. The actual GPU cutout test proves depth/order
and both covered/transparent areas continue to work. A local
12-iteration CPU diagnostic measured 0.667 ms original mip creation
versus 8.116 ms composition plus mips amid other QA work; this is
bounded startup-only work, not a per-frame cost or physical device
benchmark.

Normal and orbit High captures differ from the prior atlas in
32,641/51,747 pixels (27,593/42,428 above three RGB levels), limited
to visible tree foliage in the upper 240/234 rows. A temporary
fixed-camera canopy close comparison changes 142,462 pixels
(121,252 above three levels) in the upper 223 rows only; individual
leaves visibly shrink, avoiding the previous oversized broad leaf
billboard appearance. All ground, lighting, actor and shadow pixels
below are exact. The temporary fixed camera is for visual QA only
and cannot satisfy moving-camera gameplay smoke; it is not shipped.
The actual normal/legacy, forced GLES2, and orbit entry paths pass.
Actual High GLES3/GLES2 match exactly
(`86e638451ee0d8b036e57c369265941e8219b56facba2714d3ba118d5bd16ea5`);
the original atlas matches prior main
(`f1105fc3591036da0ac1349e72aac0271b8f82e81847c30762f100205fb8a525`).
Medium touch remains exactly
`1388b28032e3559448c2fe9c637528e7eb690da4681a36d04e6f14f0e438f4f7`;
with the photo deliberately unavailable, the new and original flags
produce the same procedural fallback
(`24319f84661d5c40d9b1d0f513f959c6bd3365becbf5e68e074e5e9f37e11998`).
SDL software touch passed. The strict C++17 client, updated UBSan
photo-leaf test and 35 unchanged previous native unit/asset cases
passed, as did two copied asset comparisons and three direct client
regressions (actor cache, input edges, actor mesh benchmark).
All eight JavaScript unit tests and isolated JS smoke passed.

Offscreen Mesa llvmpipe GLES3 960×600 fixed-route ABBA and reverse
(30 warm-up, 120 measured, VSync off, uncapped):

| Atlas | Loop mean ms | Loop p50 ms | Loop p95 ms | GPU mean ms |
|---|---:|---:|---:|---:|
| Original | 37.512 | 35.823 | 50.718 | 37.116 |
| Fine | 44.262 | 40.659 | 65.366 | 43.619 |
| Fine | 39.896 | 36.801 | 58.296 | 39.394 |
| Original | 42.610 | 38.457 | 65.371 | 41.887 |
| Fine | 37.048 | 34.833 | 54.330 | 36.523 |
| Original | 57.811 | 61.106 | 83.707 | 56.654 |
| Original | 46.602 | 43.885 | 58.082 | 45.723 |
| Fine | 40.533 | 37.367 | 62.675 | 40.024 |

Identical submitted-count digest 726002799754149487, static vertices
1,103,115, spans/API 6,031/480, camera/light actor indices
2,952,120/2,952,120, peak opaque tree vertices 12,768, peak leaf
vertices/draws 5,220/1, all other vegetation/caster/route workloads
unchanged. Fine atlas averaged 40.435 versus 46.134 ms across these
runs, but the host load varied widely; do not claim a stable
speedup. A separate selected leaves+ferns GPU interval ABBA means
1.378/1.435/2.003/3.097 ms, medians .616/.478/.444/1.583 ms.
The whole-loop means in those four runs were
37.449/30.888/35.844/58.054 ms. Same 119/120 query coverage and
final route x=0.000 z=4.300 yaw=0.733 defeated=1; intervals are
non-additive software-driver timings. The fine atlas is enabled
by default because it visibly improves leaf scale at equal
texture/draw/geometry budgets and these checks show no consistent
performance regression. All full-loop samples still exceed 8.33 ms;
no physical 120 FPS or AAA-fidelity claim.

### Exact immutable static scene indexing

All four pre-existing camera-side static scene variants can use a
lossless GLES2-compatible uint16 index stream rather than expanded
triangle-array vertices. A bounded one-time packer compares all
fourteen IEEE float attribute bits, including normals, UV seams,
corner color/alpha, material, roughness and signed zero. It retains
first-occurrence vertex order and reconstructs every original
expanded vertex byte-for-byte. No coalescing of approximate
positions or smoothing across seams, no triangle reordering, no
optimization-induced change to culling ranges, material partition
or indices consumed by the game. Each old vertex span instead
addresses exactly the same triangle sequence in the element buffer.
The ordinary, terrain-specialized and stone-specialized passes
all use their selected variant's buffer; actor element stream and
caster buffers remain independent. Existing multi-draw behavior is
retained, falling back to arrays if the driver supports array
batching but not element batching. Invalid, oversized, nonfinite
or unprofitable packs and optional buffer failures fall back to
the original expanded upload without retaining a second VBO.
`--legacy-static-arrays` and `--indexed-static` select the paths.

Actual native upload storage (vertex plus uint16 EBO, not whole
process memory):

| Camera-side scene variant | Expanded vertices | Unique vertices | Prior bytes | Indexed bytes |
|---|---:|---:|---:|---:|
| Low | 10,800 | 5,422 | 604,800 | 325,232 |
| Complete High | 39,216 | 30,369 | 2,196,096 | 1,779,096 |
| Scanned-rock filtered | 24,474 | 15,627 | 1,370,544 | 924,060 |
| Scanned-rock + fern filtered | 16,986 | 9,699 | 951,216 | 577,116 |
| All four | | | 5,122,656 | 3,605,504 |

The default full scene retains 374,100 fewer bytes in its active
variant (-39.33%), and 1,517,152 fewer bytes over all four (-29.62%).
No new draw calls, shaders, texture reads or geometry, and original
submitted index-reference counts continue to be reported as the
same workload. This measures immutable GPU buffer payload size,
not actual driver VRAM accounting or unique per-frame vertex
shader invocations. Strict UBSan tests cover all fields, signed
zero, exact total order, 65,536 unique vertices including the
last valid index 65,535, overflow/no-benefit/nonfinite rejection
and independent reconstruction. Every real upload also verifies
the stream byte-for-byte before selecting the indexed path.

Actual normal High GLES3 and forced GLES2, array/indexed,
culling disabled, and multi-draw disabled captures are all
byte-identical to prior main
(`86e638451ee0d8b036e57c369265941e8219b56facba2714d3ba118d5bd16ea5`).
Orbit and Medium touch are also exact to prior main
(`cf4f6ebf7bd1834b7a2352a0f0503e8433dd3e5f2f9cbefd8d9e3fea22ea8fdf`
and `1388b28032e3559448c2fe9c637528e7eb690da4681a36d04e6f14f0e438f4f7`).
Independent array/indexed comparisons also match for rock-only
filtered fallback, complete High with both photo geometry paths
disabled, the unified material path, and combined optional
woodland-contact and bilinear shadow paths. All entry-point
smokes and software SDL touch passed. The strict C++17 client,
recompiled UBSan mesh test and 35 unchanged native test/asset
cases passed, plus two asset-copy comparisons and three actual
client regressions; eight JS tests and isolated smoke passed.
No CTest or physical-device assertion is made.

Actual uncapped Mesa llvmpipe GLES3 960×600 fixed-route comparison,
30 warm-up/120 measured, VSync off:

| Storage | Loop mean ms | Loop p50 ms | Loop p95 ms | GPU mean ms |
|---|---:|---:|---:|---:|
| Arrays | 42.384 | 39.937 | 57.661 | 41.626 |
| Indexed | 52.933 | 46.912 | 81.302 | 52.128 |
| Indexed | 40.134 | 37.436 | 55.562 | 39.636 |
| Arrays | 66.993 | 63.311 | 125.062 | 66.232 |
| Indexed | 62.038 | 60.445 | 97.594 | 61.074 |
| Arrays | 51.608 | 45.706 | 94.162 | 50.994 |
| Arrays | 59.929 | 57.558 | 96.924 | 58.815 |
| Indexed | 74.802 | 70.728 | 111.995 | 72.811 |

Submitted-count digest 726002799754149487 remains identical:
1,103,115 static vertex references, 6,031 spans/480 API draws,
camera/light actor indices 2,952,120 each, all other workloads
and x=0.000 z=4.300 yaw=0.733 defeated=1 final route unchanged.
The full-route means are 55.229 ms arrays vs 57.477 ms indexed,
with wide variation even across repeated identical executions.
The selected static opaque+rocks GPU interval ABBA
42.387/48.344/53.963/41.782 ms, reverse
48.914/47.104/63.437/43.843 ms, averages 48.678 vs 48.766
ms respectively, effectively tied on this shared host. The
selected-run whole-loop means are
48.836/54.200/60.911/46.565 and
52.881/52.400/70.467/49.575 ms. All runs have 119/120 GPU
queries. These are mixed timing results, not a measured speedup
or physical device guarantee. Retain indexing by default
for its exact images and measured immutable storage reduction,
with the explicit array fallback, until device-specific
performance is established. No run achieves the 8.33 ms target.

### Exact immutable near-foliage indexing

The same complete-attribute-bit packer now covers the four original
camera-side tree/ground-cover and leaf-card streams. Each normal/airy
opaque or leaf VBO has its own optional EBO and its own original
primitive order. Vegetation LOD tiers, conservative culling,
cover-only selection, bark material passes and alpha-tested leaf
coverage use their original span offsets into the corresponding
expanded or indexed stream. Indexing never affects shadow geometry,
actor indices, instanced grass, ferns or distant forest. Buffers
that exceed the uint16 unique-vertex bound, are invalid, are not
smaller when packed or cannot be allocated stay in the original
array representation; batch capability fallback is retained.
`--legacy-foliage-arrays` disables this independently of static
scene indexing; `--indexed-foliage` enables the lossless option.

Measured normal High startup immutable payloads (VBO plus EBO):

| Foliage stream | Expanded references | Stored vertices | Prior bytes | Selected bytes |
|---|---:|---:|---:|---:|
| Normal tree and cover (array fallback) | 241,068 | 241,068 | 13,499,808 | 13,499,808 |
| Airy opaque trees | 78,348 | 58,803 | 4,387,488 | 3,449,664 |
| Normal leaf cards | 10,908 | 7,272 | 610,848 | 429,048 |
| Airy leaf cards | 24,948 | 16,632 | 1,397,088 | 981,288 |
| Total | | | 19,895,232 | 18,359,808 |

The active airy opaque + airy card representation uses 4,430,952
rather than 5,784,576 bytes (-23.40%). Across all retained
variants the reduction is 1,535,424 bytes (-7.72%). This is GPU
buffer payload, not total device VRAM or measured FPS.

The foliage span regression validates two adjacent object/LOD
spans, distinct coincident alpha/UV seams, identical reconstruction
and the same selected offsets. Strict C++17 client, 36 native
unit/asset tests with UBSan, two copied-head checks, three direct
client checks, eight JavaScript regressions and the smoke suite
passed. Actual GLES3 and forced GLES2 normal High, arrays,
indexed, no-multi, no-culling each produced the prior exact
`86e638451ee0d8b036e57c369265941e8219b56facba2714d3ba118d5bd16ea5`
BMP; orbit was `cf4f6ebf7bd1834b7a2352a0f0503e8433dd3e5f2f9cbefd8d9e3fea22ea8fdf`;
Medium touch `1388b28032e3559448c2fe9c637528e7eb690da4681a36d04e6f14f0e438f4f7`.
The no-dense-grass cover-only and no-photo-leaves paths both
matched their corresponding array fallback byte-for-byte.
SDL software touch also passed.

Uncapped 960×600 llvmpipe A/B (30 warm-up, 120 measured route
frames each, A=arrays, B=indexed), sequential ABBA and reverse:

| Path | Loop mean ms | p50 ms | p95 ms | Render query mean ms |
|---|---:|---:|---:|---:|
| A | 94.923 | 85.792 | 172.839 | 93.194 |
| B | 66.660 | 64.137 | 96.494 | 65.669 |
| B | 61.849 | 59.541 | 87.756 | 60.177 |
| A | 45.799 | 43.759 | 61.469 | 45.246 |
| B | 62.350 | 54.309 | 114.593 | 61.667 |
| A | 55.668 | 53.398 | 83.476 | 54.783 |
| A | 56.965 | 53.063 | 82.349 | 56.116 |
| B | 52.211 | 47.618 | 88.518 | 51.803 |

All 16 runs retained digest 726002799754149487 and 119/120 GPU
query coverage; the whole route ended x=0.000 z=4.300 yaw=0.733
defeated=1. Full-loop means 63.339 arrays vs 60.767 indexed are
mixed with pronounced host variation. Selected opaque vegetation
+ woodland ABBA query means 4.421/4.850/3.579/3.439 ms (A mean
3.930, B mean 4.215); leaves + ferns 2.871/2.427/2.893/3.412 ms
(A mean 3.1415, B mean 2.660). The selected pass runs have
different whole-loop times; these intervals include scheduling
and are not additive. Retain the exact indexed default for the
measured immutable payload reduction and mixed timing evidence;
do not claim a stable rate increase. Every full route remains
well above the 8.33 ms target. No hardware FPS or final graphics
quality claim.

### Original cupped boar ears

The detailed natural boar now has a closed, mirrored eight-sector
pinna with a recessed inner bowl, irregular pointed silhouette,
pigmented interior and convex rear. It replaces the prior tapered
capsule and detached triangular inset in the same head-local frame.
Both ears use immutable authored shapes, with exact geometric seam
positions and independent front/back normals at the thin rim. They
follow the existing body bob, heading and size. This changes only
render geometry, not combat, locomotion, enemy AI or save state.

Each ear uses 26 vertices and 32 triangles, versus 58 vertices and
61 triangles in the former full-detail representation. At the
compact detailed tier the previous ear used 38 vertices and
37 triangles; the same sculpt is smaller in both tiers. Full
boars save 64 vertices and 58 faces each; compact detailed boars
save 24 vertices and 10 faces. Ordinary Medium/Low and legacy
boars remain exactly unchanged. In the three-boar actor sample,
the full-detail total is 8,475 -> 8,301 triangles, and the optional
compact caster total is 6,048 -> 6,018. With the compact human head,
the High full smoke sample is 8,679 -> 8,505 triangles.

The direct regression proves closed welded manifold edges with
opposing incidence, finite mirrored unit normals and winding,
camera/caster mesh integrity for both size classes and eight poses,
exact cached/uncached generation, CPU/indexed triangle positions
and bit-exact expanded attributes outside the two ear spans.
Both lower-detail and legacy-boar controls are unchanged. Strict
C++17 build, all 36 previously compiled UBSan unit/asset tests,
two asset copies, three direct client regressions and eight
JavaScript regressions plus smoke passed. The final High GLES3
smoke and forced GLES2 produced identical
`97b7e745cee90092698973c3198c981b768e0e0f043adf659aaa40a029a7db9d`
BMPs. Comparing the normal High image against the previous
commit changes 286 of 576,000 pixels; orbit changes 146 pixels
and the Medium touch image is byte-identical to the previous
`1388b28032e3559448c2fe9c637528e7eb690da4681a36d04e6f14f0e438f4f7`.
Legacy-boar and software touch smoke passed. The crop inspection
shows the shallow curved interior rather than the previous dark
capsule. This is a small original animal-detail improvement, not
a claim of photorealism or completed quality.

Measured uncapped 960×600 llvmpipe offscreen route, 30 warm-up
frames plus 120 measured frames per run, A=old B=cupped ears,
ABBA and reverse:

| Run | Loop mean / p50 / p95 ms | Render query mean ms |
|---|---:|---:|
| A | 57.259 / 55.328 / 76.202 | 56.327 |
| B | 70.357 / 67.234 / 107.304 | 68.998 |
| B | 62.527 / 57.995 / 102.481 | 61.449 |
| A | 68.431 / 68.316 / 101.320 | 67.492 |
| B | 49.969 / 39.664 / 108.689 | 49.267 |
| A | 75.573 / 70.618 / 117.199 | 74.551 |
| A | 61.760 / 57.391 / 94.641 | 60.500 |
| B | 73.541 / 65.939 / 117.712 | 72.367 |

Camera and light index-reference totals each fall from 2,952,120
to 2,895,048 (-1.93%); static and vegetation workload and final
simulation state x=0 z=4.300 yaw=.733 defeated=1 remain unchanged.
A and B each repeat their own workload digest (726002799754149487
and 10508553360964541267 respectively) with 119/120 completed GPU
queries in every run. Loop means averaged 65.756 vs 64.099 ms,
render queries 64.718 vs 63.020 ms, and mesh CPU 2.687 vs
2.845 ms. These mixed variations do not establish a stable
speedup or regression on actual hardware. All complete routes
remain above 8.33 ms; keep the smaller new authored geometry
without claiming an FPS increase.

### Original boar snout with geometric nostril recesses

The detailed natural animal's pad is now one welded sculpt with
a raised central septum, matched six-sector
nostril bowls, separate side and rear surfaces and recess-specific
pigment. The prior three overlapping ellipsoids (snout and two
raised dark nostrils) are replaced by one closed 32-vertex,
60-triangle mesh. Both bowls are actual depressions instead of
dark objects protruding from the surface. The sculpt follows
the same heading, bob and size as before. No gameplay or save
state changes; other head/body features, ordinary Medium/Low
and legacy boars are unchanged.

Full camera detail saves 84 triangles and 103 vertices per
boar (144/135 to 60/32); independently compact detailed geometry
saves 12 triangles and 52 vertices (72/84 to 60/32).
The three-boar full and compact actor totals are 8,301 -> 8,049
and 6,018 -> 5,982 respectively. High compact-head actual
smoke actor totals are 8,505 -> 8,253 triangles.

Direct tests verify both recessed floors, the single septum,
a closed manifold with 90 doubly incident oppositely directed
edges, mirror symmetry, finite UVs and outward normals, two
size classes across eight poses and both detailed tiers,
cached/uncached equality, CPU/index positions and exact
expanded GPU attributes except the three replaced or removed
snout spans. Existing cupped-ear, adaptive actor, fixed caster,
envelope and whole-world cache tests also pass. Strict C++17,
36 existing UBSan native unit/asset tests, two copied head
checks, three direct client commands, eight JavaScript tests
and JavaScript smoke passed.

Actual High GLES3 and forced GLES2 image SHA
`fed4acaff31ecac420a4320cb163b9b0294474b31bb4781634eeeb98eb40d2f6`.
The normal image differs from the preceding commit in 161
pixels. A separate temporary fixed close-camera renderer
probe (not shipped; normal camera-dependent smoke assertion
intentionally not qualified by that probe) compared the same
large boar in the actual scene: 4,512 changed pixels confined
to x=430..522, y=316..383. Visual inspection shows recessed
nostrils in place of two raised dark buttons. This is not a
claim of photorealism; the probe also exposes remaining eye
placement and facial silhouette deficiencies for later work.

Orbit smoke also passed with 70 changed pixels. Medium touch,
legacy-boar High, and software touch each matched the previous
commit's corresponding image byte-for-byte:
`1388b28032e3559448c2fe9c637528e7eb690da4681a36d04e6f14f0e438f4f7`,
`339da88399dfeb0bed3dfc7194c62d6b16e558d262edc3eace34be80ec525f4e`,
and `b2843e516a2c5f374ec6bb91798029b1863c704e197b137e5bd0e92bad82d80a`.

Measured 960×600 uncapped offscreen llvmpipe route, A=previous
geometry and B=recessed snout, 30 warm-up and 120 measured frames
in ABBA and reverse order:

| Run | Loop mean / p50 / p95 ms | Render query mean ms |
|---|---:|---:|
| A | 57.080 / 52.509 / 98.948 | 56.156 |
| B | 51.432 / 48.907 / 73.579 | 50.479 |
| B | 87.700 / 84.273 / 161.410 | 86.152 |
| A | 72.276 / 68.644 / 115.132 | 70.886 |
| B | 59.667 / 50.188 / 99.841 | 58.778 |
| A | 94.559 / 79.341 / 195.977 | 92.177 |
| A | 61.911 / 55.399 / 108.941 | 61.002 |
| B | 72.946 / 64.157 / 114.019 | 71.862 |

Camera/light actor reference totals each fall 2,895,048 ->
2,812,392 (-2.86%); the other scene workloads and final state
x=0 z=4.300 yaw=.733 defeated=1 remain unchanged. A and B
repeat workload digests 10508553360964541267 and
6218258207979479523 respectively, with 119/120 completed GPU
queries on every run. Whole-loop means average 71.457 vs
67.936 ms, query 70.055 vs 66.818 and mesh CPU
2.476 vs 2.909 ms. Mixed timing under host variability
does not establish physical-hardware speedup or regression;
all complete frames remain beyond the 8.33 ms target.
Retain the smaller authored mesh for its geometric improvement
and reduced submission, not an FPS claim.

### Surface-attached boar eyes and eyelids

The earlier natural-boar eyes and brow were separate ellipsoids
at constant lateral offsets. A close render exposed a visible gap
between one eye and the actual tapered cheek. They are replaced
by one small conforming almond lid/iris/pupil patch per side.
The patch is authored once per detailed tessellation and side,
using the exact same head-profile generator as the actor.
Side ray intersections are computed against its actual triangles,
not a smooth analytical approximation. The outer rim is embedded
under the cheek; the lid rises continuously to the aperture,
warm iris and dark pupil. Both full and compact detailed paths
therefore remain attached even when the underlying cheek
tessellation differs. Existing bob, scale, heading, head profile,
surfaces elsewhere, gameplay and saves are unchanged.

Full detail uses 33 vertices and 56 triangles per eye instead
of the two spheres' 90 vertices and 96 triangles; compact detail
uses 25 and 42 instead of 56 and 48. Each full boar saves
114 vertices and 80 triangles; compact saves 62 and 12.
Three-boar full/compact totals fall 8,049 -> 7,809 and
5,982 -> 5,946. The actual compact human-head High actor
sample falls 8,253 -> 8,013 triangles.

The regression checks 6,776 interpolated edge and aperture
samples against the real head triangles on both sides and
both tessellations. The entire tested outer polygon is under
the cheek and the sampled aperture above it, winding and
unit normals remain valid, and both sizes across eight poses
and two tiers have exact CPU/indexed positions and bit-exact
expanded attributes outside the two replaced eye spans.
Existing ear/snout, actor LOD, conservative caster/actor bounds,
and cache tests also pass. The 36 unchanged native UBSan
unit/asset checks, two copied-head checks, eight JS regression
tests and JS smoke passed. Strict C++17 build and actual High
SDL GLES3 smoke passed with image SHA
`77c9d52d5508556d35858cbfa7a6bfd32669b8e1232f579ad2ab73634ac73006`.
The High route screenshot differs from the previous commit in
91 pixels. In the same temporary fixed-camera close QA as
the snout (not shipped, camera-dependent smoke criteria not
qualified by the probe), 1,235 pixels change in the face/
shadow region. Side-by-side visual inspection confirms both
eyes now meet the cheek and have an iris rather than detached
dark blobs. This corrects an actual visible defect; it is
still an early stylized model, not a finished realism claim.

Forced GLES2 produced the same High image SHA. Orbit smoke
passed with 30 changed pixels; Medium touch, legacy-boar High,
and SDL software touch also passed and match their previous
images exactly (`1388b28032e3559448c2fe9c637528e7eb690da4681a36d04e6f14f0e438f4f7`,
`339da88399dfeb0bed3dfc7194c62d6b16e558d262edc3eace34be80ec525f4e`,
and `b2843e516a2c5f374ec6bb91798029b1863c704e197b137e5bd0e92bad82d80a`).
All three direct client regressions passed, including cached
vs uncached mesh benchmark parity, which reports 6,640 vertices
and 23,427 indices for the High test sample.

Measured 960×600 uncapped offscreen llvmpipe route, A=previous
eye spheres and B=attached eyes, 30 warm-up and 120 measured
frames, ABBA and reverse:

| Run | Loop mean / p50 / p95 ms | Render query mean ms |
|---|---:|---:|
| A | 49.966 / 44.978 / 81.505 | 49.421 |
| B | 37.848 / 34.361 / 56.020 | 37.149 |
| B | 42.288 / 38.689 / 68.454 | 41.670 |
| A | 70.820 / 60.866 / 128.941 | 69.533 |
| B | 39.563 / 37.861 / 56.676 | 39.033 |
| A | 52.571 / 49.444 / 76.402 | 51.810 |
| A | 43.932 / 43.766 / 58.658 | 43.207 |
| B | 56.114 / 54.949 / 74.154 | 55.471 |

Camera/light actor reference totals each fall 2,812,392 ->
2,733,672 (-2.80%); other scene workloads and final state
x=0 z=4.300 yaw=.733 defeated=1 are unchanged. A and B repeat
their respective workload digests 6218258207979479523 and
11062133910077073507 with 119/120 completed GPU queries for
all eight runs. Whole-loop means average 54.322 vs
43.953 ms, render queries 53.493 vs 43.331, and
mesh CPU 2.885 vs 2.598 ms. Timing varies substantially
with the host; the lower submission cost and visual correction
are established, but not a hardware FPS increase. All 960
measured frames remain above the 8.33 ms budget.

### Original cloven hooves with closed load-bearing soles

The natural detailed animal previously used two rounded
ellipsoids for every hoof. Each hoof now consists of two
mirrored closed wedge-shaped toes with tapered coronets,
a flat load-bearing sole, a cleft, and a separate normal
on the sole and coronet caps. Full detail includes the
small lower-wall bevel; compact detail uses the same
outline and anchor without that intermediate ring. Both
retain the original animated foot position, leg pose,
heading and size. This is a presentation improvement,
not a new locomotion simulation or a claim of planted
gait on all terrain.

Each full toe uses 30 vertices and 32 triangles, versus
45 and 48 previously; compact uses 24 and 20, versus
28 and 24. With eight toes per animal, full saves 120
vertices and 128 triangles and compact saves 32 of each.
Three-boar full/compact actor samples fall 7,809 -> 7,425
and 5,946 -> 5,850. Actual compact human-head High
actor smoke sample falls 8,013 -> 7,629 triangles.

A direct test verifies mirrored positions and normals,
closed welded caps, oppositely incident edges, finite
outward winding, the toe cleft and the original local
clearance envelope. It probes 768 actual shin/coronet
contact combinations across 32 phase positions, fore/
hind, three stride values, two tessellations and both
toes, and 1,536 sole-height checks across both animal
sizes. The sole bottom reaches y=0 at rest and matches
the existing swing lift; it does not claim measured
foot planting during translation. Sixteen actual detailed
pose/tier comparisons preserve every other expanded
attribute, lower presets and legacy boars exactly; CPU/
indexed positions and profile-cache parity pass.

Strict C++17, 36 unchanged UBSan native unit/asset checks,
two asset copies, eight JavaScript tests and JavaScript
smoke passed. Actual High GLES3 smoke passed with
image SHA `f9047581f3ab10c71f1e110b88ea833d0a5cd0c2f88a1ba8d4e9245aa91d2c49`.
Normal High image has 309 changed pixels; the same temporary
fixed close-camera probe used for the preceding face
revisions (not shipped; camera-dependent smoke criterion
not qualified there) changes 2,282 pixels, confined to
x=467..638, y=344..428. Visual review shows shaped split
toe walls and flattened hoof bases rather than two balls.
This is a small visual correction, not final animal
fidelity. Actual fixed-length quadruped articulation
and distance-based contact gait remain follow-up work.

Forced GLES2 produced the exact same High image. Orbit
passed with 189 changed pixels; Medium touch, legacy-boar
High and SDL software touch passed and are exactly the
prior images (`1388b28032e3559448c2fe9c637528e7eb690da4681a36d04e6f14f0e438f4f7`,
`339da88399dfeb0bed3dfc7194c62d6b16e558d262edc3eace34be80ec525f4e`,
`b2843e516a2c5f374ec6bb91798029b1863c704e197b137e5bd0e92bad82d80a`).
All three direct client regressions passed, including the
headless mesh benchmark at 6,280 vertices and 22,275
indices for the High sample.

Measured 960×600 uncapped llvmpipe route, A=old hoof
ellipsoids and B=cloven hooves, 30 warmed and 120 measured
frames in ABBA and reverse order:

| Run | Loop mean / p50 / p95 ms | Render query mean ms |
|---|---:|---:|
| A | 64.610 / 63.092 / 89.918 | 63.113 |
| B | 34.605 / 33.060 / 43.047 | 34.217 |
| B | 44.394 / 32.914 / 102.826 | 42.996 |
| A | 40.448 / 36.507 / 67.751 | 40.025 |
| B | 41.690 / 36.560 / 64.865 | 41.168 |
| A | 50.387 / 43.134 / 98.609 | 49.311 |
| A | 44.563 / 41.126 / 65.004 | 43.599 |
| B | 39.585 / 36.757 / 58.411 | 38.975 |

Camera/light references each fall 2,733,672 -> 2,607,720
(-4.61%); other scene workloads and final simulation state
x=0 z=4.300 yaw=.733 defeated=1 remain unchanged. A and B
consistently repeat respective workload digests
11062133910077073507 and 7208347505245228131, with
119/120 queries completed on all eight runs. Loop means
average 50.002 vs 40.069 ms, query 49.012 vs
39.339, mesh CPU 2.901 vs 2.527 ms. Host
variation is substantial, and the experiment cannot
establish physical hardware FPS or a reliable speedup.
All 960 measured frames exceed the 8.33 ms target.
Keep the visually improved, smaller authored geometry.

### Distance-phased quadruped contact gait

A new presentation-only analytical two-bone rig replaces
the detailed natural boar's arbitrary sinusoidal joints.
All four legs keep fixed 0.222 m upper and 0.221 m lower
local bone lengths. Diagonal pairs trot in opposite phases
with a 55% stance interval, leaving overlapping support.
The ground-level hoof travels backward by the exact root
distance for a steady straight contact, accounting for
both 1.0 and 1.32 visual scale. Swing uses cubic Hermite
counter-velocity at takeoff and landing and zero-slope
vertical lift. Stride blends in smoothly up to the existing
steady movement threshold; the body crouches and shares a
bounded rise, with hip height limited by the reach of
both diagonal pairs. Fore/hind limb poles point toward
the body's center, and the same pose drives both camera
and compact caster meshes. It does not adjust AI,
movement, attack, collision, saves or floor geometry.
The existing one-metre distance phase constant is simply
named and reused; low and legacy boars are unchanged.

Dedicated UBSan unit regression (registered in CMake):
17,292 phase/stride/scale poses, fixed bone lengths,
diagonal support, valid bounds and sole elevation,
invalid-input safety, actual steady stance cancellation
at both scales and continuous contact derivatives.
The actual fixed-step simulation of the first boar
approaching a stationary player yields 292 consecutive
steady planted pairs; maximum horizontal world-foot
drift is 0.00000429815 m under these straight level
conditions. This is not a foot-plant guarantee during
heading transitions, stride blending, uneven ground,
or render interpolation. The normal client smoke also
tests 4,096 actual shin/hoof contacts throughout the new
motion and 16 camera/caster pose pairs, preserving the
mesh vertex/index counts, expanded lower/legacy controls,
CPU/index positions and exact cache paths. Adaptive
camera/caster envelope and pose checks pass.

Strict C++17 client; 37 UBSan direct native unit/asset
checks (new gait plus six rebuilt pose-dependent tests
and existing unchanged tests), two asset copies, JS8
and JS smoke passed. Normal High GLES3 and forced GLES2
image SHA `133da982162cf53ba579b3fc86985654656c05e805bbd87d8941c0b20fef026e`.
Normal High screenshot changes 6,594 pixels from the
prior sinusoidal model; visual review shows the lower
moving body and articulated limb contact. Full and
compact actor geometry budgets remain 7,425/5,850
triangles, actual High sample 7,629, unchanged from
the preceding hoof milestone.

Orbit smoke passed (4,262 pixels changed), actual synthetic
120 Hz motion smoke passed with 108 half-tick movement,
108 orbit samples and 156 simulation ticks, not physical
display timing. Medium touch, legacy-boar High and software
touch passed and matched the previous images exactly
(`1388b28032e3559448c2fe9c637528e7eb690da4681a36d04e6f14f0e438f4f7`,
`339da88399dfeb0bed3dfc7194c62d6b16e558d262edc3eace34be80ec525f4e`,
`b2843e516a2c5f374ec6bb91798029b1863c704e197b137e5bd0e92bad82d80a`).
All three direct client regressions passed, including the
headless mesh benchmark 6,280 vertices and 22,275 indices.
The new regression was compiled and run directly; CMake
registration was added but CMake was unavailable on this host.

Measured 960×600 uncapped offscreen llvmpipe route, 30
warm-up + 120 measured frames, A=previous sinusoidal
legs and B=contact gait, ABBA and reverse:

| Run | Loop mean / p50 / p95 ms | Render query mean ms |
|---|---:|---:|
| A | 36.867 / 33.093 / 62.784 | 36.328 |
| B | 62.043 / 47.874 / 136.700 | 60.961 |
| B | 49.618 / 45.781 / 79.237 | 48.902 |
| A | 54.988 / 52.757 / 83.116 | 54.202 |
| B | 42.773 / 40.528 / 65.046 | 42.066 |
| A | 33.244 / 29.451 / 55.887 | 32.902 |
| A | 46.381 / 44.273 / 65.890 | 45.503 |
| B | 47.199 / 45.142 / 67.101 | 46.539 |

Both camera/light index totals remain 2,607,720, and the
other submission counts and digest 7208347505245228131
are identical; final simulation remains x=0 z=4.300
yaw=.733 defeated=1. All eight have 119/120 GPU query
coverage. Loop mean averages 42.870 vs 50.408 ms,
GPU query 42.234 vs 49.617, mesh CPU 2.543 vs
2.897 ms. The contact version's measured full-loop
means are higher here, but variation is large and the
selected CPU mesh medians from a separate headless
1,024-frame ABBA run are comparable: A
0.148955, 0.140412, 0.140062, 0.140983 ms,
B 0.138439, 0.147543, 0.141374, 0.146812 ms (same
6,280 vertices / 22,275 indices, exact cache parity
within each version). The headless measurements exclude
actual GPU and presentation. Keep the demonstrably better
contact motion without claiming a rate increase or
proven hardware regression; all measured full-loop
frames exceed the 8.33 ms budget.

### Scenic hillside mineral material

An additional high-tier scenic Grass lobe reuses the existing
locally bundled CC0 Rock Ground 02 diffuse/normal/AO/roughness
textures on exposed sloped upland. Coverage fades from the
24 m playable boundary to 34 m, depends on geometric slope
and altitude, and fades out between 75 and 140 m of camera
depth. Rotated five-metre world coordinates break the ordinary
grass/road pattern; normal XY is transformed back to world
X/Z and into the geometric normal's stable tangent frame.
Existing near-meadow detail is blended rather than discarded.
Weathered vertex pigment retains its regional color and
strata; roughness and occlusion use the same packed detail
map. No new texture allocation, render pass, mesh geometry,
gameplay collision, decorations or lore. The normal
correction and color fetch run only where coverage is
nonzero. Actor and bark shaders never need this feature.
`--scenic-mineral` selects the new shader;
`--legacy-scenic-mineral` compiles it out.

The actual GPU readback uses the existing photos on three
sloped scenic samples: 23,529 changed pixels compared with
the old program, 27,041 respond to alternate albedo and 951
to alternate normal/ARM. Seven independent controls (flat
playable and far patches, ordinary road, lower tiers and
missing photo maps) have zero differing color channels;
terrain specialization versus environment also matches
exactly, no newly clipped channels. A preliminary actual
fixed-camera QA on a steep original scenic hill at
x=-6/z=-72 (temporary probe, not shipped) changes 358,199
pixels and shows a more granular, mineral-colored slope
instead of the broad green surface. Final geometry-tangent
correction preserves the actual effect while avoiding
compounding prior meadow normal relief. Actual normal
High GLES3 screenshot changes 64,363 pixels, 2,627 by more
than four channel values, not scenery or actor geometry.
This is a modest surface-fidelity step; the surrounding
scene is still stylized, not final target realism.

Strict C++17 build; 37 unchanged UBSan direct native
unit/asset checks, two asset copies, and JS8 plus JS smoke
passed. Final actual High GLES3 screenshot SHA
`c43ddaef6f0e50b9a8e7d57b549f7c3c9a8a2a2a2b0c44aa99ab033d856ec12a`.

Final forced GLES2 High matches GLES3 exactly. The orbit
probe changed 63,712 pixels compared to prior; final
Medium touch and explicitly disabled High match their
previous images exactly (`1388b28032e3559448c2fe9c637528e7eb690da4681a36d04e6f14f0e438f4f7`
and `133da982162cf53ba579b3fc86985654656c05e805bbd87d8941c0b20fef026e`).
Missing-road-photo on/off control is exact
(`c05ab2cf39daa8aaff817a70cda7dceeb79c3553e1b704e6a126059e95b67d3b`);
unified vs specialized High changes one channel by one.
SDL software touch and three direct CPU client checks
also passed on the preliminary material-only build;
the final geometric-normal correction affects GPU code only.

Measured 960×600 uncapped offscreen llvmpipe route, A=old
scenic shader and B=mineral shader, 30 warm-up + 120
measured frames in ABBA and reverse order:

| Run | Loop mean / p50 / p95 ms | Render query mean ms |
|---|---:|---:|
| A | 40.900 / 37.305 / 65.154 | 40.256 |
| B | 47.328 / 43.223 / 68.599 | 46.811 |
| B | 53.800 / 50.261 / 84.752 | 52.799 |
| A | 54.177 / 47.815 / 92.858 | 53.342 |
| B | 50.241 / 44.780 / 80.933 | 49.387 |
| A | 52.988 / 51.026 / 76.158 | 52.147 |
| A | 37.694 / 35.528 / 55.758 | 37.311 |
| B | 63.703 / 52.299 / 111.455 | 62.806 |

Both retain exact workload digest 7208347505245228131 and
camera/light index totals 2,607,720; final state x=0
z=4.300 yaw=.733 defeated=1. All have 119/120 GPU queries.
Average loop mean 46.440 vs 53.768 ms, GPU query
45.764 vs 52.951 ms and mesh CPU 2.813 vs
2.998 ms. Separate 120-frame static opaque + rock pass
ABBA/reverse selected intervals: A 41.153, 30.785, 35.370, 40.925 ms,
B 50.226, 47.146, 37.323, 41.881 ms; averages
37.058 vs 44.144 ms.
These do not measure isolated shader execution and are
affected by host scheduling. Given the higher average
full-loop and selected-stage time, the modest visual
gain is retained as **opt-in** `--scenic-mineral`, not
enabled by default; the default compiles out the extra
material sampling and preserves previous images exactly.
No physical FPS claim and all full-route frames exceed
the target 8.33 ms.

### Wide immutable normal-foliage stream

The normal tree/ground-cover VBO exceeds the bounded uint16
index address space. A new bounded uint32 packer preserves
every complete Vertex attribute bit, primitive order, and
original reference-offset spans. It is attempted only for
that otherwise expanded stream, when ordinary uint16
packing cannot be used, the current context supports GLES3
core or advertises the exact OES_element_index_uint
extension, and the result reduces VBO+EBO payload. All
other static and foliage streams continue to use the
existing uint16/array paths. The dynamic actor/caster
streams are unchanged. No extra draw, range or geometry
work at frame time; individual and multi-draw offsets
use the correct uint32 byte stride when selected. On
unsupported contexts or failed/non-saving allocation,
the original expanded array remains available. The
`--legacy-wide-foliage` option disables the wide stream
without disabling narrow indexing; `--legacy-foliage-arrays`
still disables both. `--wide-foliage-index` explicitly
enables the wide candidate.

Normal High startup immutable camera-side foliage payload:

| Stream | Expanded references | Stored vertices | Prior VBO+EBO bytes | Wide candidate bytes |
|---|---:|---:|---:|---:|
| Normal tree + cover | 241,068 | 207,767 | 13,499,808 | 12,599,224 |
| Airy trees | 78,348 | 58,803 | 3,449,664 | 3,449,664 |
| Normal leaf cards | 10,908 | 7,272 | 429,048 | 429,048 |
| Airy leaf cards | 24,948 | 16,632 | 981,288 | 981,288 |
| Total | | | 18,359,808 | 17,459,224 |

The new normal-tree payload is 900,584 bytes smaller, 6.67%
of the former buffer, and reduces all retained foliage
payload by 4.90% relative to the preceding index milestone
(or 12.24% relative to all four expanded arrays). This is
immutable buffer payload, not total VRAM or actual GPU
memory footprint. The normally selected airy opaque/leaf
path is unchanged; normal/cover use benefits where selected.

The rebuilt static-mesh regression covers exact uint32
references across 65,535/65,536, repeated later ranges,
determinism, invalid inputs, rejection of unnecessary
wide promotion and no-saving cases. Actual GPU readback
draws only references greater than 65,535, skips the
middle primitive span, compares against expanded arrays
and verifies both individual and available batched indexed
draws without GL errors. Actual GLES3 and forced GLES2
pass with the prior exact High image SHA
`133da982162cf53ba579b3fc86985654656c05e805bbd87d8941c0b20fef026e`.
A forced GLES2 capability-negative extension-advertisement
probe exercises the preserved array fallback (Mesa warns
the underlying extension cannot physically be disabled;
the renderer sees it unadvertised and issues no wide
draws), and the actual scene smoke passes. Strict C++17,
37 direct UBSan unit/asset checks including rebuilt mesh
and leaf tests, two asset copies, JS8 and JS smoke passed.

The no-photo-leaves route selects the normal tree buffer
rather than the airy variant: wide, array fallback,
wide with individual draws, and the forced GLES2
capability-negative run each render exactly
`dd53ea198e519ddc2edbcea6bc73208a0442b1d7b0ed2ce8334ecca7775c7be4`.
The airy path with dense grass disabled exercises the
normal cover-only spans, wide and array images exactly
`a0dd7e90376bb348e3d1b94a59d6c366759c99c5bb219a2b9dc3f2d46e42e831`.
The explicit wide-disabled ordinary High matches the
preceding High image exactly.

Actual Medium touch, orbit and SDL software touch also
passed and match their preceding image hashes byte-for-byte
(`1388b28032e3559448c2fe9c637528e7eb690da4681a36d04e6f14f0e438f4f7`,
`fe9b38be2614fbde0b6d560ecec3c849f3dee474ac0dd102756f216058856f50`,
`b2843e516a2c5f374ec6bb91798029b1863c704e197b137e5bd0e92bad82d80a`).
Three direct client commands (actor world cache, input
edges, headless mesh benchmark) passed with unchanged
dynamic mesh payload and digest. No visible quality or
gameplay difference.

Measured uncapped 960×600 offscreen llvmpipe normal canopy
route using `--no-photo-leaves` to exercise the large
normal VBO, A=array fallback and B=wide EBO, with 30
warm-up and 120 measured frames, ABBA and reverse:

| Run | Loop mean / p50 / p95 ms | Render query mean ms |
|---|---:|---:|
| A | 51.202 / 48.335 / 78.884 | 50.279 |
| B | 55.735 / 53.368 / 97.056 | 54.459 |
| B | 40.853 / 37.246 / 70.750 | 40.170 |
| A | 54.122 / 43.166 / 105.727 | 52.952 |
| B | 64.782 / 63.566 / 102.689 | 62.947 |
| A | 42.853 / 34.999 / 78.322 | 41.976 |
| A | 48.085 / 42.533 / 75.261 | 47.112 |
| B | 46.067 / 42.140 / 77.988 | 45.460 |

Actual normal-mode retained foliage bytes A=13,928,856
and B=13,028,272; dynamic actor/light counts stay
2,607,720 each, digest 17549275853655585027 and
all submitted spans/API counts are unchanged. Final
simulation x=0 z=4.300 yaw=.733 defeated=1; 119/120
query coverage throughout. Average loop mean 49.066
vs 51.859 ms, GPU query 48.080 vs 50.759,
mesh CPU 2.544 vs 2.501 ms. Separate eight
selected opaque vegetation + woodland interval runs:
A 6.754, 1.880, 2.984, 3.363 ms,
B 4.725, 6.201, 3.704, 3.888 ms; averages
3.745 vs 4.630 ms.
The selected intervals include driver scheduling rather
than isolated shader or memory cost. Given the mixed
timing, higher average selected interval and modest
0.90 MB storage saving, this is retained **opt-in**
(`--wide-foliage-index`), with the default narrow/array
representation unchanged. No new hardware or rate claim.
All measured full-loop frames remain above 8.33 ms.

### Jan 1: rounded lighting on compact distant conifer boughs

The six-face compact shoot mesh's abrupt per-triangle colors and
flat normals made even the High forest look like stacked angular
wedges. The new rounded compact variant retains every position, UV,
triangle order, branch attachment, canopy envelope and bark vertex.
During template construction, adjacent outward unit face normals
are averaged at the five shared shoot points, then blended toward
each face's normal to preserve a bounded crease and avoid inward
lighting. A single deterministic diffuse tint per shoot replaces the
face-wise color seam. Light and hemisphere shading already present
in the forest shader now describe the rounded surfaces; there are
no new shader operations, samples, passes, runtime vertices, buffers
or texture data. The five unaffected template slots, broadleaf,
layered conifers, impostor atlases and lower presets retain their
previous data.

The native UBSan check verifies 1,116 relit live compact vertices
across the 176/320-face medium/near pair. In a representative closed
shoot, the sum of cosine-distance normal discontinuities at 24 shared-point
pairs falls to 13.44% of the flat version; the smallest tested dot
product with an outward geometric face normal is .3135. All other
geometry, UVs and bounds are exact, and all three original/natural
64px/128px atlas comparisons remain byte-identical.

Actual GLES3 and forced GLES2 readback at four fixed yaw angles
across both live tiers finds 6,539 covered pixels and 3,790 pixels
with at least one channel changed by more than three, with exactly
equal silhouette masks and primitive/draw counts in eight views,
exact cached repeat reads, and eight unchanged lower/card controls.
A temporary close scenic camera (not shipped) confirms that the
needle sprays look rounder rather than abruptly divided into light
and dark triangles. Its full capture changes 7,067 pixels by more
than three channel levels, 9,348 by any amount, mean absolute
.07394/255; the ordinary High gameplay capture is unchanged because
the visible conifers there use the independently baked atlas.

With impostors explicitly disabled to exercise the live meshes,
the same gameplay capture changes 1,274 pixels by more than three
channel values (2,366 any change); the final default build matches
the explicit rounded result exactly. Normal High, forced GLES2,
orbit, Medium/touch and software captures reproduce their prior
baseline bytes. The strict C++17 build, 37 native UBSan invocations,
two asset-copy checks, three direct actor/input/mesh checks and
eight JS tests plus legacy smoke pass.

In sixteen sequential 960x600 uncapped offscreen llvmpipe route
runs (eight whole-render queries and eight selected vegetation
queries, four flat/four rounded per group in ABBA/BAAB order,
30 warmup/120 recorded frames, impostors disabled), every run has
the identical submitted-count digest 15878296805146209741, camera
and light actor indices 2,607,720 each, peak woodland 52 instances,
6,520 triangles and five draws, 11,952 total instance bytes, 119/120
completed queries and the same final simulation state.
Whole loop mean of the four runs per path is 46.888 vs 46.156 ms
(flat vs rounded), GPU whole-render mean 46.250 vs 45.421 ms, and
mesh CPU 3.016 vs 2.456 ms. Selected vegetation-plus-woodland query
means are 5.216 vs 2.906 ms; the full-loop means during that
diagnostic are 61.323 vs 45.573 ms. These software-driver timings
vary widely between runs and do not isolate cost or establish a
hardware speedup. Since rounded lighting shows a visible quality
gain with exactly the same draw/vertex/texture workload and no
measured consistent regression, it is enabled by default in the
compact High path. Use `--flat-conifers` for the old branch
lighting and `--rounded-conifers` to select the new version;
`--layered-conifers` and `--legacy-conifers` remain independent.
No physical device or 120 FPS claim is made.

### Jan 1: spread High meadow micro-patches

The placed High grass tufts previously concentrated most leaves
near a single root. Their bases left the ground looking like a
set of isolated tall spikes even when the anchor grid was dense.
The new spread template retains the four original curved core
strips exactly (36 vertices), but reallocates the remaining nine
triangles from three two-face ribbons and three fine wisps into
nine independently rooted peripheral leaves. Medium-height
outward leaves, lower oblique leaves between the fans and shorter
replanted wisps make a more varied base beneath the taller,
unchanged core. The blade normals are computed from each actual
triangle. Every new X/Z coordinate is a convex combination of
prior curved/fine points, and every new tip remains within the
original height envelope; the existing instance positions, sizes,
colors, patches, bounds, LOD policies and source layouts therefore
need no changes. There are still exactly 21 triangles and 63
vertices per High tuft, four triangles in Low, and identical
instance records, shader operations, texture bindings and draws.

Native UBSan tests verify 13 distinct leaves rather than ten.
The mean local radius of root vertices increases from .08725 to
.14870, with unchanged core, lower, legacy and opt-out geometry.
Across twelve orthographic views at varying elevations/yaws,
union coverage is 28,855 vs 27,883 sampled pixels (96.63% of
previous), while the lower band rises from 10,105 to 13,355
(+32.16%). All spread vertices in all 11,035 tested instances
stay inside the existing conservative wind-expanded nominal and
seamless patch bounds and the original field margins. The 45
camera/preset selection test maintains the original anchors,
prefixes and conservative culling.

The actual High instanced readback uses the same camera, yaw,
wind states, instances, lighting and 21-triangle buffers for
both Fine and Spread. Across eight views, coverage increases
from 6,179 to 6,295 pixels, basal region coverage from 1,959 to
2,987 (+52.48%), 3,082 mask differences and 593 changes at
commonly covered pixels. Existing lit/unlit comparison still
has no silhouette differences and cached wind redraws pass.
Ordinary High gameplay capture changes 13,596 pixels by more
than three channel values (14,256 any difference; mean absolute
.77913/255). The visible grass feet are fuller and more varied
without changing the number of plants or gameplay.
A temporary near-ground preview camera (not shipped) magnifies
the more varied, lower, independently planted leaves; its A/B
capture changes 79,007 pixels above the same threshold
(84,242 any, mean 4.49586/255). The fixed gameplay camera and
simulation logic remain unchanged.

Actual High spread captures are byte-identical on GLES3,
forced GLES2 and no-culling; Medium/touch and software fallback
remain byte-identical to main. Disabling dense instancing or
selecting legacy tufts preserves the corresponding exact
images regardless of this option. The strict C++17 build,
37 native UBSan invocations (including the conservative
spread bounds), two copied-asset checks, three direct
actor/input/mesh checks, eight JS tests and legacy smoke pass.

Twenty-four sequential 960x600 uncapped offscreen llvmpipe
route runs (three groups of eight, ABBA/BAAB and reverse order,
30 warmup/120 recorded frames) all retain submitted-count
digest 7208347505245228131, camera/light actor indices
2,607,720 each, grass peak 2,477 instances / 24,800 triangles /
79,264 instance upload bytes / two draws, 4,295,680 total
uploaded bytes with 93 upload/147 cache-reuse draws, 119/120
completed queries and identical final gameplay state.

| Four-run mean per path, ms | Fine | Spread |
| --- | ---: | ---: |
| Initial whole loop | 51.331 | 56.916 |
| Initial GPU whole-render | 50.410 | 56.095 |
| Initial mesh CPU | 2.453 | 2.502 |
| Reverse-order retest whole loop | 63.089 | 66.605 |
| Retest GPU whole-render | 61.959 | 65.483 |
| Retest mesh CPU | 2.170 | 2.646 |
| Selected dense-grass GPU interval | 3.797 | 3.996 |
| Whole loop during selected diagnostics | 54.651 | 55.339 |

The driver/host measurements vary substantially; they do not
isolate shader cost or establish a physical-device regression.
Even so, despite the fixed triangle/instance budget, the two
whole-render sets and the selected interval were slower on
average. Adding visibly more basal coverage can increase
fragment work, so retain this as an **opt-in High visual option**
(`--spread-meadow`) and keep the prior Fine default
(`--legacy-meadow-spread`). No claim of 120 FPS or physical
GPU performance.

### Jan 1: composite turf and leaf-litter ground material

The old mossy Ground037 base looked like a relatively bare
surface beneath the original three-dimensional grass. An art
comparison retained the exact camera and geometry while
testing a dense CC0 lawn and a composite of lawn with periodic
leaf-litter islands. The latter was chosen because it resolves
individual ground-level grass fragments close to the camera
without turning the field into a uniform manicured lawn.

The new material is prepared offline from verified ambientCG
Grass004 and Poly Haven Leafy Grass image maps (see the
[asset provenance and reproduction instructions](../engine/assets/README.md)).
The periodic 2.1 m tile uses a mean litter blend weight of
.2441, with independent linear-light albedo grade and blended
normal/roughness/AO. Its mean 8-bit RGB is 141.67/143.65/77.39,
versus 154.72/149.36/91.12 for Ground037; its per-channel
standard deviation is 18.48/17.45/15.45. The two raw sources
have different physical tile sizes, and the chosen repeat is
an intentional artistic rescaling rather than original source
metric fidelity.

The derivative remains exactly 458,764 bytes and 256² texels.
Only the selected single material is loaded/uploaded; the
original shader still uses the same RGB/AO and normal XY
samplers, existing mip chain, faded broad color and relief
math. No new runtime samples, draw passes, per-instance data,
terrain geometry or navigation. The old material is bundled for
explicit opt-out and fallback, not as an additional simultaneous
GPU allocation. Two independent offline preparations matched
byte-for-byte. Native validation confirms 65,536 changed RGB
texels, 65,517 changed normal XY texels and 65,503 changed AO
texels; the packed procedural earth relief BA channels are
exact. The new tile's inter-edge mean differences are at most
1.15 times the equivalent ordinary adjacent-texel mean per
channel, and every encoded normal XY lies inside the unit
disk. Exact original/missing fallback selection is tested.

The fixed normal High gameplay A/B changes 126,335 pixels by
more than three channel values (178,546 any, mean absolute
1.78776/255), while the temporary, non-shipping close ground
camera changes 181,412 above three (217,418 any, mean
3.74394/255). The pure lawn comparison changed 132,976/185,068
pixels above three at the standard/close cameras; the selected
composite's more moderate color and irregular local litter
preserve the original meadow character.

The actual gravel-shoulder diagnostic formerly measured
only the red channel, making it unsuitable when a material
contains similar red but markedly different green and blue.
It now measures maximum RGB difference at both the affected
near strip and unaffected outer region, retaining the same
near threshold and strengthening the unchanged outer test.
The old reference has 630 near RGB changed pixels (343 red
only), the new composite has 653 (125 red only); far, Medium
and missing-road controls remain exact, as do the Earth and
masonry material tests. The actual terrain specialization
and meadow fading comparisons also pass.

The final actual High composite image is
`5be8e29170765a81c28a3a7d9c3d2a32ff4392261699c481178d98aacbb77624`
on GLES3 and forced GLES2. The original opt-out image
`133da982162cf53ba579b3fc86985654656c05e805bbd87d8941c0b20fef026e`
is reproduced when the composite file is removed or replaced
by invalid bytes. Both assets absent and both explicit
`--no-photo-meadow` controls produce exactly the same
procedural image. Medium/touch and SDL fallback reproduce
their prior exact bytes. The strict C++17 build, 38 native
UBSan invocations (including both real meadow assets and
selection/packing), two asset copy checks, three actor/input/
mesh direct checks and the eight JS tests and legacy smoke
all pass.

Twenty-four sequential 960x600 uncapped offscreen llvmpipe
route runs (eight whole-render and sixteen selected static
query runs, four per path in each ABBA/BAAB group, 30 warmup
and 120 recorded frames) retain the exact submitted-count
digest 7208347505245228131, camera/light actor indices
2,607,720 each, 119/120 query coverage and identical final
simulation state across both materials.

| Four-run means, ms | Ground037 | Turf |
| --- | ---: | ---: |
| Whole loop | 53.203 | 42.463 |
| Whole GPU query | 52.297 | 41.707 |
| Mesh CPU | 2.858 | 2.792 |
| Selected static opaque + rocks interval | 30.996 | 34.671 |
| Full loop during selected interval | 34.707 | 39.167 |
| Reverse-order selected static retest | 31.689 | 37.957 |
| Full loop during selected retest | 34.936 | 42.378 |

The route timing groups disagree and the selected interval
includes host scheduling. To check the texture cost more
tightly, a temporary same-process (not shipped) diagnostic
bound the two preuploaded texture pairs alternately against
the same actual terrain-specialized shader, identical
960x600 framebuffer, full-screen Grass quad, camera/light,
uniforms and sample coordinates. In each of three independent
runs it warmed both variants and alternated 16 ABBA/BAAB
blocks (32 timed completed draws per texture) at distances 6 m
and 24 m. GPU completion was explicitly synchronized for this
isolated wall-time diagnostic, **not** in the regular game or
route benchmark. Both material readbacks cover all 576,000
pixels exactly (no mask changes); 571,494 / 529,649 pixels
at the two distances change RGB by more than three.

Across the three diagnostic runs, means per draw are
16.302 vs 16.114 ms at 6 m, 15.491 vs 15.307 ms at 24 m,
old vs turf. Mean paired block differences are -.188 and
-.184 ms; individual block-median deltas vary (-.056 to
+.509 ms). These timings still describe software/host
execution, not device performance, and do not establish
a speedup. They show no consistent large isolated material
cost, while the full route does not show a consistent
regression. Because the new texture brings visible
near-ground fidelity at identical texture memory, shader
operations, geometry and draw workload, the composite is
the **default meadow material**, with
`--legacy-meadow-material` retaining the exact prior
visuals. No physical 120 FPS claim.

### Jan 1: original High grass with CC0 blade pigment

Actual close views showed the authored grass blades as uniform
green polygons even after the ground material and branch shapes
improved. The optional High pigment path applies the relative
longitudinal color of one verified source leaf interior from
Poly Haven's CC0 Grass Medium 02 image maps. The exact files,
source crop, deterministic offline rectification and license are
recorded in [the asset README](../engine/assets/README.md).
The original local mesh, blade frame lighting, instance RGB and
wind still determine all geometry, illumination and silhouette.
There is no alpha test, no added instance record, no added
triangle and no extra grass batch. The source is a small
32 × 128 RGB8 tile with a checked twelve-byte header
(12,300 bytes on disk); a single selected High UV stream adds
63 × 8 = 504 bytes of immutable vertex input. The optional
separate High program adds one mip-filtered pigment lookup
faded smoothly with depth 12–24 m. Low uses the prior program
and geometry and does not sample or bind the new UV stream.

The deterministic rectification encodes neutral pigment as 128
and preserves the leaf's local hue, translucent-looking vein
variation and tip weathering without replacing the original
world ecological palette. Its RGB values remain inside the
bounded decoder range; the file contains no coverage/alpha
data. Two independent preparations produced identical bytes.
The native test verifies 600 UV vertices across all sixteen
detailed/curved/fine/spread combinations, 256 exact shared
corners, nondegenerate UV triangles, exact root/tip parameter
anchors and unchanged geometry/normal/instance layouts.
The actual pigment map has 1,434 longitudinal and 974
transverse red-channel variations above three encoded values;
the loader rejects wrong magic, size, checksum and out-of-range
pigment values.

The actual High instancing diagnostic at four rotations and
two wind states covers 8,877 pixels, changing at least one RGB
channel by more than three in 4,866. The two programs have
exactly identical silhouette masks in all eight views and
every cached repeat matches; eight additional far-distance
fade controls are byte-identical. Existing untextured lighting
and geometry readbacks still run against their exact previous
program. An ordinary High gameplay capture changes 13,478
pixels by more than three channel levels (23,014 any, mean
.17891/255), and a temporary close scenic camera (not shipped)
changes 89,401 above three (161,711 any, mean 1.36034/255).
The latter shows naturally varying color across and along
the blade rather than a uniformly painted face.

Actual High photo blade captures are identical on GLES3 and
forced GLES2
(`9056682cf80a48fbca238d87a1d144db550a9dc25f17aa8d2e9732b45fd97918`).
The original material is reproduced exactly when the asset is
missing or corrupt; High without the optional pigment matches
the previous turf/material capture, and the no-dense-grass A/B,
Medium/touch and software fallback have exact original bytes.
The spread, legacy-tuft and legacy blade-light combinations
also pass all actual pigment mask, repeat and fade tests.
The strict C++17 build, 38 native UBSan invocations, two
copied-asset checks, three direct actor/input/mesh checks and
eight JS tests plus legacy smoke pass.

Sixteen sequential 960x600 uncapped offscreen llvmpipe route
runs (eight whole-render and eight selected grass query runs,
four per path per group in ABBA/BAAB order, 30 warmup/120
recorded frames) retain exact submitted digest
7208347505245228131, camera/light actor indices 2,607,720
each, grass peak 2,477 instances / 24,800 triangles / two
draws / 79,264 bytes peak instance upload, 4,295,680 total
upload bytes and 93 upload/147 reuse draws, 119/120 completed
queries and identical final gameplay state.

| Four-run mean per path, ms | Original blade | Photo pigment |
| --- | ---: | ---: |
| Whole loop | 57.770 | 53.135 |
| Whole GPU query | 56.603 | 52.394 |
| Mesh CPU | 2.431 | 2.541 |
| Selected dense-grass interval | 3.732 | 2.582 |
| Whole loop during selected interval | 46.304 | 38.224 |

Those route measurements vary greatly with software host
scheduling, and do not establish that the additional
fragment sample is free. A more tightly paired, temporary
same-process test (not shipped) alternated the two actual
grass programs with the same full 960x600 framebuffer,
actual near/ordinary selected instanced High and Low
geometry, wind phase, palette and cache. For each camera and
each of three independent runs it used 16 ABBA/BAAB blocks,
32 completed draws per path (after warmup), explicit
completion synchronization for this diagnostic only.
Ordinary view coverage is 43,299 pixels, 16,297 relit,
2,257 instances/21,234 triangles/two draws; close view
coverage 183,331, 101,342 relit, 2,354 instances/29,697
triangles/two draws. Both masks were exactly unchanged.
The old/new mean synchronized draw times across the three
runs are 6.861 vs 8.979 ms at the ordinary view and 12.018
vs 16.568 ms close. Individual paired block median deltas
are +.654 to +1.782 ms and +3.802 to +5.717 ms respectively.
This indicates a consistent cost in this controlled
software-renderer diagnostic, not a physical GPU rate.

The photo blade material is therefore **opt-in**
(`--photo-grass-blades`), retaining the fully untextured
default (`--legacy-grass-pigment`). Future work should bake
representative per-vertex pigment from the validated source
into the existing blade tint channel as a cheaper partial
approximation. No physical device or 120 FPS claim.

### Jan 1: zero-extra-sample baked grass pigment

The preceding full blade material added an optional texture
sample, a second grass program and a UV stream. Its paired
software draw diagnostic showed a consistent increased cost,
especially in the near-ground view. This cheaper partial
approximation uses the same verified source tile at static
template construction time only. Sample each authored blade
corner with a clamped texel-centered bilinear lookup; turn the
source RGB into a bounded weighted scalar (25/65/10 red,
green, blue), then normalize the samples to a mean of one
over that individual blade, weighted by the triangle area.
Apply 80% of the normalized variation through the existing
blade tint scalar. The per-blade area normalization preserves
its mean palette rather than simply making the whole High
tier brighter, limiting a brightness discontinuity when
changing LOD. Texture-level hues and fine veins are not
reconstructed by this approximation.

This changes *only* the selected High static vertex tint
values. The 28-byte blade vertex layout, existing vertex
and fragment shader, all positions, normals, instance
placement and palette, wind, LOD/culling and draw counts
remain exact. No extra texture is uploaded, no extra
attribute, shader or sampler is used for baked grass, and
there is no runtime per-frame bake. The previous full photo
and untextured options are independent exclusive choices;
the latter uses `--legacy-grass-pigment`, full photo
`--photo-grass-blades`, and baked `--baked-grass-pigment`.
When legacy unlit grass is selected the scalar cannot alter
its original program, so the bake is disabled. Missing or
invalid source data retain the prior material.

Across all supported High geometry variants, native UBSan
validation observes 504 relit vertices, 65 independently
normalized blades and 256 identical shared-corner values.
Maximum measured area-weighted mean multiplier error is
7.98e-8; observed multipliers are .85029 to 1.175. Neutral
and absent source, Low and all original geometry bytes stay
exact. The original separate grass lighting/shape tests
temporarily use the exact unbaked reference buffer when
baking is selected, so they continue to isolate their
previous tests rather than conflating pigment and geometry.

Actual same-shader High instanced reads of the selected
baked buffer vs the original cover 8,877 pixels in eight
rotation/wind tests, changing 5,168 by more than three
channel levels, with exactly unchanged silhouette masks,
eight identical cached repeats and eight exact Low controls.
Full photo pigment remains the prior independent image
(4,866 changed pixels in its corresponding diagnostic).
The ordinary High input route changes 11,826 pixels above
three levels (22,442 any; mean absolute .11074/255).
A temporary close camera (not shipped) changes 88,224 above
three (157,663 any; mean .90902/255). This recovers a
visible smoother brightness variation in the blades
without the full photo program's expensive per-fragment
detail; it is not a byte-perfect reconstruction of that
shader's image.

The baked High image
`c4c0e14eac12fce5e2e590457c04e82d975f2faf343d969e1f2ed1aff8108af1`
matches on GLES3 and forced GLES2 and for the no-flag candidate.
The untextured control/missing/corrupt source reproduces
`5be8e29170765a81c28a3a7d9c3d2a32ff4392261699c481178d98aacbb77624`;
selecting full photo after baked reproduces prior
`9056682cf80a48fbca238d87a1d144db550a9dc25f17aa8d2e9732b45fd97918`
without double pigmentation. The no-dense-grass path is exact
relative to its previous reference, and the legacy unlit
baked/unbaked images are byte-identical. Medium/touch and SDL
fallback retain their prior captures. The actual spread and
legacy tuft combinations pass pigment masks, repeats and Low
controls. Strict C++17, 38 native UBSan invocations, two asset
copies, three direct actor/input/mesh checks, eight JS tests
and legacy smoke pass.

Sixteen sequential 960x600 uncapped offscreen llvmpipe
route runs (eight whole-render and eight selected dense-grass
query runs, four per path per ABBA/BAAB group, 30 warmup and
120 recorded frames) have identical submitted-count digest
7208347505245228131, camera/light actor indices 2,607,720
each, grass peaks 2,477 instances / 24,800 triangles / two
draws / 79,264 upload bytes, 4,295,680 total instance upload
bytes and 93 upload/147 cache-reuse draws, 119/120 completed
queries and identical final route state.

| Four-run mean per path, ms | Original | Baked |
| --- | ---: | ---: |
| Whole loop | 46.126 | 48.502 |
| Whole GPU query | 44.880 | 47.758 |
| Mesh CPU | 2.739 | 2.780 |
| Selected dense-grass GPU interval | 2.861 | 2.082 |
| Whole loop during selected interval | 45.423 | 41.122 |

Whole-route and selected-pass software timings are highly
variable and disagree. To isolate the actual changed data,
a temporary same-process diagnostic (not shipped) used the
same two ordinary/close scene cameras, actual selected High
and Low geometry, instance cache, framebuffer and uniforms
as the preceding photo-pigment timing study. Only the High
VBO was swapped between the original and baked tint data;
the same program was used in both cases. Three independent
runs each alternated 16 ABBA/BAAB blocks (32 completed
synchronized draws per path and camera after warmup). The
ordinary view covers exactly 43,299 pixels, with 14,511 relit,
2,257 instances / 21,234 triangles / two draws, while the
close view covers exactly 183,331 pixels, with 101,902 relit,
2,354 instances / 29,697 triangles / two draws. Both masks
are exactly equal.

Old/baked mean synchronized draw times of 5.012/4.910 ms
(ordinary) and 9.180/9.271 ms (close) yield average paired
block deltas of -.102 and +.092 ms, respectively. Individual
paired block medians range +.029 to +.215 ms ordinary and
-.400 to +.264 ms close. This contrasts with the preceding
extra-sample photo option's consistent added synchronized
cost. It does not demonstrate hardware performance or a
measurable speedup. The source-driven baked approximation
is now the **default High blade pigment** because the visible
improvement has exactly the old runtime shader, input layout,
memory, coverage and draw workload and no consistent large
isolated cost. The full photo detail is still explicitly
opt-in, and `--legacy-grass-pigment` reproduces the prior
untextured material. No physical 120 FPS claim.

### Optional 2048 light-map resolution (High only)

`--high-shadow-resolution` opts into a 2048 × 2048 packed-light
texture and depth attachment at the existing detailed tier. The
standard 1024 × 1024 High and 512 × 512 reduced-detail maps remain
the default; the latter and shadows-off behavior are unchanged by
the option. `--standard-shadow-resolution` restores the original path.
The option queries both texture and renderbuffer limits once and
declines unsupported sizes; a failed optional allocation frees
its target and retries 1024. If the standard allocation fails,
the existing unshadowed rendering fallback still applies.
Actual out-of-memory hardware was not reproduced.

Light projection, receiver bias, mesh, shadow filters, shader
samples and draw counts are unchanged. Texel spacing is halved
under the same projection, yielding somewhat sharper ground
contact and silhouette edges at a greater memory/bandwidth cost.
An RGBA8 + depth16 target has a nominal 24 MiB payload vs 6 MiB;
with the same-size retained static layer the nominal total is
48 MiB vs 12 MiB, excluding driver overhead. The existing
size/key-specific cache and partial restore invalidate correctly
when the resolution changes.

At 960 × 600 in actual Mesa GLES, standard wide output is
byte-for-byte identical to the previous commit's screenshot;
standard close is also identical. High changes 8,995 wide and
6,649 close pixels, of which 7,412 and 5,185 differ by more than
three channel values. GLES3 vs forced GLES2 High wide and High
with partial restore are byte-identical. The native smoke checks
actual map dimensions when tiers/shadows toggle, including the
85% touch route, and the standalone static color/depth
restoration/key/resize readback passes. Strict C++17 build,
native regressions, eight JS unit regressions and JS simulation,
SDL fallback, input and mesh/cache checks also pass.

Matched ABBA runs (120 frames after 30 warmup, 960 × 600,
uncapped; Mesa llvmpipe software-only) used the same submitted
count digests and identical route final states. Both modes
updated 120 maps, copied 120 retained regions, submitted zero
extra static caster vertices and completed 119/120 GPU queries.
The partial restore totals were 4,261,473 standard vs 16,218,319
High color+depth texels per route. Mean loop times averaged over
the two runs per mode:

| Camera | Standard | 2048 |
| --- | ---: | ---: |
| Wide | 31.098 ms | 34.628 ms |
| Close | 34.587 ms | 34.235 ms |

Software measurement variability prevents interpreting the close
result as a speedup; the wide route and larger memory/restore
work favor the original default. This option is deliberately
not adopted automatically, and no physical-device 120 FPS or
AAA fidelity claim is supported.

### Pigmented and prebuilt boar torso

The natural boar's longitudinal body now reuses four tiny local
sculpts (Low/High and brown/red variants). They are generated once
from the original profile contour with its actual positions,
analytic normals, UVs, collapsed poles, and topology. Every pose
still applies its original yaw, bob, translation, and size. The
intrinsic coat pigment layers a warmer ochre flank over the dark
dorsal saddle and a restrained cooler underside; the belly and
neck transitions remain smooth and the seam/poles agree.
The old natural profile is retained for exact comparison, and the
legacy non-natural model is unchanged.

This replaces per-body construction of the profile normals, colors
and topology with the already used sculpt placement path; the
same 56/88 vertices and 72/120 triangles are submitted per
Low/High body. Four templates add roughly 15 KiB of local CPU
geometry/pigment payload, excluding allocator overhead; no extra
GPU vertex, shader sample, texture, shadow caster or draw.
A 64-pair actual pose/tier regression verifies 1,456 recolored
vertices with exactly equal positions, normals, UVs, topology,
unrelated materials, and SDL/indexed pigment and geometry parity.

Actual 960 × 600 standard-shadow captures have 3,118 (wide) and
3,741 (close) changed pixels, including 1,944 and 2,469 with a
channel change over three. Inspection shows a warmer, more
legible body flank while the silhouette and lighting remain
unchanged. GLES3 and forced GLES2 wide rendering are byte-exact.
Native strict C++17 build, regression tests, eight JS tests,
title/solo/combat, touch, SDL fallback, input, mesh and cache
smokes passed.

The temporary same-process body-only CPU timing harness (not
shipped) alternated 24 ABBA/BAAB blocks per tier, 4,096 builds
per sample, after warmup, with pre-reserved vectors and mixed
variant, bob, size and yaw. All 24 paired block means per tier
favored the baked body. Mean old/new local construction cost:

| Tier | Original | Prebuilt |
| --- | ---: | ---: |
| Low | 2.118 µs | 0.728 µs |
| High | 3.275 µs | 1.178 µs |

These are isolated CPU timings, not a whole-game speedup claim.
Four 1,024-pose full actor mesh runs had identical geometry
digests and counts; average old/new low medians were .0794/.0737
ms, high .1405/.1349 ms, while variable High means were
.1649/.1881 ms. Matched software-GLES wide and close ABBA
routes (120 frames, 30 warmup) retained the same submitted-count
digests, shadow updates, and route final state. Average loop times
were 34.415/27.964 ms wide and 32.236/29.776 ms close, but
software timing variability does not establish a causal
whole-game gain. The new coat is the natural model default
because its local construction cost is consistently lower,
geometry is exact and intrinsic pigmentation improves.
No physical-device FPS or AAA equivalence claim.

### Continuous wild boar neck and torso

The two intersecting natural boar head/body profiles are now
one closed longitudinal contour. Eleven prebuilt rings replace
the former fifteen rings and their interior caps. The authored
rump, shoulder hump, cheek and muzzle cross sections remain
the basis of the shape; one new transition joins the shoulder
to the cheek instead of dark overlapping collar surfaces.
The ochre flank/dorsal pigment is carried through the neck with
a continuous UV along the connected body. Existing bristle
footprints follow the new dorsal edge, and the conforming eye
patches are generated against the actual connected mesh. Snout,
ears, eyes, tusks, articulated legs, hooves, pose and gameplay
rules remain independent. The non-natural legacy model remains
exactly unchanged.

Regression checks all four prebuilt contour templates for
welded manifold closure, opposite directed shared edges,
continuous seam, nondegenerate winding and exact cheek/muzzle
cross-sections to float tolerance. Across 32 natural plus
32 legacy pose/tier comparisons the independent appendages are
byte-exact except the attached bristle anchors; SDL and indexed
actual positions and pigment agree. The natural model removes
40 triangles / 44 vertices per full boar and 24 triangles /
28 vertices per low-detail boar, including the fixed light
representation; the static prebuilt profile does not add
a shader or texture lookup. Prior coat and eye/leg/cache tests
remain active.

Actual 960 × 600 captures show a substantially cleaner shoulder-
to-cheek silhouette and remove the dark collar-like overlap.
Versus the previous natural model, 4,448 wide and 5,363 close
pixels change (2,763 and 3,695 above three channel values).
GLES3 and forced GLES2 wide output are byte-exact. Strict C++17,
native/JS regression, actual title-to-game/combat, touch,
software fallback, input/cache and mesh smokes pass.

At 960 × 600, repeated ABBA wide/close routes (120 frames after
30 warmup, uncapped Mesa llvmpipe) have identical final simulation
state and shadow update count. The summed camera/light indices
are 2,607,720/2,607,720 before and 2,568,360/2,568,360 after in
wide view; 3,159,960/2,607,720 and 3,120,600/2,568,360 in close
view. That is 39,360 fewer submitted indices per route per pass.
Full actor 1,024-pose cache timings averaged over four measured
runs show the following means/medians (ms):

| Tier | Old mean / median | New mean / median |
| --- | ---: | ---: |
| Low | .0795 / .0729 | .0854 / .0695 |
| High | .1714 / .1313 | .1497 / .1263 |

Whole-loop averages were 31.891/30.231 ms (wide) and
27.970/28.873 ms (close); mesh CPU means 3.276/2.370 and
3.188/2.592 ms, respectively. Software timing is variable and
does not establish physical-frame-rate gain. Reduced geometry,
the prebuilt contour, consistent pose validity, and the visible
continuous neck favor the connected natural model as default.
No AAA or physical 120 FPS claim.

### Tucked boar shoulder and thigh profiles

The natural boar's formerly prominent pale, rounded upper-leg
caps are now anatomically tapered foreleg/thigh meshes. A
proximal inset sits beneath the connected torso and smooths the
flank-to-leg transition, while the knee remains tightly
overlapped with the existing lower segment and the pigment
darkens toward its fur. The original hip, knee, hoof, length,
ground contacts, pose and gameplay rules are not changed.
The new bone frame projects the actor's lateral axis onto
the perpendicular plane; this prevents the generic limb-basis
helper from reversing the inward direction on a near-horizontal
trot pose. Local shear normals account for the inset, and the
existing oriented sculpt path applies the current length
inverse-transpose and actor transform.

Sixteen small prebuilt variants cover drawing tiers, size,
fore/hind and left/right. The original five rings, 35/55
vertices and 36/60 triangles per low/high upper leg are
retained, with the skin texture, shader, light-map path and
draw count unchanged. The nominal local CPU template payload
is about 35 KiB, excluding allocator overhead. The original
legacy non-natural path is byte-exact. A 2,048-sample geometric
regression checks the actual connected torso intersection and
both closed segments at the knee across the full stride,
phase, size and tier grid. An additional 32 natural and
32 legacy pose/tier comparisons verify vertex/index counts,
unaffected materials, cache and SDL/indexed positions and
pigment. The previous gait/toe-contact, eye, and neck tests
also still pass.

Actual 960 × 600 screenshots change 403 wide and 545 close
pixels (371 and 468 above three channel values). The bright
shoulder circle is smaller and blends into the coat. GLES3
and forced GLES2 wide outputs are byte-identical. Strict
C++17 build, established native regression, eight JS tests,
actual title-to-solo/combat, touch, SDL fallback, actor cache,
input and mesh tests pass.

The temporary same-process isolated upper-leg timing harness
(not shipped) precomputed actual gait poses and alternated
24 ABBA/BAAB blocks of 4,096 upper-leg constructions per sample
after warmup. Mean old/new local time: 1.354/.894 µs Low
and 1.848/1.480 µs High. All 24 Low and 22/24 High paired
block means favored the inset path. Full 1,024-pose mesh
runs retained the exact same counts and had old/new mean
medians .0691/.0657 ms Low and .1246/.1206 ms High.
Matched whole-route software-GLES measurements preserve the
same submitted-count digests, camera/light indices, shadow
updates and final simulation state. Wide loop means were
36.550/37.015 ms and close 30.489/31.633 ms; timing scatter
does not demonstrate a whole-game speedup or a physical-device
regression. The new profiles are the natural model default
because the observed blend improves, topology/draw workload
is unchanged, geometric attachment checks pass and isolated
construction typically costs less. No physical 120 FPS or AAA claim.
