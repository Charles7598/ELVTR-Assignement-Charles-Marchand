import bpy, bmesh, sys, heapq, os, math
from mathutils import Vector
sys.path.insert(0, r"E:/GitHub/BB/DarkTouch/UE5 Project/Tools/Blender/hero_v2")
import common as C
a = C.args(); bpy.ops.wm.open_mainfile(filepath=a[0]); out = a[1]; R = float(a[2]); apply = a[3] == "apply"
m = bpy.data.objects["SKM_Hero"]
bm = bmesh.new(); bm.from_mesh(m.data); bm.verts.ensure_lookup_table()
est = Vector((-0.373, -0.160, 0.811)); d = Vector((0.7, -0.7, 0.3)).normalized()
near = [v for v in bm.verts if (v.co - est).length < 0.03]
tip = max(near, key=lambda v: v.co.dot(d))
print("SPUR tip idx %d at %s (thumb tip at -0.386,-0.147,0.779)" % (tip.index, tuple(round(x,3) for x in tip.co)))
dist = {tip.index: 0.0}; pq = [(0.0, tip.index)]
while pq:
    g, i = heapq.heappop(pq)
    if g > dist[i] or g > R: continue
    for e in bm.verts[i].link_edges:
        j = e.other_vert(bm.verts[i]).index; ng = g + e.calc_length()
        if ng < dist.get(j, 9): dist[j] = ng; heapq.heappush(pq, (ng, j))
region = {i for i, g in dist.items() if g <= R}
print("SPUR region %d verts (geodesic radius %.3f)" % (len(region), R))
if apply:
    vs = [bm.verts[i] for i in region]
    boundary = {i for i in region if any(e.other_vert(bm.verts[i]).index not in region for e in bm.verts[i].link_edges)}
    inner = [bm.verts[i] for i in region - boundary]
    for it in range(300):
        new = {v.index: sum((e.other_vert(v).co for e in v.link_edges), Vector()) / len(v.link_edges) for v in inner}
        for v in inner: v.co = new[v.index]
    # light relax of a ring around the region to blend the seam
    ring = {e.other_vert(bm.verts[i]).index for i in region for e in bm.verts[i].link_edges} - region
    ring |= boundary
    for it in range(5):
        new = {i: sum((e.other_vert(bm.verts[i]).co for e in bm.verts[i].link_edges), Vector()) / len(bm.verts[i].link_edges) for i in ring}
        for i in ring: bm.verts[i].co = bm.verts[i].co.lerp(new[i], 0.5)
    tip2 = bm.verts[tip.index].co
    print("SPUR tip moved to %s" % (tuple(round(x,3) for x in tip2),))
    bm.to_mesh(m.data); m.data.update()
    bpy.ops.wm.save_as_mainfile(filepath=a[4])
else:
    vg = m.vertex_groups.new(name="spur")
    vg.add(list(region), 1.0, "REPLACE")
    # colour: material slot 2 on faces fully in region
    red = bpy.data.materials.new("red"); red.diffuse_color = (1, 0, 0, 1); m.data.materials.append(red)
    for p in m.data.polygons:
        if all(v in region for v in p.vertices): p.material_index = len(m.data.materials) - 1
cam = C.setup_camera(800); cam.data.type = "PERSP"
bpy.context.scene.display.shading.color_type = "MATERIAL" if not apply else "TEXTURE"
c = Vector((-0.40, -0.13, 0.78))
for n, dd in {"fo": (-0.7,-0.7,0), "f": (0,-1,0), "in": (0.9,-0.3,0.2)}.items():
    dd = Vector(dd).normalized(); cam.location = c + dd*0.25; cam.rotation_euler = (-dd).to_track_quat('-Z','Y').to_euler()
    bpy.context.scene.render.filepath = os.path.join(out, "spur_%s_%s.png" % ("after" if apply else "sel", n)); bpy.ops.render.render(write_still=True)
