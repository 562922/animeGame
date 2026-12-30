"""Offline build of the bounded CC0 fern geometry and photo cutout atlas."""
import hashlib
import struct
import subprocess
import sys
import tempfile
from pathlib import Path
from PIL import Image
import numpy as np
from scipy.ndimage import distance_transform_edt

HASHES = {
    'fern_02_1k.gltf': '33974295ee19670af4877705fc7d91f33f42d6302f0d44a625e072271223031f',
    'fern_02.bin': 'fe1abb762bcbbc7ad9e86925c8080437a62add257d9280e9142fdc85c226e64c',
    'textures/fern_02_diff_1k.jpg': 'a828a6e7b4c01c826911e2eac4b3afc7457dab7b3b392a31c681ed88b7d50029',
    'textures/fern_02_alpha_1k.png': 'ea3c64284c7ebdeedf484d2d816eae92825ec526140c3bb83859ddc7a64001f9',
}
SIZE=256

def resize(data):
    return np.asarray(Image.fromarray(data.astype(np.float32)).resize((SIZE,SIZE),Image.Resampling.BOX))

def main():
    source,output=map(Path,sys.argv[1:3])
    blender=sys.argv[3] if len(sys.argv)>3 else 'blender'
    for f,h in HASHES.items():
        if hashlib.sha256((source/f).read_bytes()).hexdigest()!=h:
            raise ValueError(f"Incorrect source hash: {f}")
    with tempfile.TemporaryDirectory() as tmp:
        mesh=Path(tmp)/'mesh.bin'
        subprocess.run([blender,'--background','--factory-startup','--disable-autoexec','--python-exit-code','1','--python',
            str(Path(__file__).with_name('extract_fern.py').resolve()),'--',
            str((source/'fern_02_1k.gltf').resolve()),str(mesh)],check=True)
        geometry=mesh.read_bytes()
    assert len(geometry)==16+32*sum(struct.unpack('<4I',geometry[:16]))
    alpha=np.asarray(Image.open(source/'textures/fern_02_alpha_1k.png'),dtype=np.float32)/65535
    diffuse=np.asarray(Image.open(source/'textures/fern_02_diff_1k.jpg').convert('RGB'),dtype=np.float32)
    assert alpha.shape==(1024,1024) and diffuse.shape==(1024,1024,3)
    down=resize(alpha)
    rgb=np.stack([resize(diffuse[:,:,c]*alpha)/np.maximum(down,1e-7) for c in range(3)],axis=-1)
    # Transparent texels receive nearest visible color, not opaque atlas
    # background. Alpha itself is never modified by dilation.
    opacity=np.rint(np.clip(down,0,1)*255).astype(np.uint8)
    near=distance_transform_edt(opacity==0,return_distances=False,return_indices=True)
    rgb[opacity==0]=rgb[near[0],near[1]][opacity==0]
    rgba=np.dstack((np.rint(np.clip(rgb,0,255)).astype(np.uint8),opacity))[::-1].copy()
    payload=geometry+rgba.tobytes()
    checksum=2166136261
    for b in payload:
        checksum=((checksum^b)*16777619)&0xffffffff
    output.write_bytes(b'AINCFER1'+struct.pack('<I',checksum)+payload)
    print(output,output.stat().st_size,hashlib.sha256(output.read_bytes()).hexdigest(),"coverage",np.mean(opacity>=128))

if __name__=='__main__':
    main()
