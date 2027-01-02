# Dense grass: fuse the linear aerial-light resolve

The ordinary dense grass shader already calculates nonnegative linear
illumination from its squared instance pigment and ambient/directional
light. The prior clear-aerial path square-rooted this product, then
squared the result again to mix with the squared sky-horizon pigment,
and square-rooted a second time to produce display RGB.

On highp fragment hardware and the ordinary (including baked-pigment)
grass shader, keep that linear product through aerial mode 2 and
perform a single RGB square-root after the existing horizon mix.
The exact depth transfer, 3 m and 25 m optical breaks, horizon color,
shadow comparison, lighting, geometry, instance bytes, texture
samples, and draws are preserved. Modes 0/1, optional sampled
photo-blade pigment and mediump-only fragment hardware retain the
reference path.

Actual GPU A/B compares the same shader geometry and cached buffer
layout with the original fragment path at seven diagnostic depths,
two blade tiers, two meadow settings, two sky values and three aerial
modes. The 168 draw pairs include 51,168 covered pixels; 146 channels
differ by one 8-bit value, no larger difference or silhouette change,
and other aerial modes are exact. The hardware-independent native
regression and all eight JS tests plus the simulation smoke pass.

Actual 960x600 route captures differ from the prior renderer in
344 wide and 303 close pixels, all at most one channel value,
localized to the grass render, no silhouette or geometry changes.
The new GLES3 and forced GLES2 wide captures are byte-identical.
Strict C++17 build, actual title-to-solo/combat, close orbit,
touch scale 85%, software fallback, 189 input-edge checks and
661 actor-cache comparisons pass.

Matched 960x600 uncapped software-GLES ABBA timed the dense-grass
selected GPU pass, 120 measured frames and 30 warmup, 119 valid
queries per run. Submitted-count digests and final simulation
state matched. Prior/new averages of per-run pass means:
2.300/1.221 ms wide and 2.412/2.441 ms close; averages of
per-run pass medians 1.028/.501 ms wide and 1.003/.784 ms close.
Whole-loop prior/new mean averages 38.136/32.154 ms wide and
34.651/36.641 ms close. These intervals are noisy and can include
driver scheduling and query overhead, not exclusive shader
cost. The wide test favored fusion; close timing is mixed, so
no general whole-game speedup or physical device qualification
is claimed. The highp ordinary path is adopted because it
removes a redundant RGB sqrt/square pair, preserves workload
and image parity within one channel value, and has favorable
or effectively unchanged selected-pass evidence.
