#!/usr/bin/env python3
"""Prepare ambientCG's CC0 Ground037 from the verified 1K JPEG source maps.

No network access at preparation or runtime. See engine/assets/README.md.
"""
import argparse
import hashlib
from pathlib import Path
import struct

import numpy as np
from PIL import Image

from prepare_rock_ground import byte, downsample, fnv1a

SOURCES = {
    "Color": "d92bec8a35b9cb16ec79b421ca0f572a7400286eae109beafa266629ef49a6cf",
    "NormalGL": "ea59dbdcfa5bf2f28bdd4aa896d4e5f96c4cce5939100dcc6db4bbbcdebfe38d",
    "Roughness": "3786b088e981aae562f06b6477972d379cffd09a5cc542ab42f9ffd94f9bcb0e",
    "AmbientOcclusion": "8afe189ae915888551076cb279f6282c84255e4b2bdb2c4ce8c1c891074245ef",
}

def source(folder, kind, mode):
    path=folder / f"Ground037_1K-JPG_{kind}.jpg"
    if hashlib.sha256(path.read_bytes()).hexdigest() != SOURCES[kind]:
        raise ValueError(f"Source checksum mismatch: {path.name}")
    with Image.open(path) as image:
        if image.size != (1024, 1024) or image.mode != mode:
            raise ValueError(f"Unexpected source image: {path.name}")
        raw=np.asarray(image,dtype=np.float32)[::-1] / 255.0
        return raw[..., None] if mode=="L" else raw

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source_dir",type=Path)
    parser.add_argument("output",type=Path)
    args=parser.parse_args()
    diffuse=source(args.source_dir,"Color","RGB")
    linear=np.where(diffuse<=.04045,diffuse/12.92,((diffuse+.055)/1.055)**2.4)
    linear=downsample(linear)
    rgb=byte(np.where(linear<=.0031308,12.92*linear,1.055*linear**(1/2.4)-.055))
    normal=downsample(source(args.source_dir,"NormalGL","RGB")*2-1)
    normal/=np.maximum(np.linalg.norm(normal,axis=2,keepdims=True),1e-6)
    xy=np.rint(128+127*np.clip(normal[:,:,:2],-1,1)).astype(np.uint8)
    rough=byte(downsample(source(args.source_dir,"Roughness","L")))
    ao=byte(downsample(source(args.source_dir,"AmbientOcclusion","L")))
    detail=np.concatenate((xy,rough,ao),axis=2)
    data=rgb.tobytes()+detail.tobytes()
    args.output.parent.mkdir(parents=True,exist_ok=True)
    args.output.write_bytes(b"AINCGND1"+struct.pack("<I",fnv1a(data))+data)
    print(f"{args.output}: {args.output.stat().st_size} bytes; SHA256 "
          f"{hashlib.sha256(args.output.read_bytes()).hexdigest()}")
if __name__=="__main__":
    main()
