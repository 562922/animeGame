# Scenic meadow tussock pockets

An optional High-detail scenic grass belt extends the visible meadow
beyond the playable square without adding a new terrain or encounter.
Up to 36 deterministic oval pockets use the existing four-triangle
low grass template, its original instance format, wind, material and
cached draw group. The default playable field is byte-exact: 144
patches and 11,035 anchors remain unchanged. Scenic roots are a
separate tail of the field and never enter the expensive high tier.
Conservative projected-size hysteresis (38/30 pixels) hides small
distant pockets. Root placement uses the actual stitched terrain
triangles rather than an analytic height approximation; all blade
base vertices are buried slightly and steep, over-buried clumps are
rejected. The original presentation lane and major boulder centers
are excluded; the palette follows the existing weathered scenic
terrain and approximate sky occlusion. No floor, simulation, shadow
caster, shader, new draw group, texture or instance layout changes.

Fresh strict C++17 UBSan regression checks 34 nonempty pockets,
603 anchors, 4,824 buried blade roots and all 2,412 visible tips.
All original instance bytes and bounds match. Across 27 actual
camera/preset selection combinations, the old low-tier prefix and
all High-tier instances are exact; the extra pockets can never
select High, their conservative bounds include every blade and
wind margin, and repeated views preserve upload revisions.
The previous native test suite and eight JS unit tests also pass.

Actual 960x600 wide output without the option is byte-exact to
the prior renderer. The optional wide and close output changes
943 and 1,363 pixels respectively, all above three channel values.
The new patches appear in open gullies around the boulders and
trees beyond the previous grass edge, with no changed gameplay
pixels. This is a modest scenic enhancement, not a full ground-cover
simulation or an AAA-quality claim.
The tested wide GLES3 and forced GLES2 outputs are byte-identical.
Actual solo title/render/combat, close-orbit, 85% touch, software
fallback, 189 input-edge checks and 661 actor-cache comparisons pass.

Enable with `--scenic-grass`, disable with `--no-scenic-grass`.
The existing default is unchanged. In two alternating 120-frame
uncapped software-GLES routes per mode (30 warmup, 960x600),
average loop mean off/on was 29.503/29.372 ms wide and
30.518/29.604 ms close. Peak grass triangles were 24,800/25,672
wide and 21,191/22,015 close. Total instance uploads were
4,295,680/4,810,240 bytes wide and 4,032,576/4,527,328 bytes
close, with identical upload/reuse counts and maximum two grass
draws. The extra 603 source instances occupy 19,296 nominal
bytes; no extra GPU template. The route final simulation state
is unchanged. The software timing scatter and different
submitted counts do not prove a whole-game speedup or physical
120 FPS. The extra optional workload remains opt-in pending
physical hardware evidence.
