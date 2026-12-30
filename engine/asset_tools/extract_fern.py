"""Offline Blender 4.3.2 conversion of two verified Fern02 variants."""
import bpy
import bmesh
import math
import struct
import sys
from pathlib import Path
from mathutils import Vector

source, dest = map(Path, sys.argv[sys.argv.index("--")+1:])
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(source))
def y_up(v):
    return Vector((v.x, v.z, -v.y))

tiers = []
for name, original_count in (('fern_02_a', 784), ('fern_02_d', 816)):
    original = bpy.data.objects[name]
    assert len(original.data.polygons) == original_count
    bm = bmesh.new()
    bm.from_mesh(original.data)
    bmesh.ops.remove_doubles(bm, verts=list(bm.verts), dist=.000004)
    bm.to_mesh(original.data)
    bm.free()
    original.data.update()
    # Ignore the source display-grid translation, not the local plant shape.
    points = [y_up(v.co) for v in original.data.vertices]
    lo = Vector(tuple(min(v[i] for v in points) for i in range(3)))
    hi = Vector(tuple(max(v[i] for v in points) for i in range(3)))
    center = Vector((0, lo.y, 0))
    scale = max(abs(lo.x), abs(hi.x), abs(lo.z), abs(hi.z)) / .72
    assert .2 < scale < 1.5
    for target in (100, 260):
        obj = original.copy()
        obj.data = original.data.copy()
        bpy.context.collection.objects.link(obj)
        bpy.context.view_layer.objects.active = obj
        mod = obj.modifiers.new("Bounded frond detail", 'DECIMATE')
        mod.decimate_type = 'COLLAPSE'
        mod.ratio = target / len(original.data.polygons)
        mod.use_collapse_triangulate = True
        evaluated = obj.evaluated_get(bpy.context.evaluated_depsgraph_get())
        mesh = bpy.data.meshes.new_from_object(evaluated, preserve_all_data_layers=True, depsgraph=bpy.context.evaluated_depsgraph_get())
        mesh.calc_loop_triangles()
        uv = mesh.uv_layers.active
        assert uv
        data = bytearray()
        count = 0
        for tri in mesh.loop_triangles:
            positions = [(y_up(mesh.vertices[mesh.loops[i].vertex_index].co)-center)/scale for i in tri.loops]
            area = (positions[1]-positions[0]).cross(positions[2]-positions[0])
            if area.length_squared < 1e-14:
                continue
            for i,p in zip(tri.loops,positions):
                n = y_up(mesh.corner_normals[i].vector).normalized()
                if not all(math.isfinite(x) for x in n) or n.length_squared < .9:
                    n = area.normalized()
                u,v = uv.data[i].uv
                vals = (*p,*n,float(u),float(v))
                assert all(math.isfinite(x) for x in vals)
                data += struct.pack('<8f', *vals)
                count += 1
        assert 3 <= count <= (target+10)*3 and count%3 == 0, (target,count)
        print(f"{name}: {target} -> {count//3} triangles")
        tiers.append((count, data))
        bpy.data.meshes.remove(mesh)
        bpy.data.objects.remove(obj, do_unlink=True)
dest.write_bytes(struct.pack('<4I',*(count for count,_ in tiers))+b''.join(data for _,data in tiers))
