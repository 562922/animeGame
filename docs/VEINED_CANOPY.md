# Original veined canopy pigment

The existing opaque crown shells have a periodic leaf tile. Preserve the
same 256 × 256 RGBA texture, full opacity, UVs, sampler, mesh, cutout
cards, shadows and LOD. Bake shaped leaf margins, tapered branching
secondary veins, a folded lamina and subtle independent chromatic
variation into its three color channels. Two coarse periodic fields
keep groups of warmer young and shaded mature foliage distinguishable
through texture mips. The world and ordinary distant-forest shaders
use the RGB result of the same existing texture lookup and the same
per-channel mix; no extra fetch, geometry, draw or texture allocation.
The ultra-distant baked impostor atlas is unaffected.

`--veined-canopy` selects the new tile; `--legacy-canopy-pigment`
restores the original grayscale tile, whose three equal channels retain
the reference shader output. The CPU/SDL fallback and low-detail flat
world shader retain the preceding behavior. The tile is generated once
at initialization rather than adding per-frame work.

CPU regressions validate all 65,536 texels, exact 262,144-byte storage,
opaque alpha, deterministic repeat, periodic coordinates, bounded
channel means and higher variance after an 8 × 8 box-filtered mip.
Actual texture channel means before/after: .559/.547, .559/.546,
.559/.526; mip standard deviations .083/.156, .083/.143, .083/.115.
The graphics regression compares alternate bound textures in the real
environment program across three UV repeats, foliage and bark, and
three detail levels; unchanged non-canopy/Low controls and silhouettes
are required.

The final GLES 3.2 environment comparison rendered 18 draw pairs:
45,268 changed canopy pixels beyond three channel steps, no
non-canopy/Low differences, no coverage changes and clean GL state.
Actual 960 × 600 wide/close shots changed 8,638/7,410 pixels
(1,248/801 beyond three channel steps, maximum 13/15), confined to
the canopy region, and the final forced GLES 2.0 wide shot matched
GLES 3.2 byte-for-byte. The grayscale control screenshot from the
first iteration matched the preceding build byte-for-byte; the final
coarse field is inactive on that control.

Final strict native build, UBSan flora test, GLES 3.2 wide/close,
forced GLES 2.0, touch and SDL software smoke passed; the unchanged
native/Node suite passed in the preceding iteration. ABBA routes
(120 measured, 30 warm-up per run) held submitted-count digests and
route state. Average selected vegetation/woodland pass means
(reference/new) were 1.182/.767 ms wide and 1.010/.870 ms close,
with average full-loop means 29.296/27.831 and 27.342/26.621 ms.
These variable software-renderer timings do not prove a physical
speedup; they provide no reason to withhold the visually refined
default, with unchanged sample count, mesh and storage.
