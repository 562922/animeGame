# High scenic terrain ground grain

The prior High scenic packed grass/gravel sample produced mostly
uniform mid-to-bright pigment across the visible hillside.
Rebalance its two already-sampled channels around their actual
midrange and contrast warm exposed straw/soil with healthy green
turf. This is a replacement of the existing smoothstep and RGB
mix constants, not another sampling stage. The existing world
coordinate rotation, smooth seam envelope, texture, mip chain,
material flags, shader sample count, geometry, shadow path, LOD
and draw budget remain unchanged. Playable terrain up to 24 m,
roads, lower tiers, missing assets and non-ground materials keep
the prior path.

A temporary standalone analysis of the real 256x256 packed bytes
shows coverage standard deviation 0.224 -> 0.324; low-cover
texels (<0.2) increase from 1,288 to 7,145 of 65,536, allowing
small irregular earthy breaks within the existing regional color
field. This is a texture statistic, not a claim of surface relief.
The controlled actual GPU test compares the old hill shader and
new one at four scenic coordinates (30,745 pixels differ by more
than three channel values); 38 control draws have maximum error
one, no newly clipped channels, and specialized terrain matches
the environment shader across 147,456 channels.

The actual wide 960x600 output changes 82,281 pixels, 42,759
above three channel values; the playable foreground, character
and HUD geometry remain unchanged. The prior very smooth hillside gives
way to short irregular breaks of warm earth and green grass. This
is a modest original scenic material step, not a reproduction of
assets from any reference game.
The close-orbit capture changes 79,314 pixels, 35,490 above three
channel values, showing the same soil-and-turf contrast across the
lateral watershed rather than just the initial camera view.
Wide GLES3 and forced GLES2 captures are byte-identical.
The strict C++17 build, established native regression, all eight
JS unit tests and simulation smoke, actual SDL title-to-solo and
close orbit, touch at 85%, software fallback, 189 input-edge checks
and 661 actor-cache comparisons pass.

Matched uncapped 960x600 software-GLES ABBA routes (120 measured
frames, 30 warmup) retained exact submitted-count digests, actor
and shadow workload, and final simulation state. Prior/new average
loop means: 47.077/35.492 ms wide, 32.207/35.901 ms close.
The machine is variable and the mixed results do not demonstrate
a whole-game speedup or prove a physical-device regression. The
new palette is the default in the existing High hill path because
the actual terrain variation is visibly stronger, while the number
of arithmetic operations, sample/texture/geometry budgets and
submitted counts are unchanged. No physical 120 FPS qualification.
