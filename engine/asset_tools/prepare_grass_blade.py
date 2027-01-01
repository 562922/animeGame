#!/usr/bin/env python3
"""Rectify a single verified CC0 Poly Haven grass blade as a pigment tile.

Input: exact Grass Medium 02 1K diffuse and alpha PNG maps (see asset
README). No model or program is used; no network is required. Output
is a relative color field, not an alpha mask. The original engine's
authored geometry and instance palette remain responsible for coverage.
"""
import argparse
import hashlib
from pathlib import Path
import struct

import numpy as np
from PIL import Image

from prepare_rock_ground import fnv1a

DIFF = ("grass_medium_02_diff_1k.png", "5895add2d440b2aabe02cc8b0971b1f64956cf61d89e9a595944a64a38b5521d")
ALPHA = ("grass_medium_02_alpha_1k.png", "15976877b3dbd22cd496a9549f1eb7d86710846a3631fb87eedbf046519e339f")
WIDTH, HEIGHT = 32, 128


def load(folder, file, mode):
    name, digest = file
    p = folder / name
    if hashlib.sha256(p.read_bytes()).hexdigest() != digest:
        raise ValueError(f"Source checksum mismatch: {name}")
    with Image.open(p) as im:
        if im.size != (1024, 1024) or im.mode != mode:
            raise ValueError(f"Unexpected source format: {name}")
        return np.asarray(im).copy()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source_dir", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    rgba = load(args.source_dir, DIFF, "RGBA")
    mask = load(args.source_dir, ALPHA, "I;16")
    rows = []
    # Central independent green blade; x interval excludes any other
    # leaf, row range excludes the source's extremely thin tip and torn
    # basal edge. Walk base to tip for bottom-to-top OpenGL rows.
    for y in range(735, 294, -1):
        xs = np.flatnonzero((mask[y, 345:430] > 60000) & (rgba[y, 345:430, 3] > 230)) + 345
        if len(xs) < 3 or np.any(np.diff(xs) != 1):
            raise ValueError(f"Noncontiguous or too narrow opaque source row {y}")
        inset = min(1.25, (xs[-1] - xs[0]) * .12)
        coords = np.linspace(xs[0] + inset, xs[-1] - inset, WIDTH * 2)
        pixels = np.stack([np.interp(coords, xs, rgba[y, xs, c]) for c in range(3)], axis=1)
        rows.append(pixels)
    raw = np.stack(rows)
    reference = np.median(raw[35:350].reshape(-1, 3), axis=0)
    # Relative sRGB pigment. Per-channel median reference keeps the
    # field's own plant coloration; warm tip/fine longitudinal source
    # variation remains. Neutral encodes as 128, with bounded contrast.
    ratio = np.clip(1 + 1.45 * (raw / reference - 1), .68, 1.46)
    prepared = np.empty((HEIGHT, WIDTH, 3), dtype=np.uint8)
    for c in range(3):
        channel = Image.fromarray(ratio[..., c].astype(np.float32), mode="F")
        reduced = np.asarray(channel.resize((WIDTH, HEIGHT), Image.Resampling.BOX))
        prepared[..., c] = np.rint(np.clip(reduced * 128, 0, 255)).astype(np.uint8)
    data = prepared.tobytes()
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(b"AINCBLD1" + struct.pack("<I", fnv1a(data)) + data)
    print(f"{args.output}: {args.output.stat().st_size} bytes; SHA256 "
          f"{hashlib.sha256(args.output.read_bytes()).hexdigest()}; reference={reference}")


if __name__ == "__main__":
    main()
