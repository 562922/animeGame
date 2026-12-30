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
