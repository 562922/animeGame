# Coherent daylight palette

The original light direction and shadow projection are unchanged.
The new linear-light palette increases the direct-to-fill ratio without
substantially raising a sunlit neutral surface. Warmer direct light
and lower hemispherical fill make the shaded side of stone, bark,
grass and character shapes read more distinctly. Foliage cards and
ferns have a corresponding softer leaf-specific fill and sun lobe.

| Linear RGB coefficient | Reference | Contrast daylight |
| --- | --- | --- |
| Ground fill | .23, .25, .27 | .17, .19, .22 |
| Sky fill | .42, .53, .65 | .33, .43, .54 |
| Direct sunlight | .94, .85, .64 | 1.10, .96, .72 |
| Leaf-specific fill | .54, .65, .67 | .43, .53, .58 |
| Leaf-specific direct | .85, .83, .55 | 1.00, .96, .64 |

All corresponding shader programs share the same compile-time palette
(world/terrain/actors, masonry facing, forged reflection, dense grass
vertex/fragment, leaf/fern, forest mesh/atlas and scanned rocks).
It adds no shader branch, uniform, geometry, texture sample, draw,
storage, or change to shadow maps. Sky colour, aerial perspective,
light direction, UI and SDL fallback are unchanged.
`--legacy-daylight` selects the original coefficients;
`--contrast-daylight` selects the refined version. Selection is made
at client startup before compiling programs, not per frame.

The actual unified-shader A/B test uses eight materials, two detail
tiers, lit and unlit normals, and two aerial modes. 64 draw pairs,
145,993 pixels changed by more than three RGB steps, zero coverage
changes, clean GL state. A neutral sunlit control at three metres
retains the exact sum of its display RGB channels; its unlit opposite
normal is 28 summed channel steps darker. This evaluates the existing
light in actual GL, not a postprocessed screenshot.

Wide and close 960 × 600 rendered frames changed 483,905 and
470,027 pixels, respectively (72,833 / 64,189 greater than three
steps; maximum channel delta 15). The upper-end saturation increase
was 7 and 132 channel samples respectively, and neither frame gained
any newly clipped zero channels. The legacy control was byte-for-byte
identical to the preceding wide screenshot. The new forced GLES 2.0
wide screenshot exactly matched GLES 3.2. All existing material,
specialization, actor, instancing, touch, shadow, and software fallback
smoke checks passed; the unified/specialized comparison was exactly
equal across 5,898,240 channels. The native/Node regressions and strict
C++17 build passed.

For performance-first deployment the original palette remains the
default. The refined palette is opt-in pending physical GPU testing.
ABBA then BAAB full render benchmarks (120 measured, 30 warm-up per
run; the second block switches palettes within the same binary)
preserved the route state and submitted-count digests. Mean software
loop time reference/refined was 34.959/38.169 ms wide and
39.078/31.075 ms close. The corresponding GPU elapsed-query means
were 34.380/37.555 ms and 38.502/30.713 ms. Mixed results on a
shared VM cannot prove a physical performance change; the wide
regression means the experiment does not replace the default.
