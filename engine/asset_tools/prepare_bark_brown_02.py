#!/usr/bin/env python3
"""Offline preparation of the verified CC0 Bark Brown 02 asset, no runtime download."""
import argparse
import hashlib
from pathlib import Path
import struct
import numpy as np
from PIL import Image
from prepare_rock_ground import SIZE, downsample, byte, fnv1a

SOURCES = {
    "diff": "920fa0bed0c9d78c1d530e99795113afd532d7db746de440f4a85d7c83ed0f1a",
    "nor_gl": "0d5e691e8ad8bcd093a3587887fda2a6b4a948b5708a4f256f7919584c6eb857",
    "arm": "6bd86d37b3b9b40cc30a4b661e382ec41fa7463a8b1144ff44708b19fa675af1",
}
def source(folder,kind):
    path=folder/f"bark_brown_02_{kind}_1k.jpg"
    if hashlib.sha256(path.read_bytes()).hexdigest()!=SOURCES[kind]:
        raise ValueError(f"Incorrect source hash: {path.name}")
    with Image.open(path) as im:
        if im.size!=(1024,1024) or im.mode!="RGB":
            raise ValueError("Unexpected source image")
        return np.asarray(im,dtype=np.float32)[::-1]/255.0

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source_dir",type=Path)
    parser.add_argument("output",type=Path)
    args=parser.parse_args()
    diffuse=source(args.source_dir,"diff")
    linear=np.where(diffuse<=.04045,diffuse/12.92,((diffuse+.055)/1.055)**2.4)
    linear=downsample(linear)
    rgb=byte(np.where(linear<=.0031308,12.92*linear,1.055*linear**(1/2.4)-.055))
    normal=downsample(source(args.source_dir,"nor_gl")*2-1)
    normal/=np.maximum(np.linalg.norm(normal,axis=2,keepdims=True),1e-6)
    xy=np.rint(128+127*np.clip(normal[:,:,:2],-1,1)).astype(np.uint8)
    arm=byte(downsample(source(args.source_dir,"arm")))
    detail=np.concatenate((xy,arm[:,:,1:2],arm[:,:,0:1]),axis=2)
    assert rgb.shape==(SIZE,SIZE,3) and detail.shape==(SIZE,SIZE,4)
    data=rgb.tobytes()+detail.tobytes()
    args.output.parent.mkdir(parents=True,exist_ok=True)
    args.output.write_bytes(b"AINCGND1"+struct.pack("<I",fnv1a(data))+data)
    print(args.output,args.output.stat().st_size,hashlib.sha256(args.output.read_bytes()).hexdigest())
if __name__=="__main__":
    main()
