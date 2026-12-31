"""Offline CC0 head conversion. Run with Blender's bundled Python:
blender -b --factory-startup -t 2 --python engine/asset_tools/build_human_head.py -- base.obj engine/assets/original_head.human

The source must be the verified MakeHuman hm08 base.obj revision documented
in engine/assets/README.md; only the body head/neck and eye helper bounds are
used. No full-body/helper geometry, executable upstream code or Blender
runtime dependency is included. Hair/eye geometry and vertex pigmentation
are authored here. Decimation is an offline authoring step.
"""
import bpy
import hashlib
import math
import struct
import sys
from mathutils import Vector
from pathlib import Path

SOURCE_SHA = "8e761e6624b8f54536409135d1636da63b32486a90d4897f84e121d144f6fb4c"
args = sys.argv[sys.argv.index("--")+1:]
if len(args) not in (2,3) or (len(args)==3 and args[2]!="--compact"):
    raise ValueError("Expected source output [--compact]")
source, output = map(Path, args[:2])
compact_lod = len(args)==3
raw = source.read_bytes()
if hashlib.sha256(raw).hexdigest() != SOURCE_SHA:
    raise ValueError("Unexpected upstream mesh revision")
verts, faces, groups = [], [], {}
group = ""
for line in raw.decode("utf-8").splitlines():
    t = line.split()
    if not t:
        continue
    if t[0] == "v":
        verts.append(Vector(tuple(map(float, t[1:4]))))
    elif t[0] == "g":
        group = t[1]
    elif t[0] == "f":
        f = [int(k.split("/")[0])-1 for k in t[1:]]
        if group == "body":
            faces.append(f)
        elif group in ("helper-l-eye", "helper-r-eye"):
            groups.setdefault(group, set()).update(f)
assert len(verts) == 19158 and len(faces) == 13378

def transform(p, anatomy=False):
    x,y,z=p.x,p.y,p.z
    if anatomy:
        # Retain a more neutral, almond-like eyelid opening. The old
        # large rim lift made the visible eye nearly circular; the
        # smaller symmetric lift leaves the original helper geometry
        # and eyeball bounds exactly untouched.
        front=max(0.,min(1.,(z-1.18)/.16))
        rim=front*math.exp(-((abs(x)-.308)/.20)**4-((y-7.284)/.19)**4)
        y+=.025*math.tanh((y-7.284)/.055)*rim
    q=Vector((x*.135, 1.893+(y-8.4913)*.14, (z-.58)*.122))
    if anatomy and q.y<1.56:
        # The source crop flares into the collar. Taper and sink the
        # open rim into the armored tunic rather than exposing an edge.
        t=max(0.,min(1.,(1.56-q.y)/.051))
        q.x*=1.-.30*t;q.z*=1.-.24*t
        q.y-=.025*t
    return q

def inverse(p):
    return p.x/.135, (p.y-1.893)/.14+8.4913, p.z/.122+.58

# Clip a polygon at a continuous scalar field. Reuse matching vertices at
# shared source edges via quantized positions when building offline meshes.
def clipped(poly, distance):
    out=[]
    for a,b in zip(poly,poly[1:]+poly[:1]):
        da,db=distance(a),distance(b)
        if da>=0:
            out.append(a.copy())
        if (da>=0)!=(db>=0):
            out.append(a.lerp(b, da/(da-db)))
    return out

def unique_mesh(polygons):
    positions, indices, lookup=[],[],{}
    for poly in polygons:
        corners=[]
        for p in poly:
            key=tuple(round(float(x),7) for x in p)
            if key not in lookup:
                lookup[key]=len(positions)
                positions.append(p)
            corners.append(lookup[key])
        if len(set(corners))>=3:
            indices.append(corners)
    return positions,indices

# Retain only a closed-in-X/Z head/neck region above the collar cut.
source_head=[]
for f in faces:
    if max(verts[k].y for k in f)<5.75:
        continue
    poly=clipped([verts[k] for k in f],lambda p:p.y-5.75)
    if len(poly)>=3:
        source_head.append(poly)

def decimate(polys, target, name):
    v,f=unique_mesh(polys)
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata([tuple(x) for x in v],[],f)
    mesh.update()
    obj=bpy.data.objects.new(name,mesh)
    bpy.context.collection.objects.link(obj)
    bpy.context.view_layer.objects.active=obj
    obj.select_set(True)
    mesh.calc_loop_triangles()
    mod=obj.modifiers.new("Bounded offline simplification","DECIMATE")
    mod.ratio=min(1.,target/len(mesh.loop_triangles))
    mod.use_collapse_triangulate=True
    bpy.ops.object.modifier_apply(modifier=mod.name)
    result=obj.data
    result.calc_loop_triangles()
    return result

skin_mesh=decimate([[transform(p,True) for p in poly] for poly in source_head],800 if compact_lod else 1800,"original-head-skin")

# Scalp overlay clipped from the source head, kept above ears and forehead.
# Offset before simplification to form a coherent cropped hair shell.
def hair_field(p):
    f=max(0.,min(1.,(p.z-.55)/.95))
    side=min(1.,abs(p.x)/.75)
    return min(p.y-(7.03+.73*f+.16*side+.035*math.sin(p.x*6.5)),
               .80-abs(p.x)+.24*max(0.,p.y-7.40))
hair_polys=[]
for poly in source_head:
    scalp=clipped(poly,hair_field)
    if len(scalp)<3:
        continue
    out=[]
    for p in scalp:
        q=transform(p)
        # Artist-authored rounded radial locks, with modest directional
        # breakup. The hairline hugs the skin; crown retains more volume.
        radial=Vector((q.x,(q.y-1.71)*.75,q.z))
        if radial.length<.0001: radial=Vector((0,1,0))
        radial.normalize()
        angle=math.atan2(q.x,q.z)
        t=max(0.,min(1.,(p.y-7.15)/1.25))
        lift=.006+.007*t+.005*max(0.,math.sin(5*angle+4*t))**2*t
        out.append(q+radial*lift)
    hair_polys.append(out)
hair_mesh=decimate(hair_polys,200 if compact_lod else 360,"original-head-hair")

def skin_color(p):
    x,y,z=inverse(p)
    front=max(0.,min(1.,(z-1.0)/.30))
    cheek=front*math.exp(-((abs(x)-.52)/.23)**2-((y-7.05)/.33)**2)
    lip=front*math.exp(-(x/.34)**4-((y-6.67)/.087)**2)
    # Soft tapered brow pigmentation follows a shallow arch instead
    # of the previous dark rectangular footprint on coarse meshes.
    arch=7.49+.05*abs(x)+.027*math.exp(-((abs(x)-.39)/.16)**2)
    brow=front*math.exp(-((abs(x)-.31)/.21)**2-((y-arch)/.061)**2)
    beard=front*math.exp(-((y-6.27)/.23)**2)*.5
    base=[184+9*cheek-20*lip-55*brow-10*beard,
          138-7*cheek-36*lip-47*brow-8*beard,
          104-4*cheek-20*lip-36*brow-5*beard]
    return tuple(round(max(0,min(255,c))) for c in base)+(255,)

def hair_color(p):
    a=math.atan2(p.x,p.z)
    t=(p.y-1.70)*4.
    w=.5+.5*math.cos(5*a+3*t)
    return (round(36+12*w),round(27+9*w),round(20+7*w),255)

def mesh_data(mesh,color,kind):
    # Blender evaluates smooth vertex normals from decimated geometry.
    count=len(mesh.vertices)
    positions=[v.co.copy() for v in mesh.vertices]
    normals=[v.normal.copy().normalized() for v in mesh.vertices]
    rows=[]
    for p,n in zip(positions,normals):
        u=.5+math.atan2(p.x,max(-.2,p.z))/(2*math.pi)
        v=max(0.,min(1.,(p.y-1.46)/.46))
        rows.append((tuple(p),tuple(n),(u,v),color(p)))
    idx=[]
    for tri in mesh.loop_triangles:
        a,b,c=tri.vertices
        # The native client's sculpt convention is clockwise.
        if (positions[b]-positions[a]).cross(positions[c]-positions[a]).length_squared<=1e-14:
            continue
        # A heavily simplified crease can have a face whose averaged
        # smooth vertex normals point to its opposite half-space. Preserve
        # the original face winding, split that face's vertices and use its
        # own normal rather than flipping a watertight surface or loosening
        # the runtime's winding check.
        face_normal=(positions[b]-positions[a]).cross(positions[c]-positions[a])
        if compact_lod and face_normal.dot(normals[a]+normals[b]+normals[c])<=0:
            normal=tuple(face_normal.normalized())
            first=len(rows)
            for k in (a,c,b):
                p,_,uv,col=rows[k]
                rows.append((p,normal,uv,col))
            idx.extend((first,first+1,first+2))
        else:
            idx.extend((a,c,b))
    return rows,idx

skin_rows,skin_indices=mesh_data(skin_mesh,skin_color,0)
hair_rows,hair_indices=mesh_data(hair_mesh,hair_color,1)

# Original eye spheres fitted to the verified helper bounds. Simple
# tessellated pupils/irises are vertex colors, not photographs.
eye_rows,eye_indices=[],[]
slices=10 if compact_lod else 16
angles=([0.,.14,.40,.50,.94,1.85,math.pi] if compact_lod else
        [0.,.14,.25,.40,.50,.66,.94,1.32,1.85,2.44,math.pi])
for key in ("helper-l-eye","helper-r-eye"):
    p=[verts[i] for i in groups[key]]
    lo=Vector(tuple(min(v[i] for v in p) for i in range(3)))
    hi=Vector(tuple(max(v[i] for v in p) for i in range(3)))
    center=transform((lo+hi)*.5)
    radii=Vector(((hi.x-lo.x)*.0675,(hi.y-lo.y)*.07,(hi.z-lo.z)*.061))
    # Slight depth lift to put the colored cornea against the eyelid.
    center.z+=.001
    base=len(eye_rows)
    for i,theta in enumerate(angles):
        for j in range(slices+1):
            phi=2*math.pi*(j%slices)/slices
            d=Vector((math.sin(theta)*math.cos(phi),math.sin(theta)*math.sin(phi),math.cos(theta)))
            point=center+Vector(tuple(d[k]*radii[k] for k in range(3)))
            normal=Vector(tuple(d[k]/radii[k] for k in range(3))).normalized()
            if theta<.15: color=(21,18,15,255)
            elif theta<=.40: color=(64+round(12*math.sin(phi*5)**2),48,30,255)
            elif theta<=.50: color=(55,44,35,255)
            else: color=(180,170,155,255)
            eye_rows.append((tuple(point),tuple(normal),(j/slices,i/(len(angles)-1)),color))
    stride=slices+1
    for i in range(len(angles)-1):
        for j in range(slices):
            a=base+i*stride+j;b=a+1;d=a+stride;c=d+1
            for f in ((a,c,b),(a,d,c)):
                p0,p1,p2=[Vector(eye_rows[k][0]) for k in f]
                if (p1-p0).cross(p2-p0).length_squared<=1e-14:continue
                nn=sum((Vector(eye_rows[k][1]) for k in f),Vector((0,0,0)))
                if (p2-p0).cross(p1-p0).dot(nn)<0:f=(f[0],f[2],f[1])
                eye_indices.extend(f)

# Remove vertices no longer referenced after collapsed pole/triangle removal.
def compact(rows,indices):
    used=sorted(set(indices));remap={old:i for i,old in enumerate(used)}
    return [rows[i] for i in used],[remap[i] for i in indices]

data=b"AHM1"+struct.pack("<I",3)
for tag,(rows,idx) in enumerate(((skin_rows,skin_indices),(hair_rows,hair_indices),(eye_rows,eye_indices))):
    rows,idx=compact(rows,idx)
    print("part",tag,"vertices",len(rows),"triangles",len(idx)//3,
          "bounds",[(min(v[0][i] for v in rows),max(v[0][i] for v in rows)) for i in range(3)])
    assert 3<=len(rows)<=4096 and len(idx)%3==0 and max(idx)<len(rows)
    data+=struct.pack("<III",tag,len(rows),len(idx))
    for p,n,uv,c in rows:
        data+=struct.pack("<8f4B",*p,*n,*uv,*c)
    data+=struct.pack("<"+"H"*len(idx),*idx)
checksum=2166136261
for byte in data[4:]:
    checksum=((checksum^byte)*16777619)&0xffffffff
data=data[:4]+struct.pack("<I",checksum)+data[4:]
output.write_bytes(data)
print("wrote",output,len(data),hashlib.sha256(data).hexdigest())
