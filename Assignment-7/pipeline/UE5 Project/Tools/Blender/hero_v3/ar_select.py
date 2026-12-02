import bpy, bmesh, sys, os, math, heapq
from mathutils import Vector
sys.path.insert(0, r"E:/GitHub/BB/DarkTouch/UE5 Project/Tools/Blender/hero_v2")
import common as C
out = C.args()[0]
bpy.ops.wm.open_mainfile(filepath=os.path.join(out, "acc_src.blend"))
m = next(o for o in bpy.data.objects if o.type == "MESH")
W = m.matrix_world
me = m.data
co = [W @ v.co for v in me.vertices]
# --- strand
bm = bmesh.new(); bm.from_mesh(me); bm.verts.ensure_lookup_table()
def nearest_front(x, z, r=0.015):
    c = [i for i, p in enumerate(co) if abs(p.x - x) < r and abs(p.z - z) < r]
    return min(c, key=lambda i: co[i].y) if c else None
def geo(src, R):
    d = {src: 0.0}; pq = [(0.0, src)]
    while pq:
        g, i = heapq.heappop(pq)
        if g > d[i] or g > R: continue
        for e in bm.verts[i].link_edges:
            j = e.other_vert(bm.verts[i]).index; ng = g + (co[i] - co[j]).length
            if ng < d.get(j, 9) and ng <= R: d[j] = ng; heapq.heappush(pq, (ng, j))
    return set(d)
t1 = nearest_front(-0.36, 1.236); t2 = nearest_front(-0.384, 1.362)
print("SEL tips", t1, co[t1] if t1 is not None else None, t2, co[t2] if t2 is not None else None)
R1, R2 = float(C.args()[1]), float(C.args()[2])
strand = geo(t1, R1) | geo(t2, R2)
print("SEL strand verts", len(strand))
# --- left strips: olive texels, left side, below shoulder, dominated by arm bones
img = bpy.data.images.load(r"E:/GitHub/BB/DarkTouch/Art/Characters/Hero_Meshy_v3/Meshy_AI__1102125424_texture.png")
w, h = img.size; px = img.pixels[:]
uv = me.uv_layers.active.data
vuv = {}
for poly in me.polygons:
    for li in poly.loop_indices:
        vuv[me.loops[li].vertex_index] = uv[li].uv
def col(i):
    u, v = vuv[i]; x = min(w-1, max(0, int(u * w))); y = min(h-1, max(0, int(v * h))); k = (y * w + x) * 4
    return px[k], px[k+1], px[k+2]
names = {g.index: g.name for g in m.vertex_groups}
ARM = ("upperarm_l", "lowerarm_l", "hand_l", "cc_base_l_upperarmtwist", "cc_base_l_forearmtwist", "cc_base_l_elbowsharebone")
def olive(c):
    r, g, b = c
    return g > b * 1.08 and g >= r * 0.92 and 0.08 < g < 0.6
strips = set()
for v in me.vertices:
    p = co[v.index]
    if p.x < 0.17 or p.z > 1.40 or p.z < 0.6:
        continue
    ws = sorted(((g.weight, names[g.group]) for g in v.groups), reverse=True)
    if not ws or not ws[0][1].startswith(ARM):
        continue
    if olive(col(v.index)):
        strips.add(v.index)
print("SEL strips raw", len(strips))
# keep connected components of size >= 30 (drops speckles on the sleeve)
seen = set(); keep = set()
for s in strips:
    if s in seen: continue
    comp = []; st = [s]; seen.add(s)
    while st:
        a = st.pop(); comp.append(a)
        for e in bm.verts[a].link_edges:
            b = e.other_vert(bm.verts[a]).index
            if b in strips and b not in seen: seen.add(b); st.append(b)
    if len(comp) >= 30: keep |= set(comp)
print("SEL strips kept", len(keep))
# grow over the strip edges (darker texels): arm-weighted left-side neighbours, never black leather
def lum(c): return max(c)
GROW = int(C.args()[3]) if len(C.args()) > 3 else 0
for _ in range(GROW):
    add = set()
    for s in keep:
        for e in bm.verts[s].link_edges:
            b = e.other_vert(bm.verts[s]).index
            if b in keep or b in add: continue
            p = co[b]
            if p.x < 0.17 or p.z > 1.40 or p.z < 0.6: continue
            v = me.vertices[b]
            ws = sorted(((g.weight, names[g.group]) for g in v.groups), reverse=True)
            if not ws or not ws[0][1].startswith(ARM): continue
            if lum(col(b)) < 0.05: continue
            add.add(b)
    keep |= add
print("SEL strips grown", len(keep))
import json
json.dump({"strand": sorted(strand), "strips": sorted(keep)}, open(os.path.join(out, "sel.json"), "w"))
red = bpy.data.materials.new("red"); red.diffuse_color = (1, 0, 0, 1); me.materials.append(red)
blue = bpy.data.materials.new("blue"); blue.diffuse_color = (0, 0.3, 1, 1); me.materials.append(blue)
for p in me.polygons:
    vs = set(p.vertices)
    if vs <= strand: p.material_index = 1
    elif vs <= keep: p.material_index = 2
bpy.context.scene.display.shading.color_type = "MATERIAL"
cam = C.setup_camera(800)
bpy.context.scene.display.shading.color_type = "MATERIAL"
def shot(n, loc, rot, scale):
    cam.location = loc; cam.rotation_euler = rot; cam.data.ortho_scale = scale
    bpy.context.scene.render.filepath = os.path.join(out, n + ".png"); bpy.ops.render.render(write_still=True)
shot("selR", (-0.3, -3, 1.25), (math.radians(90), 0, 0), 0.4)
shot("selRb", (-0.3, 3, 1.25), (math.radians(90), 0, math.radians(180)), 0.4)
shot("selL", (0.35, -3, 1.0), (math.radians(90), 0, 0), 0.8)
shot("selLs", (3, 0, 1.0), (math.radians(90), 0, math.radians(90)), 0.8)
shot("selLb", (0.35, 3, 1.0), (math.radians(90), 0, math.radians(180)), 0.8)
