# Native environment asset provenance

## Rock Ground 02

- Asset: [Rock Ground 02](https://polyhaven.com/a/rock_ground_02), by Rob Tuytel, distributed by Poly Haven.
- License: [Creative Commons CC0 1.0 Universal](https://creativecommons.org/publicdomain/zero/1.0/) per [Poly Haven's license](https://polyhaven.com/license) and the asset's own license designation. The actual texture maps, not website renders or branding, are used. This is original environment material for the development test field, not a canonical Aincrad art asset.
- Maps retrieved on 2026-12-30 using the provider's [official file listing](https://api.polyhaven.com/files/rock_ground_02). This is an offline, redistributable asset; the game never calls the API or asset server.
- Source files (1K JPEG; each provider-listed size and MD5 verified, and SHA-256 recorded):

| Map | Source | SHA-256 |
| --- | --- | --- |
| Diffuse | [rock_ground_02_diff_1k.jpg](https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/rock_ground_02/rock_ground_02_diff_1k.jpg) | b3ea55a57b73f89de3ee43cc37f074b3a9fb8bca7301776139be0c5469564a11 |
| OpenGL normal | [rock_ground_02_nor_gl_1k.jpg](https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/rock_ground_02/rock_ground_02_nor_gl_1k.jpg) | 2dbdc55716072d03d409dbd1f9ee9517d1210d2463e26e92bb0a12b81738e564 |
| AO/roughness/metallic | [rock_ground_02_arm_1k.jpg](https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/rock_ground_02/rock_ground_02_arm_1k.jpg) | 967ef2cf461484337464b28c800d1869fcfe6f7ae617e83427a5d9ec047db54e |

Derived asset: `rock_ground_02.ground` (458,764 bytes), SHA-256
`38bdbb76cc06787360b1ba712c667d754a88db5ab2a247b5032a8cb72db5997d`.
The offline preparation script `engine/asset_tools/prepare_rock_ground.py` verifies
the exact source inputs, flips image rows to OpenGL's UV origin, averages
albedo in linear color, filters and normalizes normals, and packs AO and
roughness. Metallic is not used for this dielectric surface. The physical
texture repeat is 3 m; the reduced 256-square tile is a deliberate
prototype memory/detail tradeoff.

The format is an eight-byte magic `AINCGND1`, little-endian 32-bit FNV-1a
checksum of the payload (corruption detection, not authentication), 256×256
RGB albedo bytes, and 256×256 RGBA detail bytes. RG uses neutral 128 signed
normal X/Y; B is linear roughness, A ambient occlusion. No proprietary
format dependency or runtime image decoder is required. The GLES renderer
creates mipmaps and validates the fixed-size payload before upload.
Medium quality uses the albedo only, high quality adds the detail map,
low and SDL fallback remain original procedural surfaces.

Reproduce locally with Pillow/NumPy and the exact three downloaded source
files:

```sh
python3 engine/asset_tools/prepare_rock_ground.py /path/to/source-maps engine/assets/rock_ground_02.ground
```

The native CMake target copies the compact asset to its executable's
`assets` directory. If building directly with a compiler, copy the file
to that directory yourself. The executable falls back to its original
procedural material when the asset is missing/corrupt or disabled using
`--no-photo-ground`. No runtime downloads happen.

## Ground037 meadow base

- Asset: [Ground 037](https://ambientcg.com/view?id=Ground037), distributed by
  ambientCG. The provider identifies it as a 2.1 × 2.1 m surface
  photogrammetry material. Used for the original mossy meadow/decorative
  terrain base, not an assertion of canonical landscape details.
- License: [Creative Commons CC0 1.0 Universal](https://creativecommons.org/publicdomain/zero/1.0/)
  per [ambientCG's license](https://docs.ambientcg.com/license/). Attribution
  supplied voluntarily.
- Source archive: [Ground037_1K-JPG.zip](https://ambientcg.com/get?file=Ground037_1K-JPG.zip)
  downloaded 2026-12-30 from the official asset listing. SHA-256
  `4e69db2b7251b1736fa70fe6fe4ab80d64bd220117dd5dd4c7caaead51c2574e`.
  Only the following exact image files were read/extracted from that
  archive. Models/material programs, thumbnails, other files and website
  visuals were neither executed nor included.

| Map | Source archive entry | SHA-256 |
| --- | --- | --- |
| Color | Ground037_1K-JPG_Color.jpg | d92bec8a35b9cb16ec79b421ca0f572a7400286eae109beafa266629ef49a6cf |
| OpenGL normal | Ground037_1K-JPG_NormalGL.jpg | ea59dbdcfa5bf2f28bdd4aa896d4e5f96c4cce5939100dcc6db4bbbcdebfe38d |
| Roughness | Ground037_1K-JPG_Roughness.jpg | 3786b088e981aae562f06b6477972d379cffd09a5cc542ab42f9ffd94f9bcb0e |
| Ambient occlusion | Ground037_1K-JPG_AmbientOcclusion.jpg | 8afe189ae915888551076cb279f6282c84255e4b2bdb2c4ce8c1c891074245ef |

Derived asset: `ground037.ground` (458,764 bytes), SHA-256
`505a161530e92420850b7f952b96581d32eb111feb02466a9eb295ff4f6adf5a`.
It uses the same checked 256-square format as Rock Ground 02. The original
roughness channel is retained in the offline payload for future use. At
runtime, RGB/AO are combined in a repeat RGBA map, and signed normal XY
replace RG of the existing ground-relief sampler variant while BA keep
original procedural earth slopes exactly. The shader uses a fixed matte
grass roughness, mild original broad color variation, depth-faded
photo color/detail, and a slope-aware tangent frame for hills. Medium
uses RGB only; high adds normals/AO; low and SDL remain procedural.

Reproduce from the exact four extracted maps with Pillow and NumPy:

```sh
python3 engine/asset_tools/prepare_ground037.py /path/to/source-maps engine/assets/ground037.ground
```

The CMake build copies both ground assets beside the executable; a direct
compiler build should copy `engine/assets/*.ground` into its executable's
`assets` directory. `--no-photo-meadow` independently disables the meadow,
including the related blade color grade, without disabling the gravel
(`--no-photo-ground`). Each file is optional and independently checked.

## Meadow turf and litter composite

This is an original art-directed material assembled from two independently
licensed CC0 texture sets. It is not a map or material from Sword Art Online
or any other game. The existing Ground037 asset is retained as the explicitly
selectable and missing/corrupt-composite fallback.

- [Grass 004](https://ambientcg.com/view?id=Grass004), ambientCG. The official
  asset identifies a 1.4 m × 1.4 m procedural lawn surface and
  [CC0 1.0](https://docs.ambientcg.com/license/) terms. The 1K JPEG archive
  [Grass004_1K-JPG.zip](https://ambientcg.com/get?file=Grass004_1K-JPG.zip)
  was downloaded January 1, 2027; SHA-256
  `4b63495f459db8481f4d5144e4e9069345c81cf898cc71f2216f5dd3bb344469`.
- [Leafy Grass](https://polyhaven.com/a/leafy_grass), Charlotte Baglioni,
  Poly Haven. The official asset identifies a 2 m surface and
  [CC0 1.0](https://polyhaven.com/license) terms. The 1K JPEG files were
  downloaded January 1, 2027 from the URLs in the
  [official file manifest](https://api.polyhaven.com/files/leafy_grass);
  all four provider sizes and MD5 checksums matched.

Only the following image maps were extracted/downloaded and processed.
The archive's model/material files and source programs were not executed
or included.

| Source image | SHA-256 |
| --- | --- |
| Grass004_1K-JPG_Color.jpg | `9e1c60da44b34a9738b1256ba827541f097dc583521b1d281e61b5f4b4217bc5` |
| Grass004_1K-JPG_NormalGL.jpg | `8014a81d896a5c589b60612a769bc39eb1213e48d96f6146f485ea36e9e9610f` |
| Grass004_1K-JPG_Roughness.jpg | `706580983860f942e141acdd68c4128dd683be50fcc5d85b7c67a9a3a8c7bac0` |
| Grass004_1K-JPG_AmbientOcclusion.jpg | `04dde15209751196f5d0fc84507e6e2fbd7876a766ba3ab158e061dd9b756b95` |
| leafy_grass_diff_1k.jpg | `cfa40bc9d9417d1852db8753a8d5917f110c40101179f63543c382e39bc05e4a` |
| leafy_grass_nor_gl_1k.jpg | `832328216adc0a7e1f70a31d5ee48c9ab7f2152d83816122736cf42ac4b2ebd6` |
| leafy_grass_rough_1k.jpg | `0c2a1d91aacb8e54a496051b59854e51e456fe858abeade778e308359ef16463` |
| leafy_grass_ao_1k.jpg | `0a53eeb9a89531b5d2ceb42f5d86f320396612844dc376c8f0d6d93d6e14cefa` |

`meadow_turf.ground` is an existing-format 458,764-byte AINCGND1 payload,
SHA-256 `7596bce341bcd2879f576992fb99f3fa75d9427604aebda0250e4f6a8d77f562`.
The existing 2.1 m world repeat is deliberately retained as the authored
tile scale, making the original 1.4 m Grass004 lawn blades slightly coarser
while keeping the 2 m Leafy Grass near its source scale. Periodic
multi-scale patch weights (mean litter blend .2441) mix independently
graded source albedos in linear light and normal/rough/AO maps offline.
The RGB and normal fields are box-filtered once and normals renormalized.
The result uses the same 256-square encoded format, same RGB/AO and
normal texture slots and same shader math as the prior single meadow
asset. No extra runtime texture, lookup or draw; only the selected one
is uploaded.

Reproduce with Pillow/NumPy and the exact downloaded/extracted images:

```sh
python3 engine/asset_tools/prepare_meadow_turf.py /path/to/grass004/maps /path/to/leafy_grass/maps engine/assets/meadow_turf.ground
```

The optional `--pure-grass` preparation switch is for material comparison
and does not reproduce the checked-in composite. Use `--turf-meadow` or
`--legacy-meadow-material` to choose the composite or original Ground037;
`--no-photo-meadow` independently disables either. Missing or damaged
composite files choose the checked Ground037 payload; if both assets
are unavailable, the original procedural fallback remains.

## Grass blade relative-pigment tile

- Source: [Grass Medium 02](https://polyhaven.com/a/grass_medium_02),
  Rico Cilliers, Poly Haven. The provider lists
  [CC0 1.0](https://polyhaven.com/license). Only the two 1K PNG image maps
  below were downloaded January 1, 2027 from the official
  [file manifest](https://api.polyhaven.com/files/grass_medium_02);
  both provider sizes and MD5 values matched:
  - `grass_medium_02_diff_1k.png` (RGBA, 1024 × 1024), SHA-256
    `5895add2d440b2aabe02cc8b0971b1f64956cf61d89e9a595944a64a38b5521d`.
  - `grass_medium_02_alpha_1k.png` (16-bit grayscale, 1024 × 1024),
    SHA-256
    `15976877b3dbd22cd496a9549f1eb7d86710846a3631fb87eedbf046519e339f`.

No source model, geometry nodes, material program or other files were
downloaded or executed. The preparation script isolates the contiguous
opaque interior of one green blade (source x=345..429, y=295..735),
maps the varying-width blade to a rectangular base-to-tip pigment field,
and normalizes relative sRGB pigment against the median interior color.
It uses both verified masks solely for safe source extraction, then
removes coverage information: the output RGB field has no alpha.
The engine retains its own original local geometry, palette, blade
lighting and instance placement; the normalized color multiplier
adds the licensed blade's longitudinal hue and vein variation.

`grass_blade.pigment`: 12,300 bytes, 32 × 128 RGB8 texels and
12-byte checked AINCBLD1 header, SHA-256
`8e68990301a6acf26692c21171737d1e4ccfb2f9f7ffe03c45051e67cddfa331`.
Relative color 128 is neutral; every decoded value is bounded.
Reproduce from the two exact source files with Pillow and NumPy:

```sh
python3 engine/asset_tools/prepare_grass_blade.py /path/to/source-maps engine/assets/grass_blade.pigment
```

Use `--baked-grass-pigment` to choose the low-cost High scalar pigment
approximation, `--photo-grass-blades` for the full photo pigment,
or `--legacy-grass-pigment` for the original uniform blade surface.
These choices are exclusive. The approximation samples the 32 ×
128 image once during immutable template preparation, using the
existing blade UV chart, a bounded weighted RGB scalar and
area-weight normalization per blade. It changes the original
scalar tint only, without uploading the pigment texture or an
additional UV stream, and uses the same original grass program.

The full photo program uses the same High geometry and instance
stream plus a small static UV stream and RGB texture, with
distance-faded pigment and no alpha discard. The approximation
does not attempt to reproduce fine color/vein detail between
vertices. Low geometry, missing/corrupt asset and unlit baked
fallback retain the previous blade appearance. No runtime
network retrieval.

## Boulder 01 (Poly Haven, CC0)

- Source: [Boulder 01](https://polyhaven.com/a/boulder_01), by Rico Cilliers.
  [CC0 license](https://polyhaven.com/license). The source photo-scanned
  asset is not taken from the anime, light novels, or any existing game.
- Retrieved December 30, 2026 through the official [file listing](https://api.polyhaven.com/files/boulder_01)
  using the provider's required descriptive project User-Agent; the
  engine performs no online lookup or asset download.
- Exact 1K glTF dependencies, verified against the provider's listed
  lengths and MD5 checksums:

| Source file | Bytes | SHA-256 |
| --- | ---: | --- |
| [boulder_01_1k.gltf](https://dl.polyhaven.org/file/ph-assets/Models/gltf/1k/boulder_01/boulder_01_1k.gltf) | 2,773 | `51487934db898b4c24072780a451e34eca5c02e3ada24a62bbc600bbc4019e92` |
| [boulder_01.bin](https://dl.polyhaven.org/file/ph-assets/Models/gltf/8k/boulder_01/boulder_01.bin) | 2,938,808 | `7f5b06503d62bd95bfe9c6b8a354a5cc8ff04a4d271a8cf87a3e3125db4232d7` |
| [textures/boulder_01_arm_1k.jpg](https://dl.polyhaven.org/file/ph-assets/Models/jpg/1k/boulder_01/boulder_01_arm_1k.jpg) | 659,386 | `c57187c5746b6be913fa53846cb44ff78743e7ca5000f131c9627b99563c2b87` |
| [textures/boulder_01_diff_1k.jpg](https://dl.polyhaven.org/file/ph-assets/Models/jpg/1k/boulder_01/boulder_01_diff_1k.jpg) | 987,467 | `c38f0e918f6dc16b8d386ba3cdd89805c78320c119a1ceec85856f82b09a65b8` |
| [textures/boulder_01_nor_gl_1k.jpg](https://dl.polyhaven.org/file/ph-assets/Models/jpg/1k/boulder_01/boulder_01_nor_gl_1k.jpg) | 1,183,552 | `0810cf6e89d89bb6eb065b4d2e2855288f5dcbd2c15c6e40ab90d462021b50aa` |

The glTF export has 66,122 triangles. The offline converter uses
Blender 4.3.2, factory settings and disabled script auto-execution;
it welds identical positions while retaining per-corner UVs, then
decimates to 60 (fixed shadow and tiny visible objects), 260 (mid-distance), and 800 (near) triangles.
The renderer shares these templates between instances. Per-corner
normal/tangent frames and tangent sign are exported after conversion to
the engine's Y-up convention. Original JPG maps are downsampled to
256² and flipped to the matching OpenGL UV origin; RGB + AO and signed
normal XY + roughness are packed into two RGBA textures. Metallic is
zero. The runtime asset has an eight-byte magic, FNV-1a payload
checksum, bounded ordered vertex counts, little-endian 48-byte
position/normal/tangent/UV vertices, and two exact RGBA map blocks.
Runtime validation rejects missing/corrupt/out-of-envelope data;
the original procedural scene remains a fallback.

The runtime does **not** link Blender or a game engine. Reproduce the
asset:

```sh
python3 engine/asset_tools/prepare_boulder.py /path/to/verified/source engine/assets/boulder_01.rock
```

Final derived asset is 685,592 bytes, SHA-256
`c1e76231d958658b3185d82ffc7837521a0e9e649b3ec424111501c8b59e75a9`.
An independent conversion with the exact inputs and Blender version
produced a byte-identical asset.

## Tree Small 02 leaf spray (Poly Haven, CC0)

- Source: [Tree Small 02](https://polyhaven.com/a/tree_small_02), by Rico
  Cilliers. [CC0 license](https://polyhaven.com/license). The original
  photo-derived leaf atlas maps, not the five-million-triangle tree
  model or any anime/game art, are used.
- Retrieved December 30, 2026 from the provider's
  [official file listing](https://api.polyhaven.com/files/tree_small_02).
  Verified exact provider sizes and MD5 and recorded SHA-256 below.
  No runtime fetch or live API.

| Source map | Bytes | SHA-256 |
| --- | ---: | --- |
| [tree_small_02_leaves_alpha_1k.png](https://dl.polyhaven.org/file/ph-assets/Models/png/1k/tree_small_02/tree_small_02_leaves_alpha_1k.png) | 264,711 | `4f143e2dda8a6a572f427ac378b92255d21761e4611de0d26e21816c01aa533b` |
| [tree_small_02_leaves_diff_1k.jpg](https://dl.polyhaven.org/file/ph-assets/Models/jpg/1k/tree_small_02/tree_small_02_leaves_diff_1k.jpg) | 340,003 | `261e7d7a5ac7d2e16ea8823ff8510be8f3f615999724232994039ad2885e5c36` |

The derived spray is a new deterministic arrangement of 70 individually
cropped photo leaves on ten fine radial twigs, excluding the source
atlas's solid material islands and stray narrow atlas triangles.
It uses the 16-bit source mask, connected blade isolation, actual
vein-bearing source RGB, alpha-aware resizing/rotation, and transparent
RGB dilation before row orientation conversion. It is not an unmodified
copy of the entire source atlas. The engine constructs explicit
alpha-coverage-preserving photo mips with alpha-weighted RGB and nearest
nonzero source color for transparent texels. Procedural leaf generation
remains independent. No source normal or ARM map is used in this
small albedo/alpha payload. The finer in-engine High leaf treatment
recomposes this exact authorized local spray into four rotated, slightly
staggered copies, with alpha-weighted resampling and a bounded cutout
coverage correction. It keeps the original 256×256 texture allocation
and explicitly falls back to the prior spray. No new image file,
external source, or texture download is added.

Reproduce using the exact two source maps, Pillow, NumPy and SciPy:

```sh
python3 engine/asset_tools/prepare_photo_leaves.py /path/to/verified/source engine/assets/tree_small_02.spray
```

Final derived asset `tree_small_02.spray`: 262,156 bytes (eight-byte
magic, FNV checksum, 256² RGBA), SHA-256
`0f18b8156066b297225d21643c0b847d55726d128a417f1303251ed37eac8f40`.
Photo leaf alpha coverage at the 0.5 threshold is 33.884%. No model,
copyrighted game asset, or offline DCC runtime dependency is required.

## Photo fern undergrowth — Fern 02

- [Poly Haven Fern 02](https://polyhaven.com/a/fern_02), modeling by Rico
  Cilliers and scanning by Rob Tuytel. [CC0](https://polyhaven.com/license).
  Retrieved December 30, 2026 using the provider's
  [official file listing](https://api.polyhaven.com/files/fern_02).
- Four verified inputs used by the offline build (no runtime downloads):

| Source | Bytes | SHA-256 |
| --- | ---: | --- |
| fern_02_1k.gltf | 6,899 | `33974295ee19670af4877705fc7d91f33f42d6302f0d44a625e072271223031f` |
| fern_02.bin | 176,176 | `fe1abb762bcbbc7ad9e86925c8080437a62add257d9280e9142fdc85c226e64c` |
| textures/fern_02_diff_1k.jpg | 315,705 | `a828a6e7b4c01c826911e2eac4b3afc7457dab7b3b392a31c681ed88b7d50029` |
| textures/fern_02_alpha_1k.png | 114,589 | `ea3c64284c7ebdeedf484d2d816eae92825ec526140c3bb83859ddc7a64001f9` |

Reproduce with verified glTF, bin and texture files in their original layout,
Blender 4.3.2, Pillow, NumPy and SciPy:

```sh
python3 engine/asset_tools/prepare_fern.py /path/to/verified/source engine/assets/fern_02.fern
```

Two of four original source plants (a/d, 784/816 triangles) are welded
at a 4µm tolerance, decimated to 100/259 triangles each, and normalized
to the existing procedural plant's bounds, ignoring the source display
grid translation. Source local UVs and corner normals are retained.
The actual diffuse JPEG and 16-bit alpha PNG are alpha-weighted down
to 256², with nearest-visible-color dilation and vertical row conversion.
No normal/ARM maps are used. The asset is 331,100 bytes including four
bounded template meshes and one 256² RGBA atlas; SHA-256
`3e94862c9e95036ba5ca24b22b29c21e2ee1d043ff6e337357bc091735ef2cb8`.
Base alpha coverage at threshold 0.5 is 15.51%. The client generates nine
coverage-preserving mips with the same cutout pipeline as tree foliage.
The original procedural ferns remain the fallback.

## Photo stone tower facing — Stone Wall

- [Poly Haven Stone Wall](https://polyhaven.com/a/stone_wall),
  photography by Charlotte Baglioni, processing by Dario Barresi;
  [CC0](https://polyhaven.com/license), documented 2 m tile width.
  Provider [file listing](https://api.polyhaven.com/files/stone_wall)
  retrieved December 30, 2026. Exact three inputs verified against
  provider byte sizes and MD5; SHA-256 below.

| Source file | Bytes | SHA-256 |
| --- | ---: | --- |
| stone_wall_diff_1k.jpg | 836,975 | `390969aead48d9a10ac731a5e0af8761cc4ed89faa02ba775b913930b4398d87` |
| stone_wall_nor_gl_1k.jpg | 1,172,420 | `801d7ff8bc472e5ad95872546c19a4c63cc776060b4ced629fece2d08591964e` |
| stone_wall_arm_1k.jpg | 586,703 | `649dda525fe8d683f17f69bdebe211d30013ee7232919a740bbd534f9c177a48` |

Download each from the verified provider listing into a local directory
and reproduce with Pillow and NumPy:

```sh
python3 engine/asset_tools/prepare_stone_wall.py /path/to/verified/source engine/assets/stone_wall.ground
```

The existing versioned checksummed surface payload contains 256²
diffuse RGB (linear-light reduction, re-encoded sRGB) and RGBA detail
(signed normal XY with neutral 128, roughness, AO). Exact 458,764 bytes,
SHA-256 `538de1d590309e7ef7de9befa506896ba5d1448ef8ada7609f45d8d0223de78b`.
No displacement, metallic or source preview art is copied. Runtime uses
world-planar 2 m UV and the actual diffuse with a slight cool tint to
fit original cut-stone trim. The photo includes mortar, so only
continuous tower shaft vertical facings use it; individual existing
arch stones, caps and curbs retain their original material. No SDK,
game engine, live download, or source anime artwork is used.

## Photo tree bark — Bark Brown 02

- [Poly Haven Bark Brown 02](https://polyhaven.com/a/bark_brown_02),
  by Rob Tuytel, [CC0](https://polyhaven.com/license), documented 1 m tile
  width. Retrieved December 30, 2026 from the provider
  [file listing](https://api.polyhaven.com/files/bark_brown_02). Verified
  byte counts and MD5 against the provider listing, and recorded SHA-256.

| Source file | Bytes | SHA-256 |
| --- | ---: | --- |
| bark_brown_02_diff_1k.jpg | 659,592 | `920fa0bed0c9d78c1d530e99795113afd532d7db746de440f4a85d7c83ed0f1a` |
| bark_brown_02_nor_gl_1k.jpg | 1,015,623 | `0d5e691e8ad8bcd093a3587887fda2a6b4a948b5708a4f256f7919584c6eb857` |
| bark_brown_02_arm_1k.jpg | 232,742 | `6bd86d37b3b9b40cc30a4b661e382ec41fa7463a8b1144ff44708b19fa675af1` |

Reproduce from the verified source JPEGs using Pillow and NumPy:

```sh
python3 engine/asset_tools/prepare_bark_brown_02.py /path/to/verified/source engine/assets/bark_brown_02.ground
```

The existing versioned, checksummed surface format stores 256²
linear-light-reduced diffuse RGB and signed normal XY, roughness and AO
in RGBA. Exact 458,764 bytes, SHA-256
`e0adfbd5fb14cc5a71b5c0dd7c872dceedfa6151ef3115a14a8a67e9eb749f13`.
The source maps are CC0; no protected preview render, displacement map,
metallic map, or game art is included. The original tree's planar chart
and smooth surface normal provide the local tangent basis; the texture
is drawn only with the existing high-detail tree batch, fading to the
original procedural bark at distance. No live download.

## Original imported adult human head prototype

- Source: [MakeHuman hm08 base mesh at immutable revision a8bc2d54ff0ac92e78ff71431b1023eda42bf482](https://github.com/makehumancommunity/makehuman/blob/a8bc2d54ff0ac92e78ff71431b1023eda42bf482/makehuman/data/3dobjs/base.obj). The file's own header identifies its September 2020 CC0 release (Data Collection AB, Joel Palmius and Jonas Hauquier).
- License: [CC0 1.0 Universal](https://creativecommons.org/publicdomain/zero/1.0/) per the source file's header and the pinned [bundled-asset license explanation](https://github.com/makehumancommunity/makehuman/blob/a8bc2d54ff0ac92e78ff71431b1023eda42bf482/LICENSE.md), section C, and [CC0 text](https://github.com/makehumancommunity/makehuman/blob/a8bc2d54ff0ac92e78ff71431b1023eda42bf482/LICENSE.ASSETS.md). No third-party downloaded assets or AGPL program code are used. Source OBJ SHA-256 `8e761e6624b8f54536409135d1636da63b32486a90d4897f84e121d144f6fb4c`, license explanation `edd99571ca62698f78c943fd4fffb159a413c315fa0d4819d3cec5cadaf8b4f1`, license text `f6089cba01cb570a24712b41ab8a586ccd3cc5ef53dc266ca50b95c288956d2c`. Retrieved Dec 31, 2026.
- Derived local asset: `original_head.human` (70,704 bytes), SHA-256
  `253663bfd8df4cac062bb12ace07a25abaeda35633e51b9b1cefcb3560d7b9e6`.
  The original offline conversion in `engine/asset_tools/build_human_head.py`
  verifies source SHA, crops only head/neck body geometry, simplifies skin,
  shapes a short cropped scalp overlay, and constructs tinted eyes fitted
  to original helper bounds. The neutral eyelid lift and brow pigment
  were refined in both tiers to narrow the visible aperture and soften
  block-like brow shading. Hair and eye mesh parts remain byte-identical
  to the preceding CC0-derived asset. No full-body source mesh, upstream executable
  code, helper groups, source texture, or character likeness is shipped.
  Hair/eye geometry and pigment are authored in the converter. The neck
  cut is hidden inside the existing original armor collar.
- Authoring tool for this conversion: Blender 4.3.2, offline only. The game
  has no Blender, MakeHuman, engine, OBJ-decoder or network dependency.
  Reproduce with the source above:
  `blender -b --factory-startup -t 2 --python engine/asset_tools/build_human_head.py -- base.obj engine/assets/original_head.human`.
- Binary layout: four-byte magic AHM1, little-endian 32-bit FNV-1a
  checksum of the remaining payload, three ordered parts (skin 913
  vertices/1,799 triangles; hair 224/359; eyes 370/576). Each part has
  32-bit part tag, vertex count and index count, 36-byte vertices
  (eight IEEE float32 position/normal/UV and RGBA8), and uint16 indices.
  The runtime loader checks file-size/corruption limits, tag order, counts,
  bounded head-local coordinates, finite unit normals, UV range, alpha,
  indices, nondegenerate triangles, face winding and exact length.
  Missing or invalid asset falls back to the existing procedural head.
  This is generic original development art, not an SAO character or
  canon design.

The second local tier `original_head_compact.human` derives from the same
pinned CC0 source and converter with the trailing option `--compact`.
It contains skin 412 vertices/800 triangles, hair 132/200 and eyes
150/200 (694 vertices, 1,200 triangles). Size 32,232 bytes, SHA-256
`4c49b233180836847b1ccc6a6962d02a80490b62f7c4064eb396314a65418d7a`.
One simplified skin crease retains its original winding with separate
face-normal vertices. Both tiers use the same bounded decoder; neither
requires a runtime model import. The original full asset regenerates
unchanged. A missing or invalid compact tier retains the full asset;
if the full asset is missing the existing complete procedural fallback
is retained.
