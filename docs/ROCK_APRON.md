# Local scenic rock aprons

The broad scenic terrain uses a stitched 4 m inner grid. Existing
boulder clusters are only about 1–2 m in radius; a triangle's original
corners can miss their base entirely, leaving them looking disconnected
from the soil. Add an original, visual-only soil/contact-ambient field
around the 42 established scenic boulder anchors. Use elliptical local
coordinates with the existing placement rotation. Blend weathered
mineral/soil tones and reduce diffuse sky visibility in the bounded
contact region. The direct shadow map remains unchanged. The field
is zero along the playable seam and outer terrain.

Where a triangle's original corners miss a significant contact, insert
at most one strictly interior vertex, selected from the centroid and
clamped barycentric projections of nearby anchors. Split it into three
coplanar triangles; keep all original triangle endpoints and edges
exact. Interpolate its actual height, previous vertex pigment, sky and
normal from the original face, rather than resampling or displacing
the hillside. The shader already normalizes the interpolated normal.
This preserves terrain height, collision, UV coordinate planes,
placement anchors, caster flags and the original stitched boundaries.
Shared original nodes receive the same deterministic field. No extra
shader sampler, texture, material, dynamic geometry or per-frame CPU
calculation; the modest additional geometry is built once.

The strict UBSan actual stitched landscape regression found 75 original
faces split into 225 triangles (2,238 total from 2,088), 315 changed
original corners, 224 diffuse sky changes, 6,174 exact unchanged
original corners, and 5,535 exact shared repeats. Maximum ground
and area errors 1.19e-6 m and 1.91e-6 square metres. The maximum
deviation in interpolated normal squared length is .00482, as expected
for linearly interpolated vertex normals; unchanged endpoints remain
identical. The actual world output regression across sky/no-sky
settings verifies 149 split faces, 584 changed faces and 26,078 exact
unaffected faces, max ground error 1.19e-6 m, unchanged caster flags and
UVs. Low, no-scenery and legacy scenery controls remain exact.

The exact preceding wide reference is restored by
`--legacy-rock-apron`; `--rock-apron` selects the new scenic apron.
Actual 960 × 600 wide and close views changed 8,923/13,954 pixels,
7,648/10,146 beyond three channel steps (maximum 50/35);
subtle soil and ambient contact appears around the existing rocks.
The forced GLES2 wide screenshot matches GLES3 byte-for-byte.
Strict C++17 client, 33 native regression executables (landscape
rebuilt with UBSan), eight Node tests, actual GLES3 reference/primary
wide and close, forced GLES2, touch and SDL software smoke passed.
The High scene indexed stream adds exactly 450 indices and 75
unique vertices, 5,100 bytes per corresponding immutable scene
buffer (4,200 vertex bytes plus 900 index bytes); the low scene
and shadow casters retain their original geometry.

The same-binary, 120 measured + 30 warm-up ABBA wide / BAAB close
routes retain identical final gameplay state and draw calls/spans,
actor counts, shadow-caster data, grass/rock/woodland instance data
and LOD. Static submitted vertex references (including other
unchanged scene geometry) increased 1,103,214 → 1,130,637 wide
and 1,027,206 → 1,048,146 close; the wide peak terrain submission
changed 3,384 → 3,624 with the same single terrain draw. Each
configuration's submitted-count digest was repeatable across its
two subruns. Selected static opaque + rocks elapsed query means
(reference/refined) 25.584/24.689 ms wide and 30.111/28.489 ms
close; full-loop means 27.989/26.802 and 33.168/33.052 ms.
This variable software-renderer observation is not evidence that
extra triangles are faster on physical GPUs. It shows no measured
regression on these controlled routes, and the localized visual
benefit and small fixed buffer cost justify adopting the apron as
default. Physical performance and visual fidelity targets remain
unmet.
