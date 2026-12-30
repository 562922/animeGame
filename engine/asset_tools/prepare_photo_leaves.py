"""Offline CC0 atlas preparation. Recombine isolated source leaf islands into
a deterministic new spray, with true alpha and alpha-aware downsampling."""
import hashlib
from pathlib import Path
import random
import math
import struct
import sys
import numpy as np
from PIL import Image, ImageDraw
from scipy.ndimage import distance_transform_edt, binary_opening, binary_dilation, label

HASHES = {
    'tree_small_02_leaves_alpha_1k.png': '4f143e2dda8a6a572f427ac378b92255d21761e4611de0d26e21816c01aa533b',
    'tree_small_02_leaves_diff_1k.jpg': '261e7d7a5ac7d2e16ea8823ff8510be8f3f615999724232994039ad2885e5c36',
}
SIZE = 256
# Carefully isolated atlas leaves in the 512px reference coordinate
# system; no sampling the solid right/bottom material islands.
# (center x/y, semiaxes, angle degrees). A soft elliptical support only
# masks adjacent atlas triangles; source alpha supplies the leaf edge.
ISLANDS = [
    (315,96,36,23,-9),
    (393,119,39,30,-48),
    (320,165,37,23,-9),
    (391,201,39,24,-12),
    (325,236,35,23,-8),
    (397,266,33,22,-7),
    (329,289,33,19,-3),
    (148,163,32,24,15),
    (63,254,35,21,-10),
    (167,230,37,24,-8),
]

def fnv(data):
    h = 2166136261
    for b in data:
        h=((h^b)*16777619)&0xffffffff
    return h

def leaf_islands(source):
    al=np.array(Image.open(source/'tree_small_02_leaves_alpha_1k.png'),dtype=np.float32)/65535.0
    rgb=np.array(Image.open(source/'tree_small_02_leaves_diff_1k.jpg').convert('RGB'))
    assert al.shape==(1024,1024) and rgb.shape==(1024,1024,3)
    leaves=[]
    for cx,cy,rx,ry,deg in ISLANDS:
        cx,cy,rx,ry=[v*2 for v in (cx,cy,rx,ry)]
        radius=int(max(rx,ry)+4)
        l=max(0,cx-radius);r=min(1024,cx+radius+1)
        t=max(0,cy-radius);b=min(1024,cy+radius+1)
        y,x=np.mgrid[t:b,l:r]
        angle=math.radians(deg);dx=x-cx;dy=y-cy
        u=(dx*math.cos(angle)+dy*math.sin(angle))/rx
        v=(-dx*math.sin(angle)+dy*math.cos(angle))/ry
        support=np.clip((1.05-np.sqrt(u*u+v*v))*15,0,1)
        alpha=np.rint(255*al[t:b,l:r]*support).astype(np.uint8)
        # Keep the broad blade, excluding detached UV-island fragments and
        # long thin triangles. The source edge/alpha remains inside a
        # slightly expanded connected photo leaf mask.
        q=np.arange(-3,4);disk=(q[:,None]**2+q[None,:]**2)<=9
        opened=binary_opening(alpha>=128,structure=disk)
        labels,n=label(opened)
        if not n:raise ValueError("No broad source leaf")
        counts=np.bincount(labels.ravel());counts[0]=0
        blade=binary_dilation(labels==counts.argmax(),structure=disk,iterations=2)
        alpha=np.where(blade,alpha,0).astype(np.uint8)
        cut=Image.fromarray(np.dstack((rgb[t:b,l:r],alpha)))
        # Rotate the atlas leaf to a roughly horizontal canonical axis,
        # then trim away empty padding. Photo colors and veins remain.
        cut=cut.rotate(deg,resample=Image.Resampling.BICUBIC,expand=True)
        bounds=cut.getbbox()
        if bounds is None:raise ValueError("Empty source island")
        cut=cut.crop(bounds)
        coverage=np.count_nonzero(np.array(cut)[:,:,3]>=128)/(cut.width*cut.height)
        if coverage<.20 or coverage>.95:raise ValueError(f"Unexpected source island coverage {coverage}")
        leaves.append(cut)
    return leaves

def build(source):
    leaves=leaf_islands(source)
    # Assemble a separate radiating spray, not a rectangular copy of an
    # atlas island or tree-model geometry.
    big=SIZE*2
    rng=random.Random(79143)
    canvas=Image.new('RGBA',(big,big),(0,0,0,0))
    stem=ImageDraw.Draw(canvas)
    specs=[]
    for branch in range(10):
        a=2*math.pi*branch/10+rng.uniform(-.14,.14)
        endpoint=(big*(.5+.40*math.cos(a)),big*(.5+.40*math.sin(a)))
        stem.line([(big*.5,big*.5),endpoint],fill=(79,89,39,255),width=2)
        for i in range(7):
            distance=.064+.052*i+rng.uniform(-.012,.012)
            side=-1 if i%2 else 1
            leafangle=a+side*rng.uniform(.52,1.1)
            # stagger alternating leaves outside the twig centerline.
            x=.5+distance*math.cos(a)+.032*math.cos(leafangle)
            y=.5+distance*math.sin(a)+.032*math.sin(leafangle)
            dx=x-.5;dy=y-.5;distance_to_center=math.hypot(dx,dy)
            if distance_to_center>.365:
                x=.5+dx*.365/distance_to_center;y=.5+dy*.365/distance_to_center
            specs.append((x,y,leafangle,rng.uniform(.105,.145),rng.choice(leaves),rng.uniform(.89,1.13)))
    # Inner leaves go underneath the outer shoots; draw in stable order.
    for x,y,angle,length,src,variation in specs:
        target=max(2,int(length*big))
        leaf=src.resize((target,max(2,int(target*src.height/src.width))),Image.Resampling.LANCZOS)
        data=np.array(leaf)
        data[:,:,:3]=np.rint(np.minimum(255,data[:,:,:3].astype(np.float32)*variation)).astype(np.uint8)
        leaf=Image.fromarray(data).rotate(-math.degrees(angle),Image.Resampling.BICUBIC,expand=True)
        canvas.alpha_composite(leaf,(round(x*big-leaf.width/2),round(y*big-leaf.height/2)))
    # PIL resamples RGBA in premultiplied form. Fill transparent RGB with
    # nearest retained foliage color for interpolation at alpha-tested edges.
    final=np.array(canvas.resize((SIZE,SIZE),Image.Resampling.LANCZOS))
    retained=final[:,:,3]>=64
    nearest=distance_transform_edt(~retained,return_distances=False,return_indices=True)
    outside=final[:,:,3]<8
    final[outside,:3]=final[nearest[0][outside],nearest[1][outside],:3]
    coverage=np.count_nonzero(final[:,:,3]>=128)/(SIZE*SIZE)
    if not .18<coverage<.58:raise ValueError(f"Unexpected assembled coverage {coverage}")
    # Flip rows for engine's v=0 lower edge, no texture fetch at runtime.
    return final[::-1].copy(),coverage

def main():
    source,output=map(Path,sys.argv[1:3])
    for name,h in HASHES.items():
        if hashlib.sha256((source/name).read_bytes()).hexdigest()!=h:raise ValueError(name)
    pixels,coverage=build(source)
    payload=pixels.tobytes()
    output.parent.mkdir(parents=True,exist_ok=True)
    output.write_bytes(b'AINCLET1'+struct.pack('<I',fnv(payload))+payload)
    if len(sys.argv)>3:Image.fromarray(pixels[::-1]).save(sys.argv[3])
    print(output,output.stat().st_size,hashlib.sha256(output.read_bytes()).hexdigest(),f"coverage {coverage:.5f}")
if __name__=='__main__':main()
