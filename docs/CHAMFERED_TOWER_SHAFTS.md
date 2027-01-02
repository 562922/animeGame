# Chamfered original field-test tower shafts

The original towers have continuous photo-masonry walls but sharp
box corners. On the High refined gate only, cut the four shaft
corners into diagonal cut-stone facets. They change the actual
silhouette and lighting, not a decal or an overlapping column.
All seven original photo panels remain vertical; the recessed
slit, its lining and aperture are byte-exact, and the overall
tower extent, trim, arch and gameplay collision are unchanged.
The small cut corners are visual only. Low and legacy-gate
geometry is exact.

Authoring keeps each 22-quad shaft closed. In the render/caster
stream omit its six buried upper and lower cap quads at the
existing plinth/cornice joins. The newly exposed triangular
cornice soffits are explicitly closed with precisely shared
bevel-edge endpoints, avoiding new underside gaps. The plinth
already has its full top. The final scene adds only 16 triangles
across both shafts compared with the former renderer (the
first closed-cap prototype added 32). No new material class,
texture, shader, pass or per-frame authoring work.

Strict UBSan checks 44 closed authoring quads, exact shared
edges, 12 buried caps, eight diagonal faces, eight downward
corner closures with the exact cut-corner area, unchanged slit
and 84 photo-face references. Actual client regression verifies
the two changed shafts, 13,166 exact other triangles, same
84 photo references, and the lower/legacy controls. Existing
48/84 photo range, mesh, culling and shadow regressions continue
to pass. Strict C++17, 33 native tests, eight JS tests,
simulation smoke, GLES3 title/solo/gameplay and close orbit,
forced GLES2, touch 85% and SDL software all pass.

Actual 960×600 wide image changes 3,266 pixels (2,918 beyond
three channel steps, max 104) around the two tower faces and
their silhouettes; the closed-cap prototype, cap-omitted
intermediate and final corrected shoulder geometry produce the
same wide image. Close view faces away from the gateway and
remains byte-exact. Forced GLES2 wide matches GLES3 exactly;
`--legacy-shafts` restores the previous revision, and
`--chamfered-shafts` selects the new default.

Each corresponding immutable High scene adds 44 unique
vertices and 48 indices, 2,560 bytes. The corresponding packed
caster buffers add 24 unique positions and 48 indices, 384
bytes. Same-binary ABBA/BAAB matched 960×600 software-GLES
routes (120 measured +30 warmup, 119 valid queries/run) preserve
static span/API draw counts, actors, vegetation, and final
simulation state. Submitted static corners over the route
increase 1,130,637→1,136,397 wide and 1,048,146→1,053,882 close
(about 0.5%). Average per-run means, reference/new:

| Measurement | Wide (ms) | Close (ms) |
| --- | ---: | ---: |
| Static opaque + rocks selected pass | 32.859 / 29.240 | 25.267 / 26.054 |
| Full loop cadence | 36.809 / 32.247 | 28.024 / 28.422 |

The initial all-cap version was slower in both wide runs;
eliminating buried caps reduced the submitted references without
altering pixels. Final software timings favor wide, while close
averages are slightly slower and individual runs overlap. No
isolated ALU, universal speedup or physical 120 Hz qualification
is claimed. Retain the small final visual improvement at High,
with the reference switch available for device profiling.
