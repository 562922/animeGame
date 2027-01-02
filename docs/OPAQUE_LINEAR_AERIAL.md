# Opaque linear aerial-light resolve

World terrain, environment, actors (including forged microfacet lighting),
photo stone and scanned rock already produce linear illumination. Clear
aerial mode used to square-root this light, square it again for the
horizon mix, then square-root the result. Keep the nonnegative linear
light until after the existing horizon mix. The new highp-only helper
resolves once, with the same optical density, 3 m and 25 m breakpoints,
horizon and display conversion; no texture samples, uniforms, geometry,
draws, shadow behavior or lighting coefficients change. Atmosphere 0/1
and mediump-only fragment devices retain the original display-space
resolve. Foliage, sky and already-specialized grass are unchanged.

The default is `--linear-opaque-aerial`; `--legacy-opaque-aerial`
restores the reference. The GPU smoke test renders the actual shared
resolve across 33 pairs of 64×64 gradient draws spanning negative,
dim, over-range light, three atmospheric modes and both optical
boundaries. All 135,168 pixel pairs were exact, with zero alpha errors
and clean GL status on the tested GLES3 and forced GLES2 contexts.
The wide and close 960×600 gameplay route screenshots also match
the reference and the previous revision byte-for-byte; the forced
GLES2 wide capture is exact. Strict C++17 and all 33 native and eight
JS tests, simulation smoke, title-to-solo/combat, close orbit, touch
85% and software fallback pass.

Same-binary matched uncapped 960×600 software-GLES ABBA wide and BAAB
close (120 measured frames, 30 warmup, 119 valid selected-pass queries
per run) preserve submitted-count digests and final route state.
Mean of per-run means, reference/new:

| Measurement | Wide (ms) | Close (ms) |
| --- | ---: | ---: |
| Static opaque + rocks selected pass | 28.172 / 27.136 | 29.695 / 28.719 |
| Full loop cadence | 31.249 / 29.997 | 33.326 / 32.321 |

The selected pass medians averaged 27.084/25.981 ms wide and
27.567/27.026 ms close. Timing is noisy; averages favor fusion but
individual runs overlap. These selected query intervals include
driver scheduling and query overhead; they are not isolated ALU
timings. No universal speedup, physical GPU or 120 Hz qualification
is claimed. Adopt the algebraically simpler highp default given
exact measured image and workload parity and favorable timing.
