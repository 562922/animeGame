# Original decorative player sword

Replace the High crafted player's simple diamond blade and oval
guard with three cached original decorative meshes: a continuous
recessed blade channel with restrained silver/steel pigment,
a sculpted bronze-colored guard with upturned ends, and a small
faceted pommel. Preserve the existing visual blade anchors,
grip, hand frame and all pose/gameplay/combat behavior. There
are no changes to gameplay hit detection or stats. Lower tiers
and the legacy player retain their exact geometry. The High
path uses the same existing materials, shader, textures and
actor/world draw batches. Each component is a closed oriented
shell. No source-derived asset or additional runtime sampler.

The actual client smoke checks closed oriented manifold edges,
nondegenerate faces, unit/consistent normals, bounded UVs, the
unchanged blade envelope, tip position and fully exact CPU/
indexed vertex inputs at 128 heading/pitch/tier/material cases.
96 low or legacy cases remain byte-identical. The High sword
increases from 108 to 204 triangles (+96); all remaining actor
geometry is unchanged. Actual renderer smoke checks title/solo,
movement/combat, close orbit, existing cached chunks/pose suite,
85% touch, forced GLES2 and SDL software. Strict C++17 build,
33 native regression executables, eight JS tests and simulation
smoke pass.

At 960×600 the reference screenshots match the preceding revision
exactly using `--legacy-sword`; `--sculpted-sword` selects the High
detail. The wide view changed 61 pixels (56 beyond three channel
steps), the close view changed 791 pixels, all confined to the
rendered sword and hilt. The close image now has a muted steel
channel and visibly shaped guard instead of the overbright
flat blade and cylindrical crosspiece. New forced GLES2 wide
is byte-identical to GLES3.

Matched same-binary ABBA/BAAB software-GLES routes, 120 measured
frames + 30 warmup, 119 selected-pass queries: every High frame
adds 288 scene indices and 288 light indices. Static mesh and
draw stats, vegetation/LOD, topology reuse, cache build/reuse
counts and final simulation state remain unchanged. Dynamic
shadow restore grows by 326 texels over 120 frames (4,261,473
to 4,261,799). Selected actors mean (average of per-run
means) reference/new 1.907/1.060 ms wide, 2.053/2.053 ms close.
Full loop reference/new 29.818/28.787 ms wide and 30.902/27.987
ms close. Mesh CPU reference/new 2.920/2.940 ms wide and
3.108/2.723 ms close. These software-driver timings are noisy
and individual runs overlap; do not claim a speedup from adding
geometry. The measured workload increase is small (~1.1–1.35%
of actor indices), and no stable performance regression is
shown. Retain the sculpted High model by default, with the
reference switch available. Physical device and 120 Hz
qualification remain pending.
