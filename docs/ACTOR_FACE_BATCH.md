# Bounded batch actor index assembly

The client rebuilt each local sculpt and sphere's triangle stream via
`IndexedMesh::face()`, checking three local indices and calling
`push_back` for each. For a complete local face list, a batch now checks
the 16-bit base and total size once, resizes the destination once, then
validates each triangle against the smaller of vertex count and the
uint16 domain before writing three adjacent rebased indices. Invalid
input restores the previous index count and does not overwrite any
prior index. Empty input is a no-op. The ordinary checked single-face
API survives for incremental geometry.

This is applied to the existing sculpt (including the imported head,
armor and boar contours) and sphere triangle lists only. Vertices,
material attributes, topology, offsets, shadow passes, CPU-rendered
triangles, draw calls and memory representation are unchanged.

The opt-in timing executable directly exercises the actual full and
compact head topology after the same layered-hair refinement as the
client. From the engine source directory:

```sh
c++ -std=c++17 -O2 tests/actor_face_benchmark.cpp -o /tmp/actor-face-benchmark
/tmp/actor-face-benchmark assets/original_head.human assets/original_head_compact.human
```

It uses 12 interleaved ABBA/BAAB blocks, 1,000 repeats of each phase,
warmed allocations and changing valid base. It compares complete
reference and bulk indices at multiple base offsets and compares the
timed output digests. Unit tests separately check nonzero rebasing,
the maximum uint16 index, invalid-index rollback (including a later
invalid triangle), empty input and invalid base.

Measured on the development VM (not a physical display or GPU):

| Actual local index stream | Reference median | Batch median |
| --- | ---: | ---: |
| Full head (1,507 vertices, 8,202 indices) | 13.805 us | 3.371 us |
| Compact head (694 vertices, 3,600 indices) | 5.575 us | 1.214 us |

The isolated index stage is about 76–78% shorter in this comparison.
Across four complete headless mesh-benchmark executions ordered ABBA
(1,200 poses per sub-run), the average medians of the existing cached
profile path were 0.065149/0.061639 ms at Low and 0.118919/0.106139 ms at
High (reference/batch). All exact output digests and counts matched.
The strict native build, UBSan mesh tests, native/Node regressions,
GLES 3.2 wide/close, forced GLES 2.0, touch and SDL software smoke all
passed. Full screenshots are byte-identical to the previous build.

Two counterbalanced full route blocks (ABBA then BAAB), each 120
measured frames plus 30 warm-up frames, preserved submitted-count
digests and route state. Average software loop means were
29.233/28.948 ms wide and 30.084/32.322 ms close; average mesh CPU
means were 2.762/2.366 ms wide and 2.524/2.984 ms close. The
mixed result reflects the limits of shared-VM/driver timing;
the controlled headless measurements support the lossless CPU
change, not a whole-frame or physical-device speed claim.
