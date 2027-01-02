# Indexed dense-grass High template

The dense meadow already instances a static template. Its High
63-corner triangle list repeats identical corners within each
blade. Pack only bit-identical complete position/normal/tint
records, including signed zero, into first-occurrence order,
and retain the original triangle sequence as unsigned-short
indices. This exact bounded pack does not alter the mesh,
materials, shader, wind, instance stream, LOD, culling,
cache revision, triangle count or primitive order.

Use indexed instancing only when the active GLES3 core,
EXT or ANGLE instancing path provides its corresponding indexed
entry point and compact buffer upload succeeds. The actual fine,
baked-pigment High template packs 63 corners to 41 unique
vertices (34.9% fewer distinct per-instance template records).
The Low template has no payload saving and remains arrays.
The tiny expanded template is retained for the sampled photo
pigment UV stream, alternate smoke-test shapes and fallback:
1,274 extra bytes for the optional compact companion
(41 × 28-byte records plus 63 × 2-byte indices). All instance
buffers remain unchanged. Indexed draws restore the ordinary
element binding and instance divisors before later draw paths.
No additional draw calls. Unsupported or disabled contexts
retain ordinary array instancing.

Strict UBSan: eight exact High shape combinations, eight
no-saving Low controls, malformed/nonfinite/signed-zero/tint
tests, actual baked pigment and neutral/missing source controls.
Actual GPU 32 array/indexed draw pairs and cached repeats,
20,186 covered pixels, zero differing channels, zero wrong
draw paths, all 32 exact Low controls and clean element binding.
GLES3 and forced GLES2 EXT both pass. Actual sampled-photo
pigment fallback preserves its UV stream and existing
8,877-pixel readback, exact silhouettes and cache controls.
960×600 wide/close route screenshots and forced GLES2 wide
match the preceding revision byte-for-byte.
Strict C++17, 33 native regressions, eight JS tests, simulation
smoke, solo/combat, orbit, 85% touch and SDL software pass.

Same-binary ABBA wide and BAAB close 960×600 uncapped
software-GLES routes (120 measured +30 warmup, 119 valid
selected-pass queries per run). Every measured High batch
uses 120 indexed draws over each route. The summed distinct
template input reference proxy (per instance and template,
not measured vertex shader invocations) changes 6,650,418
to 5,128,238 wide (22.9% fewer) and 6,425,394 to 4,911,310
close (23.6% fewer). Submitted-count digests, triangle/instance
counts, actual draw count, upload/reuse decisions and final
simulation state are exact. Mean of per-run means, array/indexed:

| Measurement | Wide (ms) | Close (ms) |
| --- | ---: | ---: |
| Dense grass selected pass | 2.304 / 0.823 | 1.370 / 1.140 |
| Full loop cadence | 32.828 / 29.509 | 31.612 / 30.198 |

Mean of per-run selected-pass medians is .545/.456 ms wide and
.663/.615 ms close. Individual samples are noisy (a reference
wide run has large stalls), so selected intervals do not establish
exclusive shader time or physical device throughput. Enable
the exact indexed High path by default, given reduced distinct
inputs, unchanged visual/geometry workload and favorable timing.
`--array-grass-template` restores the reference, and
`--indexed-grass-template` selects the new path. Physical
120 Hz qualification is still pending.
