# Exact indexed woodland templates, with separate billboard tradeoff

Reuse the bounded instanced-template pack for the original distant
forest meshes. Validate the eight binary32 fields, but retain the
four packed RGB/kind bytes as bits, not a ninth floating-point value.
Every attribute, sign bit, texture seam, normal and face order
remains identical. Pack only when the resulting vertex/index payload
is smaller. Current default base broadleaf templates pack 222→193,
408→310 and 576→463 records; the clustered High medium template
packs 408→335. Current conifer layouts have no exact storage saving
and retain array instancing. The optional impostor quad path packs
6→4 corners, independently selected. Atlas bake input, extents,
placement, normal and color textures, opaque/alpha shading, draw and
triangle counts, LOD and dynamic instance uploads remain unchanged.

The compact VBO replaces its expanded version; temporary diagnostic
shape substitutions use their original array path by buffer identity.
All draws bind their own element stream when indexed; the forest
stage restores the ordinary element binding once at its end, not
after each tiny batch. Missing indexed instancing support and
optional upload failure use the original array template.

Strict UBSan across 16 live template combinations: 56 exact packed
mesh layouts and 60 no-saving controls, packed RGB/kind values that
would resemble IEEE NaN if treated as floats, nonfinite float
rejection, and two exact billboard packs. Actual GPU A/B default
mesh-only 32 exact draw pairs/repeats (22,022 covered pixels), and
both lanes 48 exact pairs/repeats (32,481 covered pixels), identical
on GLES3 and forced GLES2. Alternative original broadleaf/layered
conifer/no-impostor control passes 24 pairs. Existing rounded
conifer, clustered broadleaf, atlas, culling, cache and related
regressions, strict C++17, 33 native tests, eight JS tests, simulation,
wide/close gameplay, touch 85%, SDL software pass. All tested
wide/close captures including forced GLES2 and explicit indexed
billboards match the previous revision byte-for-byte.

Same-binary ABBA wide/BAAB close software-GLES 960×600 uncapped,
120 measured frames +30 warm-up, 119 selected-pass queries per run.
Submitted-count digests, per-route draw, triangle/instance and
upload/cache counts, LOD and final simulation state are identical.
Default mesh-only template storage 127,848→119,808 bytes (-8,040
bytes, 6.3%); distinct template input proxy 157,542→133,553
wide (-15.2%) and 283,584→259,529 close (-8.5%), 234/239 indexed
draws per route. These are distinct records per instance, not
measured vertex-shader invocations.

Mean of per-run means, array/mesh-indexed:

| Measurement | Wide (ms) | Close (ms) |
| --- | ---: | ---: |
| Opaque vegetation + woodland selected pass | .712 / .774 | 1.862 / 1.466 |
| Full loop cadence | 26.951 / 28.781 | 29.342 / 29.756 |

The initial combined mesh+billboard version regressed in both wide
runs. Reducing element binding changes and separating the billboard
lane retains the useful mesh storage reduction. Additional final
same-binary ABBA wide comparing mesh-only to both lanes gives
selected-pass means 1.276/1.725 ms and full loop 30.425/32.157 ms;
both billboard-indexed runs are slower. Billboards save only
40 additional template bytes and 10,378 distinct references on
the wide route. **Leave billboards on arrays by default.** Mesh
indexing has mixed close/wide timing with substantial run variation;
retain it for the exact memory/input reduction. No universal or
physical speedup or physical 120 Hz qualification is claimed.
`--array-forest-templates` restores both arrays,
`--indexed-forest-templates` enables mesh indexing,
`--indexed-forest-cards` explicitly enables billboard indexing,
and `--array-forest-cards` disables it independently.
