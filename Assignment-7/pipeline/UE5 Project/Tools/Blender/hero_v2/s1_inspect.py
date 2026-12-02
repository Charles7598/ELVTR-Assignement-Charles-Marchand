"""Hero v2, step 1: imports the Meshy source as delivered, reports its size / pose / topology and renders it.
usage: blender -b --factory-startup --python-exit-code 1 -P s1_inspect.py -- <out_dir>"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy, bmesh
import common as C

out = C.args()[0]
os.makedirs(out, exist_ok=True)
C.empty_scene()
objs = C.import_fbx(C.SRC_FBX)
mesh = next(o for o in objs if o.type == "MESH")
print("S1 objects", [(o.type, o.name, tuple(round(x, 3) for x in o.scale), tuple(round(x, 3) for x in o.rotation_euler)) for o in objs])
me = mesh.data
lo, hi = C.bounds([mesh])
print("S1 verts=%d faces=%d bounds lo=%s hi=%s dims=%s uv=%d mats=%s" % (
    len(me.vertices), len(me.polygons), tuple(round(x, 3) for x in lo), tuple(round(x, 3) for x in hi),
    tuple(round(x, 3) for x in (hi - lo)), len(me.uv_layers), [m.name for m in me.materials]))
bm = bmesh.new(); bm.from_mesh(me)
islands = 0
seen = set()
for v in bm.verts:
    if v.index in seen:
        continue
    islands += 1
    stack = [v]; seen.add(v.index)
    while stack:
        x = stack.pop()
        for e in x.link_edges:
            y = e.other_vert(x)
            if y.index not in seen:
                seen.add(y.index); stack.append(y)
nonman = sum(1 for e in bm.edges if not e.is_manifold)
bound = sum(1 for e in bm.edges if e.is_boundary)
print("S1 islands=%d nonmanifold_edges=%d boundary_edges=%d" % (islands, nonman, bound))
# arm span at shoulder height -> T or A pose
zs = [mesh.matrix_world @ me.vertices[i].co for i in range(0, len(me.vertices), 50)]
H = hi.z - lo.z
for frac in (0.95, 0.85, 0.8, 0.75, 0.7, 0.6, 0.5):
    band = [p.x for p in zs if abs((p.z - lo.z) / H - frac) < 0.01]
    if band:
        print("S1 width at %.2f H: %.3f" % (frac, max(band) - min(band)))
mesh.data.materials.clear()
mesh.data.materials.append(C.textured_material())
cam = C.setup_camera(900)
for yaw, tag in ((0, "front"), (90, "left"), (180, "back"), (270, "right")):
    C.shoot(cam, [mesh], os.path.join(out, "src_%s.png" % tag), yaw)
print("S1 done")
