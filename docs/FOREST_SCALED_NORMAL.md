# Coverage-scaled forest normal decode

Ultra-distant forest cards use premultiplied normal and color maps. The
previous normal decode was `local = 2*b.rgb/max(b.a,.001)-1`. The positive
coverage divisor cancels during final vector normalization. On fragment
highp hardware, use `local = 2*b.rgb-coverage`, rotate this vector exactly
as before, then add the existing vertical stabilizer multiplied by coverage
before normalization. This removes the normal decode's reciprocal/division;
the color map's unpremultiplication, lighting, alpha cutoff, mist, texture
sampling, geometry, instance buffers and all LOD bounds are unchanged.
Mediump-only fragment hardware retains the reference operation.

The actual shader A/B smoke uses both species, all eight view tiles, the
64 and 128 pixel atlas tiers, three projected depths and two atmosphere
modes. Every comparison submits the same two triangles for one instance.
The normal highp GLES 3.2 and forced GLES 2.0 Mesa paths both rendered 192
pairs with 85,340 covered pixels, zero changed RGBA channels, zero mask
differences and clean GL state. The full wide and close route screenshots
matched the previous build byte-for-byte, including forced GLES 2.0 wide.
Touch rendering, SDL software fallback and the native/Node regressions
passed. No physical GPU or 120 FPS claim follows from these software tests.

The candidate is **opt-in** with `--scaled-forest-normal`; the untouched
reference remains the default (and can be selected with
`--reference-forest-normal`). ABBA runs, 120 measured frames and 30 warm-up
frames per run, held route state and submitted-count digests exactly. The
Mesa software GPU selected vegetation/woodland pass means averaged across
the two runs per variant were 0.995/2.031 ms (reference/scaled wide) and
1.022/1.750 ms (close); the wide full-loop means were 28.480/30.838 ms and
close 28.133/28.082 ms. The isolated pass is noisy and covers more than
the impostor shader, but the measurements do not justify replacing the
reference. Retain the option for actual hardware comparison.
