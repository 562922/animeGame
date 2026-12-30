"""Run under Blender 4.3.2, offline, on the verified CC0 glTF only."""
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
objects = [o for o in bpy.context.scene.objects if o.type == 'MESH']
assert len(objects) == 1
original = objects[0]
assert len(original.data.polygons) == 66122
# glTF splits vertices at UV/normal seams. Weld position duplicates while
# retaining per-corner UVs so the quadric decimator can operate on topology.
bm=bmesh.new();bm.from_mesh(original.data)
bmesh.ops.remove_doubles(bm,verts=list(bm.verts),dist=0.000004)
bm.to_mesh(original.data);bm.free();original.data.update()
print("Welded",len(original.data.vertices),len(original.data.polygons))

def y_up(v):
    return Vector((v.x, v.z, -v.y))

world = original.matrix_world
points = [y_up(world @ v.co) for v in original.data.vertices]
lo = Vector(tuple(min(v[i] for v in points) for i in range(3)))
hi = Vector(tuple(max(v[i] for v in points) for i in range(3)))
center = Vector(((lo.x+hi.x)/2, lo.y, (lo.z+hi.z)/2))
scale = max(hi.x-lo.x, hi.z-lo.z)/2
assert 0.5 < scale < 2
normal_matrix = world.to_3x3().inverted().transposed()
tangent_matrix = world.to_3x3()

tiers = []
# Fixed light proxy, distant visible, near visible.
for target in (60, 260, 800):
    obj = original.copy()
    obj.data = original.data.copy()
    bpy.context.collection.objects.link(obj)
    bpy.context.view_layer.objects.active = obj
    mod = obj.modifiers.new("Bounded offline decimation", 'DECIMATE')
    mod.decimate_type = 'COLLAPSE'
    mod.ratio = target / len(original.data.polygons)
    mod.use_collapse_triangulate = True
    evaluated = obj.evaluated_get(bpy.context.evaluated_depsgraph_get())
    mesh = bpy.data.meshes.new_from_object(evaluated, preserve_all_data_layers=True, depsgraph=bpy.context.evaluated_depsgraph_get())
    mesh.calc_loop_triangles()
    uv = mesh.uv_layers.active
    assert uv is not None
    # UV tangent vectors are stored in the same Y-up coordinate convention
    # as the geometry; texture rows are flipped at packaging time.
    uv_values = [tuple(x.uv) for x in uv.data]
    print("UV data", len(uv_values), min(x[0] for x in uv_values), max(x[0] for x in uv_values), sum(not all(math.isfinite(v) for v in x) for x in uv_values))
    mesh.calc_tangents(uvmap=uv.name)
    vertices = bytearray()
    count = 0
    for tri in mesh.loop_triangles:
        positions = [y_up(world @ mesh.vertices[mesh.loops[i].vertex_index].co) for i in tri.loops]
        area = (positions[1]-positions[0]).cross(positions[2]-positions[0])
        if area.length_squared < 1e-14:
            continue
        for i, p in zip(tri.loops, positions):
            loop = mesh.loops[i]
            n = y_up(normal_matrix @ mesh.corner_normals[i].vector).normalized()
            if not all(math.isfinite(x) for x in n) or n.length_squared < .9:
                n = area.normalized()
            t = y_up(tangent_matrix @ loop.tangent)
            t -= n*n.dot(t)
            if not all(math.isfinite(x) for x in t) or t.length_squared < 1e-10:
                # Degenerate UV on decimated face: deterministic orthogonal
                # fallback keeps normal mapping finite.
                helper = Vector((0,1,0)) if abs(n.y)<.9 else Vector((1,0,0))
                t = helper.cross(n)
            t.normalize()
            p = (p-center)/scale + Vector((0,-.22,0))
            u, v = uv_values[i]
            vals = (*p, *n, *t, -1.0 if loop.bitangent_sign < 0 else 1.0, float(u), float(v))
            assert all(math.isfinite(x) for x in vals), vals
            vertices += struct.pack('<12f', *vals)
            count += 1
    assert 3 <= count <= (target+10)*3 and count%3 == 0, (target,count)
    print(f"LOD target {target}: {count//3} triangles")
    tiers.append((count, vertices))
    bpy.data.meshes.remove(mesh)
    bpy.data.objects.remove(obj, do_unlink=True)

dest.write_bytes(struct.pack('<3I',*(count for count,_ in tiers))+b''.join(data for _,data in tiers))
