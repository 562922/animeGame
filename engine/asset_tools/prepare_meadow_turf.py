#!/usr/bin/env python3
"""Prepare an original composite meadow tile from exact CC0 source maps.

Supply ambientCG Grass004 and Poly Haven Leafy Grass 1K JPEG maps from
the providers (checksums in engine/assets/README.md). The output is an
artist-directed 2.1 m turf/litter tile in the existing AINCGND1 format.
No network access at preparation or runtime.
"""
import argparse
import hashlib
from pathlib import Path
import struct

import numpy as np
from PIL import Image

from prepare_rock_ground import byte, downsample, fnv1a

GRASS = {
    "Color": ("Grass004_1K-JPG_Color.jpg", "9e1c60da44b34a9738b1256ba827541f097dc583521b1d281e61b5f4b4217bc5", "RGB"),
    "Normal": ("Grass004_1K-JPG_NormalGL.jpg", "8014a81d896a5c589b60612a769bc39eb1213e48d96f6146f485ea36e9e9610f", "RGB"),
    "Rough": ("Grass004_1K-JPG_Roughness.jpg", "706580983860f942e141acdd68c4128dd683be50fcc5d85b7c67a9a3a8c7bac0", "L"),
    "AO": ("Grass004_1K-JPG_AmbientOcclusion.jpg", "04dde15209751196f5d0fc84507e6e2fbd7876a766ba3ab158e061dd9b756b95", "L"),
}
LITTER = {
    "Color": ("leafy_grass_diff_1k.jpg", "cfa40bc9d9417d1852db8753a8d5917f110c40101179f63543c382e39bc05e4a", "RGB"),
    "Normal": ("leafy_grass_nor_gl_1k.jpg", "832328216adc0a7e1f70a31d5ee48c9ab7f2152d83816122736cf42ac4b2ebd6", "RGB"),
    "Rough": ("leafy_grass_rough_1k.jpg", "0c2a1d91aacb8e54a496051b59854e51e456fe858abeade778e308359ef16463", "RGB"),
    "AO": ("leafy_grass_ao_1k.jpg", "0a53eeb9a89531b5d2ceb42f5d86f320396612844dc376c8f0d6d93d6e14cefa", "L"),
}
N = 1024


def source(folder, mapping, channel):
    name, digest, mode = mapping[channel]
    path = folder / name
    if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
        raise ValueError(f"Source checksum mismatch: {path.name}")
    with Image.open(path) as im:
        if im.size != (N, N) or im.mode != mode:
            raise ValueError(f"Unexpected image shape/mode: {path.name}")
        raw = np.asarray(im, dtype=np.float32)[::-1] / 255.0
    if mode == "L":
        return raw[..., None]
    if channel == "Rough":
        # Provider supplies this grayscale map in RGB mode: explicitly
        # average its channels, not unrelated packed material channels.
        return raw.mean(axis=2, keepdims=True)
    return raw


def linear(rgb):
    return np.where(rgb <= .04045, rgb / 12.92, ((rgb + .055) / 1.055) ** 2.4)


def srgb(rgb):
    return np.where(rgb <= .0031308, 12.92 * rgb, 1.055 * rgb ** (1 / 2.4) - .055)


def periodic_noise(cells, seed):
    """Periodic, smooth, deterministic patch weight at texel centers."""
    values = np.random.Generator(np.random.PCG64(seed)).random((cells, cells), dtype=np.float32)
    p = (np.arange(N, dtype=np.float32) + .5) * cells / N
    i = np.floor(p).astype(np.int32)
    t = p - i
    t = t * t * (3.0 - 2.0 * t)
    low = i % cells
    high = (i + 1) % cells
    a = values[low[:, None], low[None, :]]
    b = values[low[:, None], high[None, :]]
    c = values[high[:, None], low[None, :]]
    d = values[high[:, None], high[None, :]]
    return (a * (1.0 - t[None, :]) + b * t[None, :]) * (1.0 - t[:, None]) + (
        c * (1.0 - t[None, :]) + d * t[None, :]
    ) * t[:, None]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("grass_dir", type=Path)
    parser.add_argument("litter_dir", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--pure-grass", action="store_true", help="art comparison only: omit the litter blend")
    args = parser.parse_args()
    # Adopt the existing 2.1 m repeat deliberately, making the 1.4 m
    # lawn source read as slightly coarser meadow grass. Local litter
    # islands derive from the 2 m photo-scanned source at close scale.
    noise = .60 * periodic_noise(7, 3839) + .27 * periodic_noise(13, 2179) + .13 * periodic_noise(27, 6011)
    w = np.clip((noise - .42) / .29, 0, 1)
    w = (w * w * (3 - 2 * w) * .86)[..., None]
    if args.pure_grass:
        w.fill(0)
    # Color exposure is art-directed to join the muted original field
    # palette and the existing broad fade; preserve source variation.
    g = linear(source(args.grass_dir, GRASS, "Color"))
    l = linear(source(args.litter_dir, LITTER, "Color"))
    g = np.clip(g * np.array([2.05, 1.80, 2.08], dtype=np.float32), 0, 1)
    l = np.clip(l * np.array([1.00, 1.11, .94], dtype=np.float32), 0, 1)
    rgb = byte(srgb(downsample(g * (1 - w) + l * w)))
    ng = source(args.grass_dir, GRASS, "Normal") * 2 - 1
    nl = source(args.litter_dir, LITTER, "Normal") * 2 - 1
    normal = downsample(ng * (1 - w) + nl * w)
    normal /= np.maximum(np.linalg.norm(normal, axis=2, keepdims=True), 1e-6)
    xy = np.rint(128 + 127 * np.clip(normal[..., :2], -1, 1)).astype(np.uint8)
    def blend(channel):
        a = source(args.grass_dir, GRASS, channel)
        b = source(args.litter_dir, LITTER, channel)
        return byte(downsample(a * (1 - w) + b * w))
    detail = np.concatenate((xy, blend("Rough"), blend("AO")), axis=2)
    data = rgb.tobytes() + detail.tobytes()
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(b"AINCGND1" + struct.pack("<I", fnv1a(data)) + data)
    print(f"{args.output}: {args.output.stat().st_size} bytes; SHA256 "
          f"{hashlib.sha256(args.output.read_bytes()).hexdigest()}; litter weight mean={w.mean():.4f}")


if __name__ == "__main__":
    main()
