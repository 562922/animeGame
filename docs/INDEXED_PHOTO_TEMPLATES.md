# Exact indexed scanned rock and fern templates

The validated scanned-rock and photo-fern assets currently carry
expanded triangles. Deduplicate only complete bit-identical vertex
records, preserving every normal, tangent, handedness, UV, signed
zero, seam and first-occurrence triangle order. A bounded startup
pack uses unsigned-short elements. The original asset remains
unchanged for CPU placement, contact pigment, LOD and caster
construction. A template with no memory saving, missing indexed
instancing entry point or unsuccessful optional upload uses the
original expanded array VBO. The draw paths use the same advertised
GLES3/EXT/ANGLE instancing contract already used for grass and
restore the element buffer and divisors. No extra draw, triangle,
instance, shader, texture, material, or dynamic upload.

The compact template replaces the expanded GPU VBO; only GPU
smoke creates temporary expanded comparisons. Actual asset tiers:

| Asset | Expanded corners | Unique records | GPU template bytes before / after |
| --- | --- | --- | ---: |
| Rock | 180 / 780 / 2,400 | 130 / 435 / 967 | 161,280 / 80,256 |
| Fern | 300 / 777 / 300 / 777 | 104 / 215 / 106 / 214 | 68,928 / 24,756 |

Combined immutable template storage drops from 230,208 to
105,012 bytes (54.4% lower, 125,196 bytes saved). The exact
native UBSan cases prove first-use index order, attribute seams
including signed zero, invalid/nonfinite/oversized/no-saving
controls, and all seven real templates using byte comparisons.

Actual GPU A/B at all three rock and four fern tiers, four
yaw cases, two relief/atmosphere modes, and cached repeats:
24 rock pairs (11,888 covered pixels) and 32 fern pairs (9,704
covered pixels) are byte-exact on tested GLES3 and forced GLES2
EXT. Varied rock geometry with baked contact pigment also passes
(12,490 covered rock pixels). Existing photo placement, relief,
cutout/cached redraw, all actor/terrain/shadow regressions,
strict C++17, 33 native executables, eight JS tests and simulation,
wide/close title/solo/combat, touch 85% and software all pass.
Actual wide/close and GLES2 route screenshots match the previous
revision byte-for-byte.

Same-binary matched uncapped software-GLES 960×600 routes
(120 measured +30 warmup, 119 valid selected-pass queries/run).
Both indexed and expanded versions submit identical triangles,
draws, instance data/cache decisions and final simulation state,
with exact submitted-count digests. Rock High/Medium/Low
distinct per-instance template input proxy across the wide and
close routes drops 827,280→503,925 and 861,180→515,575
(39.1%/40.1% fewer), with 240 indexed draws each route. Fern
drops 480,729→158,195 and 368,229→118,732 (67.1%/67.8% fewer),
with 360/373 indexed draws. These are distinct referenced
records, not a hardware shader-invocation counter.

Mean of per-run selected-pass means, array/indexed:

| Pass | Wide (ms) | Close (ms) |
| --- | ---: | ---: |
| Static opaque + rocks (initial ABBA/BAAB) | 27.436 / 27.837 | 27.145 / 33.377 |
| Static opaque + rocks (additional close ABBA) | — | 28.623 / 26.727 |
| Leaves + ferns | 2.148 / 1.928 | 2.018 / 1.024 |

The initial close indexed static run includes a driver-stall
outlier, and combined close static means are 27.884/30.052 ms.
The additional close comparison favors indexing. Wide static
mean-of-medians is 26.287/26.038 ms; leaves + ferns mean-of-
medians is .651/.448 wide and .688/.624 close. Mixed static
timing does not prove a speedup or stable causal regression;
selected passes include other work and scheduling overhead.
Enable the exact indexed templates by default for the verified
storage/input reduction and favorable or mixed timing. Use
`--array-photo-templates` for the reference, or
`--array-rock-templates` / `--array-fern-templates` independently.
`--indexed-photo-templates` restores both indexed paths.
No physical 120 Hz qualification is claimed.
