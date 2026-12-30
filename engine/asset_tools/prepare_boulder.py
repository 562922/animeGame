"""Build a bounded redistributable runtime asset from verified CC0 source.
Usage: python3 engine/asset_tools/prepare_boulder.py SOURCE DEST [blender]
Requires Blender 4.3.2 for the offline conversion and Pillow/NumPy.
The runtime neither imports glTF nor requires Blender.
"""
import hashlib
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import numpy as np
from PIL import Image

HASHES = {
    'boulder_01_1k.gltf': '51487934db898b4c24072780a451e34eca5c02e3ada24a62bbc600bbc4019e92',
    'boulder_01.bin': '7f5b06503d62bd95bfe9c6b8a354a5cc8ff04a4d271a8cf87a3e3125db4232d7',
    'textures/boulder_01_arm_1k.jpg': 'c57187c5746b6be913fa53846cb44ff78743e7ca5000f131c9627b99563c2b87',
    'textures/boulder_01_diff_1k.jpg': 'c38f0e918f6dc16b8d386ba3cdd89805c78320c119a1ceec85856f82b09a65b8',
    'textures/boulder_01_nor_gl_1k.jpg': '0810cf6e89d89bb6eb065b4d2e2855288f5dcbd2c15c6e40ab90d462021b50aa',
}
SIZE = 256

def fnv(data):
    h = 2166136261
    for b in data:
        h = ((h ^ b) * 16777619) & 0xffffffff
    return h

def image(path):
    with Image.open(path) as im:
        assert im.size == (1024,1024)
        return np.array(im.convert('RGB').resize((SIZE,SIZE), Image.Resampling.LANCZOS).transpose(Image.Transpose.FLIP_TOP_BOTTOM))

def main():
    source, output = map(Path,sys.argv[1:3])
    blender = sys.argv[3] if len(sys.argv)>3 else 'blender'
    for f,h in HASHES.items():
        if hashlib.sha256((source/f).read_bytes()).hexdigest()!=h:
            raise ValueError(f"Incorrect source hash: {f}")
    with tempfile.TemporaryDirectory() as tmp:
        mesh = Path(tmp)/'mesh.bin'
        subprocess.run([blender,'--background','--factory-startup','--disable-autoexec','--python-exit-code','1','--python',
            str(Path(__file__).with_name('extract_boulder.py').resolve()),'--',
            str((source/'boulder_01_1k.gltf').resolve()),str(mesh)],check=True)
        geometry=mesh.read_bytes()
    diffuse=image(source/'textures/boulder_01_diff_1k.jpg')
    arm=image(source/'textures/boulder_01_arm_1k.jpg')
    norm=image(source/'textures/boulder_01_nor_gl_1k.jpg').astype(np.float32)
    xy=(norm[:,:,:2]-128.0)/127.0
    z=np.maximum(.02,(norm[:,:,2]-128.0)/127.0)
    length=np.sqrt(np.sum(xy*xy,axis=-1)+z*z)
    xy=xy/length[:,:,None]
    signed=np.rint(128+127*np.clip(xy,-1,1)).astype(np.uint8)
    color=np.dstack((diffuse,arm[:,:,0]))
    detail=np.dstack((signed,arm[:,:,1],np.full((SIZE,SIZE),255,dtype=np.uint8)))
    counts=struct.unpack('<3I',geometry[:12])
    assert len(geometry)==12+sum(counts)*48
    # Header includes checksummed counts and byte-exact maps. Fixed bounds
    # are also validated by the runtime before any GPU allocation.
    payload=geometry+color.tobytes()+detail.tobytes()
    output.parent.mkdir(parents=True,exist_ok=True)
    output.write_bytes(b'AINCROK1'+struct.pack('<I',fnv(payload))+payload)
    print(output,output.stat().st_size,hashlib.sha256(output.read_bytes()).hexdigest())
if __name__=='__main__':
    main()
