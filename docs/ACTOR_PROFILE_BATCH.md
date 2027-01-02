# Bounded ring-grid index assembly

Actor profiles use a regular longitudinal ring grid, including a
duplicated seam vertex. A collapsed ring suppresses its associated
triangle, while the neighboring ring can still emit its original
triangle. Previously every such face separately invoked the checked
single-face builder.

The indexed path now validates the whole contiguous ring domain against
the vertex count and the 16-bit index capacity, counts the emitted faces,
resizes once, then writes the same ordered triangles directly. The
interior two-face and one-sided pole cases use separate loops. The
maximum index follows from the grid bounds, rather than three repeated
checks for every face. Invalid dimensions or bounds fail before writing;
a fully collapsed grid emits nothing. CPU triangles, vertices, normals,
UVs, attributes, shadow casters, and mesh layout retain their existing
construction and order.

The regression tests compare 2,268 exact masks/sectors/base offsets,
including every mask for two through seven rings, 6/10/12 sectors and
a grid reaching index 65,535. Invalid dimensions and out-of-range
bases preserve the previous index stream. The old checked single-face
method remains for independently authored triangles.

The existing optional actor face timing diagnostic also compares
representative authored player/boar profile grids in both sector tiers,
using 12 counterbalanced ABBA/BAAB blocks of 1,000 repetitions and
changing base offsets. Complete streams match at several offsets and
timed digests must match. This is isolated index generation, not a
measurement of a complete game frame.

Measured on the development VM:

| Representative grid set | Prior median | Batch median |
| --- | ---: | ---: |
| Low: 392 vertices, 1,296 indices | 2.023 us | 0.367 us |
| High: 660 vertices, 2,328 indices | 4.120 us | 0.695 us |

The isolated index stage is approximately 82–83% shorter in these
counterbalanced comparisons; both timed digests match. Across four
headless client mesh-benchmark executions ordered ABBA (2,400
measured poses per sub-run), average medians of the existing cached
profile path are 0.061821/0.055549 ms Low and 0.107402/0.097040 ms
High (prior/batch), about 10.1% and 9.6% shorter. All output digests,
counts and topology agree. Strict native compile, UBSan mesh test,
native/Node regressions, actual GLES 3.2 wide/close, forced GLES 2.0,
touch and SDL software smoke pass. Wide, close and GLES 2.0 frames
match the prior build byte-for-byte.

Full route ABBA benchmarks (120 measured, 30 warm-up frames per run)
retain submitted-count digests and route state. Prior/batch average
mesh CPU means were 2.953/2.818 ms wide and 2.946/2.685 ms close;
average software loop means were 36.184/37.098 ms and 29.290/29.575
ms, respectively. Controlled CPU benchmarks justify adopting the
exact geometry path; variable software loop results do not establish
a frame-rate gain or physical 120 Hz capability.
