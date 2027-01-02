# Conservative grouped static visibility

The immutable static terrain already has a contiguous, validated
range list. Build small groups of eight consecutive range bounds
once for each of the four geometry variants (low, high, scanned
rock, rock+fern). Preserve exact buffer ordering and individual
leaf spans. A group's per-plane support minimum and maximum
conservatively enclose those of every leaf. A doubled, conservative
margin derived from the maximum absolute camera-relative
displacements protects clip boundaries. Entirely inside groups
emit one contiguous span; entirely outside groups skip all leaves.
For partly visible groups, the plane mask skips only planes where
all children are already safely inside, using the original leaf
support and original tolerance on remaining planes. Unknown,
unusable or extreme arithmetic falls back to the original test
or its fail-open behavior. No geometry, material, shadow, texture,
buffer, draw ordering, submitted triangle or LOD changes.

The strict C++17 UBSan visibility test checks 1,728 exact ordered
span comparisons over camera positions, yaw, viewport aspect
ratios, clip boundaries, invalid/extreme camera arithmetic and
disabled culling. Actual native static mesh tests exercise each of
four filtered variants at 72 views, verifying exact ordered spans
against the flat original and no-culling fallback, and the
existing independent triangle visibility checks.

The actual 288 views classified 143 groups fully inside, 6,568
outside and 7,257 partial. An opt-in diagnostic
`--gpu --smoke --static-cull-benchmark` precomputes those cameras
and runs 12 same-process alternating ABBA/BAAB blocks per
variant, 64 passes through 72 views per sample, timing only
span selection and checksumming the output. Latest flat/grouped
mean microseconds per view and paired blocks favoring grouped:

| Actual filtered variant | Flat | Grouped | Faster blocks |
|---|---:|---:|---:|
| Full high | 8.668 | 6.343 | 11/12 |
| Fern omitted | 7.974 | 6.286 | 10/12 |
| Rock omitted | 6.987 | 5.366 | 11/12 |
| Rock and fern omitted | 6.568 | 4.869 | 12/12 |

All checksums and exact spans match, demonstrating about 21–27%
lower isolated static cull selection CPU time on this machine.
This is a small CPU-stage improvement, not a whole-frame or
physical device speedup. Group metadata is CPU-only and bounded.

Actual 960x600 wide and close captures are byte-identical to
the immediate prior renderer. Native regression and eight JS
unit tests plus the JS simulation smoke pass, in addition to
fresh UBSan visibility coverage.
Forced GLES2 wide also exactly matches GLES3, and actual title
solo, close orbit, touch at render scale 85%, SDL fallback,
189 input-edge checks and 661 actor-cache comparisons pass.

Full uncapped software-GLES ABBA routes (960x600, 120 measured
frames + 30 warmup) retained exact submitted-count digests and
final simulation state. Prior/grouped average loop means were
27.683/28.937 ms wide and 27.776/29.197 ms close. The grouped whole-loop averages were slower. The difference is
much larger than the isolated microsecond selection change, and
variable software timing does not establish a causal regression
or a whole-frame speedup.
The grouped renderer is used by default because the exact
selection stage reliably costs less, with unchanged images,
submitted workload and GPU geometry. Physical device and
120 FPS qualification remain unverified.
