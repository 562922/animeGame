# Coherent compact conifer branches

Original live High woodland geometry, not canonical map detail. Compact
conifer branches previously had a separate rounded normal on each
triangle corner even at the same position, making the shared silhouette
look faceted under directional lighting. The new mode uses the existing
equal-face average at a corner only if its dot product with **every**
incident outward face normal is at least 0.20. Otherwise each face keeps
its prior rounded blend, retaining the crease. No positions, topology,
UVs, colors, tree placements, LOD thresholds, bounds, or shaders change.

Only the two live High compact rounded conifer templates use this
normal rule. Flat, layered, original and lower-preset trees remain
unchanged. All three atlas layouts (legacy, natural, high-resolution
natural) match the old bytes. New normals still undergo the same
inverse-scale correction when the mesh is fitted to its original
culling envelope.

The previous exact instanced-template packer can now reuse the complete
attribute tuple in both templates, with no new index algorithm or
runtime CPU work. The expanded reference is used only in the smoke
test/fallback; normal indexed rendering stores the compact VBO and a
16-bit EBO, not a second expanded copy.

| Live template | Corners | Unique vertices | Prior bytes | Compact bytes |
|---|---:|---:|---:|---:|
| Mid conifer | 528 | 285 | 19,008 | 11,316 |
| Near conifer | 960 | 531 | 34,560 | 21,036 |

Together the two conifers save 21,216 GPU buffer bytes (39.6% of their
previous 53,568 bytes). Including previous exact broadleaf indexing,
the full forest template buffer footprint becomes 98,592 bytes versus
119,808 bytes with split rounded normals. These are buffer sizes and
unique referenced vertices, not measured bandwidth, hardware vertex
shader invocation counts or frame-time guarantees.

## Validation

- Strict C++17 build, undefined-behavior-sanitized forest test, 33 native
  test executables, eight JS unit tests and headless simulation pass.
- All 32 mesh flag combinations: 120 exact indexed layouts and 112
  non-saving controls. Packed RGB/kind bytes are not misinterpreted
  as floating-point normals.
- 128 deterministic original branch variants: 3,072 coincident-corner
  pairs; summed normal seam energy is 40.6% of the prior rounded
  baseline. Both actual fitted templates retain identical geometry,
  color and UVs; 879 corners relit, minimum changed-corner outward
  face agreement 0.154563 after the nonuniform fit.
- Offscreen GLES3 and actual forced GLES2/EXT paths: 48 exact
  expanded/indexed draw pairs and cached repeats each, 28,820 covered
  pixels. Actual rounded/coherent comparison at four azimuths and two
  live LOD tiers: 6,539 covered pixels, 907 relit by more than three
  channel values, exact coverage, cache repeats, triangles and eight
  unchanged lower/atlas controls.
- Original wide and close scene captures are byte-identical to the
  split-normal reference (the isolated conifer views, rather than
  these main camera screenshots, expose the changed normal lighting).
  Wide forced GLES2 is also identical. This is not evidence of a
  universal speedup or AAA fidelity.

Reference flags: `--split-conifer-normals` restores the prior rounded
normal blend; `--coherent-conifers` selects the coherent mode.
`--flat-conifers`, `--layered-conifers`, and `--legacy-conifers`
retain their existing meaning. `--array-forest-templates` independently
restores expanded arrays for the same geometry/normal mode.

## Same-binary route observations

Software Mesa llvmpipe, 960×600, 120 frames after 30 warmup, uncapped,
VSync off; four runs for each view, ABBA/BAAB order. Selected GPU
query is opaque vegetation plus woodland; it is not exclusive
hardware time. Means below average two runs per mode (119 queries
per run).

| View / mode | Distinct template inputs | Indexed mesh draws | Selected pass mean ms | Loop mean ms |
|---|---:|---:|---:|---:|
| Wide reference | 133,553 | 234 | 2.180 | 34.861 |
| Wide coherent | 133,553 | 234 | 1.169 | 31.613 |
| Close reference | 259,529 | 239 | 2.193 | 36.859 |
| Close coherent | 201,209 | 359 | 1.856 | 32.912 |
| Wide full mesh reference | 2,377,897 | 240 | 1.216 | 32.903 |
| Wide full mesh coherent | 1,921,165 | 480 | 1.683 | 33.544 |

Default wide never draws the newly compacted conifer mesh on this
route, so its timing difference alone demonstrates unrelated variance.
Default close reduces the input proxy by 22.5%, and full mesh wide
by 19.2%; full mesh timing is mixed. Entire workload digests remain
exact within each comparison (wide 12699740235270525965, close
2720163702421855468, full mesh wide 660093475813371991), with unchanged
triangles, instances, draws, cache bytes and route state. The default
uses coherent normals for fewer lighting seams and reduced storage and
input counts without adding work. Timing is noisy and does not
establish a causal speedup or the physical 8.33 ms target.

Both final full-mesh wide smoke runs passed. Their scene comparison
changed 1,277 pixels in the distant woodland band, only 34 by more
than three channel values (maximum five), with no near-scene changes.
Default indexed/expanded coherent wide, forced GLES2, touch at 85%
and SDL software entry points also passed.
