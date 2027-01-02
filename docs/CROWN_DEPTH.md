# Baked diffuse crown depth

The original broadleaf tree kit has six principal crown ellipsoids, plus
smaller secondary lobes, foliage fringes and leaf cards. Previously, each
lobe had independent foliage coloring with a local height gradient, but
no relationship to neighboring crowns. Estimate diffuse sky obstruction
from the relative ellipsoid centers and radii. Only the six principal
lobes contribute obstruction, so the solid/airy and High/Low/Distant
representations use the same sources, independent of small-lobe detail.
Every lobe receives a bounded, cool pigment adjustment; its original
canopy faces, fringe and cards use the same adjustment. The product of
the remaining sky fractions gives a bounded approximation to ambient
exposure, not a physical ambient-occlusion solver or baked direct
sunlight/shadow map. Existing per-lobe height tone and seeded variation
remain.

The calculation runs once at tree construction. It changes RGB only;
positions, normals, UVs, per-triangle material and casting flags,
coverage, draw ranges, shader sources, texture lookups, and simulation
remain unchanged. The optional C++ bake parameter provides a reference
for regression tests; the refined pigment is the normal authored mesh.
The baked natural broadleaf forest impostor also receives the refined
pigment, with identical alpha and normal texels. Legacy forest atlases
and conifers are untouched. The ordinary distant forest templates use
their existing independent foliage generator. No new asset or live
rendering pass is required.

The strict UBSan organic-tree test compares actual mesh and card output
for seven seeds, all three LODs, and airy/solid variants. It checks 18,396
opaque foliage faces, 5,544 card faces and 7,504 exact wood faces, with
12,453 pigment changes (maximum channel difference 34); all remaining
face data is exact. Synthetic covered, isolated, lateral and remote
lobes check bounded sky occlusion; secondary lobes cannot affect
principal colors. Pre-existing card ranges remain intact.

The actual natural forest atlas test compares the 64- and 128-pixel
directional bakes. Changed broadleaf RGB texels: 3,468 / 12,997, maximum
channel difference 13 / 14. Coverage, every normal texel, extents,
conifer texels and texture size remain exact. The previous forest
template, deterministic atlas, LOD, atlas-band, and mip tests pass.

Strict native client, 33 native regression executables (affected
modules rebuilt with UBSan), eight Node tests, and actual GLES 3.2
wide/close, forced GLES 2.0 wide, touch and SDL software entry smoke
all passed. Actual 960 × 600 wide/close screenshots changed
31,542 / 44,716 pixels, with 23,109 / 26,648 differing by more than
three channel steps (maximum 36 / 35). Every changed channel was
darker; no new silhouettes or screen-space effect. The wide GLES2
screenshot matched GLES3 byte-for-byte. Compared with the reference,
the indexed airy foliage buffer stores 58,725 instead of 58,803
unique vertices (4,368 bytes less); its 78,348 indices and all
other static vertex counts stay the same. This small color
quantization benefit is not a new draw-time compression scheme.

Offscreen llvmpipe ABBA (wide) and BAAB (close), 120 measured
frames and 30 warm-up per run, show identical submitted-count
digests (17420518735173283832 wide, 2213164039678448480 close) and
identical completed route state. Mean selected opaque vegetation +
woodland pass (reference/refined) was 1.316 / 1.317 ms wide and
1.510 / 0.960 ms close; mean full-loop cadence was 30.764 / 29.209
ms wide and 30.302 / 27.188 ms close. These short variable
software-driver measurements do not establish physical FPS or a
hardware speedup. The unchanged draw/sample workload, exact control
geometry/coverage, and modest visual gain justify the default.
