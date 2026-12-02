import bpy, bmesh, sys, os, math
from mathutils import Vector
sys.path.insert(0, r"E:/GitHub/BB/DarkTouch/UE5 Project/Tools/Blender/hero_v2")
import common as C
D = r"E:/GitHub/BB/DarkTouch/Art/Characters/Hero_Meshy_v4/Meshy_AI__1102160129_texture"
C.TEX = {"base": D+".png", "metallic": D+"_metallic.png", "normal": D+"_normal.png", "roughness": D+"_roughness.png"}
out = C.args()[0]
C.empty_scene()
objs = C.import_fbx(D + ".fbx")
print("V4 objects", [(o.name, o.type) for o in objs])
m = next(o for o in objs if o.type == "MESH")
for o in objs:
    if o.type != "MESH": 
        bpy.data.objects.remove(o)
bpy.context.view_layer.objects.active = m
m.select_set(True)
bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
me = m.data
vs = [v.co for v in me.vertices]
lo = Vector((min(v.x for v in vs), min(v.y for v in vs), min(v.z for v in vs)))
hi = Vector((max(v.x for v in vs), max(v.y for v in vs), max(v.z for v in vs)))
print("V4 verts %d tris %d bounds %s %s height %.3f" % (len(vs), sum(len(p.vertices)-2 for p in me.polygons), tuple(round(x,3) for x in lo), tuple(round(x,3) for x in hi), hi.z-lo.z))
bm = bmesh.new(); bm.from_mesh(me)
# islands
bm.verts.ensure_lookup_table()
seen = set(); islands = []
for v in bm.verts:
    if v.index in seen: continue
    stack=[v]; seen.add(v.index); n=0
    while stack:
        a=stack.pop(); n+=1
        for e in a.link_edges:
            b=e.other_vert(a)
            if b.index not in seen: seen.add(b.index); stack.append(b)
    islands.append(n)
print("V4 islands", len(islands), sorted(islands, reverse=True)[:8])
print("V4 non-manifold edges", sum(1 for e in bm.edges if not e.is_manifold))
# arm reach: extreme x per side at shoulder height band, and shoulder width estimate
H = hi.z - lo.z
cx = (lo.x+hi.x)/2
left = max(vs, key=lambda v: v.x); right = min(vs, key=lambda v: v.x)
print("V4 center x %.3f; +X tip %s dist %.3f ; -X tip %s dist %.3f" % (cx, tuple(round(c,3) for c in left), left.x-cx, tuple(round(c,3) for c in right), cx-right.x))
# body center via torso band (z 0.55-0.7 H) median x
band = sorted(v.x for v in vs if lo.z+0.55*H < v.z < lo.z+0.65*H and abs(v.x-cx) < 0.25)
bc = band[len(band)//2]
print("V4 torso centre x %.3f -> +X reach %.3f, -X reach %.3f" % (bc, left.x-bc, bc-right.x))
bm.free()
m.data.materials.clear(); m.data.materials.append(C.textured_material())
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out, "v4_src.blend"))
cam = C.setup_camera(1000)
def shot(name, loc, rot, scale):
    cam.location = loc; cam.rotation_euler = rot; cam.data.ortho_scale = scale
    bpy.context.scene.render.filepath = os.path.join(out, name + ".png")
    bpy.ops.render.render(write_still=True)
mid = (lo+hi)/2
shot("front", (mid.x, lo.y-3, mid.z), (math.radians(90),0,0), max(hi.x-lo.x, H)*1.05)
shot("side", (hi.x+3, mid.y, mid.z), (math.radians(90),0,math.radians(90)), max(hi.y-lo.y, H)*1.05)
# hands: camera above each hand tip looking down and from front
for nm, tip in (("handP", left), ("handN", right)):
    shot(nm+"_front", (tip.x - (0.1 if nm=="handP" else -0.1), lo.y-3, tip.z), (math.radians(90),0,0), 0.35)
    shot(nm+"_top", (tip.x - (0.1 if nm=="handP" else -0.1), tip.y, hi.z+3), (0,0,0), 0.35)
    shot(nm+"_under", (tip.x - (0.1 if nm=="handP" else -0.1), tip.y, lo.z-3), (math.radians(180),0,0), 0.35)
