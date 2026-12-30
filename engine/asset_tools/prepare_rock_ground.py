#!/usr/bin/env python3
"""Offline CC0 rock_ground_02 asset preparation; requires Pillow and numpy.

Supply the three exact 1K JPG files listed in engine/assets/README.md.
No runtime download or network request is made by this script or game.
"""
import argparse
import hashlib
from pathlib import Path
import struct

import numpy as np
from PIL import Image

SOURCES = {
    "diff": "b3ea55a57b73f89de3ee43cc37f074b3a9fb8bca7301776139be0c5469564a11",
    "nor_gl": "2dbdc55716072d03d409dbd1f9ee9517d1210d2463e26e92bb0a12b81738e564",
    "arm": "967ef2cf461484337464b28c800d1869fcfe6f7ae617e83427a5d9ec047db54e",
}
SIZE = 256

def source(folder, kind):
    path = folder / f"rock_ground_02_{kind}_1k.jpg"
    if hashlib.sha256(path.read_bytes()).hexdigest() != SOURCES[kind]:
        raise ValueError(f"Source checksum mismatch: {path.name}")
    with Image.open(path) as image:
        if image.size != (1024, 1024) or image.mode != "RGB":
            raise ValueError("Unexpected source image")
        # Top-to-bottom image file -> bottom-to-top OpenGL texture memory.
        return np.asarray(image, dtype=np.float32)[::-1] / 255.0

def downsample(a):
    return a.reshape(SIZE, 4, SIZE, 4, a.shape[-1]).mean(axis=(1, 3))

def byte(a):
    return np.rint(np.clip(a, 0, 1) * 255).astype(np.uint8)

def fnv1a(data):
    value = 2166136261
    for b in data:
        value = ((value ^ b) * 16777619) & 0xFFFFFFFF
    return value

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source_dir", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    diffuse = source(args.source_dir, "diff")
    linear = np.where(diffuse <= .04045, diffuse / 12.92,
                      ((diffuse + .055) / 1.055) ** 2.4)
    linear = downsample(linear)
    rgb = byte(np.where(linear <= .0031308, 12.92 * linear,
                        1.055 * linear ** (1 / 2.4) - .055))
    normal = downsample(source(args.source_dir, "nor_gl") * 2 - 1)
    length = np.maximum(np.linalg.norm(normal, axis=2, keepdims=True), 1e-6)
    normal /= length
    xy = np.rint(128 + 127 * np.clip(normal[:, :, :2], -1, 1)).astype(np.uint8)
    arm = byte(downsample(source(args.source_dir, "arm")))
    # RG = signed normal X/Y, B = roughness, A = ambient occlusion.
    detail = np.concatenate((xy, arm[:, :, 1:2], arm[:, :, 0:1]), axis=2)
    data = rgb.tobytes() + detail.tobytes()
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(b"AINCGND1" + struct.pack("<I", fnv1a(data)) + data)
    print(f"{args.output}: {args.output.stat().st_size} bytes; SHA256 "
          f"{hashlib.sha256(args.output.read_bytes()).hexdigest()}")
if __name__ == "__main__":
    main()
