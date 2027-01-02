# Rock contact pigment

The checked, local CC0 photo-rock has shared UV material maps and three
geometry LODs. Its original material included scan ambient occlusion but
did not distinguish damp soil-contact mineral from exposed upper faces.
Bake a bounded base-contact field from the actual normalized mesh
heights into the existing 256 × 256 color/AO texture at initialization.
Rasterize triangles from all three LODs in texture space, retaining the
maximum height wherever they overlap (protect upper surfaces from
simplified triangles or overlapping UVs). Conservative two-texel
padding extends only into unmapped cells for filtering. A smooth falloff
runs from full contact below .035 local units to zero above .425. Damp
pigment reduces RGB by at most 19/16/13%; reduce existing AO by at most
52% before its current diffuse-ambient interpretation. This is an
original artistic contact approximation, not a physical terrain
occlusion solver or a direct-shadow bake.

The decoded asset itself, mesh/normal/UV/tangent data, original detail
texture, static caster stream, placements, collision, LOD, shader,
texture dimensions and lookup count remain unchanged. Only the uploaded
color/AO texels are changed. The transformed map is generated once
from the licensed in-repository asset; the original file remains
unchanged. Enable the experimental material with
`--rock-contact-pigment`; `--legacy-rock-contact` restores the
reference. The reference is the normal default. No extra persistent GPU buffer/texture or per-frame
shader/CPU computation is introduced. The SDL/procedural fallback is
untouched. An isolated 40-run CPU measurement of the initialization
bake on this cloud machine gave a median of 3.915 ms (max 4.919 ms).

The rebuilt strict UBSan asset regression checks deterministic mapped
heights and the four channels for all 65,536 texels: 40,064 mapped,
17,001 padded, 34,878 darkened, 12,904 full-contact, 21,330 exact upper
region and 8,471 exact unmapped; max RGB/AO channel change 36/133.
Synthetic reversed-winding overlapping upper/lower UVs protect the
upper surface, and malformed nonfinite UVs retain the reference map.
The previous decoder checksum, placement, tangent, and LOD tests
remain passing.

Actual 960 × 600 wide/close screenshots changed 2,853/4,282 pixels,
1,855/2,837 beyond three channel steps, maximum 23/21; no channel
became brighter. Changes are limited to the existing visible rock
pigment and occlusion. Forced GLES2 wide matches GLES3 byte-for-byte.
The existing real scanned-rock readback still verifies both shape
variants, relief, silhouettes, cached redraw equality, zero repeated
instance upload bytes, and clean GL state.

Strict native client, 33 native regression executables (affected rock
module rebuilt with UBSan), eight Node tests, actual GLES3 wide/close,
forced GLES2, touch and SDL software smoke passed. ABBA wide / BAAB
close static-pass routes (120 measured and 30 warm-up per run) held
submitted-count digests (17420518735173283832 / 2213164039678448480)
and final route state. Mean selected static opaque + rocks pass
(reference/refined) was 35.562/40.274 ms wide, 31.911/27.558 ms close;
mean loop 39.184/46.394 ms wide and 36.216/30.916 ms close. The
mixed offscreen software-driver timings measure more than only rock
shading and do not establish a repeatable hardware effect.

A second, reversed-order run set using the full-frame query rather than
the selected pass measured mean loops 30.576/33.375 ms wide and
28.279/35.032 ms close; elapsed render means 30.148/32.910 and
27.940/34.630 respectively. Count digests and route state remained
exact. Color replacement adds no per-frame shader instructions,
but the noisy software results did not consistently favor the
candidate, so preserve the established reference default. Retain
the refined material as an explicit opt-in until further measurement
on actual GPUs. No 120 FPS or physical performance claim is made.

The final reference/opt-in client retains the exact preceding wide
reference screenshot when using its default. The opt-in wide and
close captures match the initial candidate byte-for-byte, so the
selection does not change the validated refinement.
