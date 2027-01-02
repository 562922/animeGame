# Scanned rock silhouette families (original scenic arrangement)

The optional High-detail scanned CC0 rock path had one uniform-scale
silhouette at all 78 placements. A seeded aspect/height deformation
reuses each instance's existing sine and cosine as deterministic shape
channels: local X/Z factors are complementary in [0.8, 1.2], while
height ranges from 0.66 to 1.16. The same factors apply to all three
60/260/800-triangle LOD templates, culling bounds and baked rock
shadow caster positions. No placement center, encounter, physics,
playable extent or terrain is changed. The normal is transformed by
the positive diagonal matrix's cofactor (proportional to its inverse
transpose), and the tangent by the actual shape matrix; the existing
fragment normalization and orthogonalization reconstruct its frame.
There is no extra texture, attribute, instance byte, template, render
pass or draw call. Projected LOD and visibility can still change
because the conservative bounds reflect the actual silhouette.
The original uniform shader compiles separately. Forest/fern users
of the 24-byte base instance and the original procedural rock fallback
remain unaffected.

A fresh strict C++17 UBSan test validates 262,080 deformed corners and
tangent frames across all 78 placements and all LODs, exact instance
bytes, repeated bounds, fixed centers and clearance from the road
and playable boundary. Fresh fern/forest tests and the existing
native regression and eight JS unit tests pass. An actual 192x192
GLES readback compares both shader variants using one cached pair of
instances, 352 changed silhouette pixels and zero extra upload
bytes; textured relief and repeat readback remain valid.

The 960x600 wide and close uniform captures are byte-for-byte equal
to the prior renderer. With `--varied-rocks`, 5,369 wide and 7,570
close pixels change (4,282/5,865 above three channel values), localized
to rocks and their ground contacts. This creates divergent silhouettes
and broken profiles rather than simply repeating the same scan.
Use `--uniform-rocks` to retain the original default.
The varied wide output is also byte-identical in the tested Mesa
GLES3 and forced GLES2 contexts, with the scanned rock path confirmed
active. This is software-rendering evidence, not a physical device
or 120 FPS qualification.
Actual title-to-solo/render/combat, close-orbit, touch 85%, software
fallback, 189 input-edge checks and 661 actor-cache comparisons pass.

Two alternating 120-frame route measurements per mode (30 warmup,
960x600, uncapped, VSync off) yielded uniform/varied average loop
means of 40.229/31.741 ms wide and 36.045/37.618 ms close. Peak
rock triangles were 3,120/3,120 wide and 2,740/2,940 close.
Rock instance uploads were 6,936/6,168 bytes wide and 3,504/3,168
bytes close in both repetitions. Each mode was internally
deterministic, with the same final simulation state. The changed
projected rock LOD/visibility gives distinct submitted-count
digests between modes. Timing is variable on Mesa software rendering
and these are not matched-count physical-device results. Keep the
appearance option opt-in pending physical hardware or better
matched-workload evidence, rather than increasing the default
close-view workload.
