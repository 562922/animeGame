# Experimental ordered grass-only terrain lane

The static world has one validated mixed Grass/Earth shader.
A compile-time Grass material tag can remove the Earth-only
branches while keeping exactly the same material equations,
textures, normals and lighting. Spatial ordering interleaves the
road and grass, so a blanket material sort could change the result
at coincident depth. Instead mark only the outer pure-grass runs,
before the first and after the last whole Earth triangle. The
interleaved middle retains the existing mixed program. Nonterrain
draws, vertex/index buffers, visibility, stone partition, and caster
geometry are unchanged. Each selected triangle has three identical
Grass tags. Intersect with the original ordered visible spans;
submit prefix, middle and suffix in precisely that order.
Incomplete or unmarked streams keep the mixed shader. The optional
shadow occupancy path keeps its existing shader and bindings.

The original High mesh has 3,201 prefix and 3,303 suffix corners
of 8,298 classified terrain corners (78.4%). The strict UBSan
terrain partition test verifies mixed/incomplete controls and all
256 visibility subsets of an interleaved fixture. Actual terrain
GPU readback across 32 Grass cases tests slope, fallback/photo
settings, quality and shadow; the new lane matches the original
mixed terrain byte-for-byte, on GLES3 and forced GLES2. All
960×600 wide and close route screenshots also match exactly,
including the prior revision and forced GLES2. The strict C++17
client, 33 native regressions, eight JS tests, simulation smoke,
actual title/solo/combat, close orbit, touch 85% and software
fallback pass.

Same-binary ABBA wide and BAAB close, 960×600, uncapped software-GLES,
120 measured frames + 30 warm-up, 119 valid queries per run.
Both variants preserve the submitted-count digest and final
simulation state. Peak terrain corners are unchanged at 3,624 wide
and 3,558 close, but peak terrain API draws increase from one to
three. Average per-run means, mixed/grass lane:

| Measurement | Wide (ms) | Close (ms) |
| --- | ---: | ---: |
| Static opaque + rocks selected pass | 27.375 / 24.211 | 25.787 / 30.857 |
| Full loop cadence | 29.997 / 26.563 | 28.037 / 33.916 |

These are noisy software-GLES intervals, not physical device or
isolated shader timings. Both close grass-lane runs were slower;
the added draw/program switches may offset branch reduction.
**Keep the mixed terrain program as the default.** The optional
`--grass-terrain-lane` permits future hardware A/B validation,
`--mixed-terrain-lane` restores the original path. When disabled,
the additional program and lane metadata are not built. No
physical 120 Hz claim.

The final default and explicit opt-in were rebuilt and rechecked:
both wide screenshots match the previous revision exactly.
Combining the opt-in with `--terrain-shadow-reject` deliberately
selects the mixed occupancy implementation; its 64 actual static/
dynamic shadow comparisons remain byte-exact (19,322 changed
channels for the deliberate invalid-coverage negative control).
