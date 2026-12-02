"""Hero v4 cloak fringes for Chaos Cloth (designer 2026-11-02, W1-ANIM-60: cloth only on the mantle fringes).
Editor tooling only. From the AccuRIG v4 FBX (skeleton untouched):
  - mantle = olive texels above the chest (the hood is excluded above HOOD_Z); its faces get a second material slot
    "Cloak" so the mantle is its own mesh section (the cloth section)
  - vertex colour red = how far a vertex may leave its skinned position: 0 on the mantle body (pinned), rising to 1 over
    the last FRINGE m above the local hem (lowest mantle point within HEM_R m horizontally), and only past GATE0..GATE1 m
    of surface distance from the top of the mantle (above ANCHOR_Z), so the neck and the clasp stay pinned
Exports SKM_Hero_AccuRIG_v4_cloth.fbx and renders previews of the red mask.
usage: blender -b --factory-startup --python-exit-code 1 -P cloak_fringe.py -- <in.fbx> <out.fbx> <preview dir>"""
import bpy, bmesh, sys, os, math
from mathutils import Vector
from mathutils.kdtree import KDTree
sys.path.insert(0, r"E:/GitHub/BB/DarkTouch/UE5 Project/Tools/Blender/hero_v2")
import common as C

a = C.args()
src, dst, prev = a[0], a[1], a[2]
TEX = r"E:/GitHub/BB/DarkTouch/Art/Characters/Hero_Meshy_v4/Meshy_AI__1102160129_texture.png"
Z_MIN, HOOD_Z = 1.15, 1.56     # m: the mantle lies between the chest and the base of the hood
FRINGE, HEM_R = 0.13, 0.05     # m (designer 2026-11-02: "je ne vois rien bouger, mets en plus")
ANCHOR_Z, GATE0, GATE1 = 1.47, 0.05, 0.08   # m: top of the mantle (pinned) and the surface distance where fringes may start to move
SEAM_R = 0.03                  # m: the cloak/body seam is pinned, the mask fades back in over this surface distance

C.empty_scene()
objs = C.import_fbx(src)
rig = next(o for o in objs if o.type == "ARMATURE")
m = next(o for o in objs if o.type == "MESH")
me = m.data
W = m.matrix_world
co = [W @ v.co for v in me.vertices]

img = bpy.data.images.load(TEX)
w, h = img.size
px = img.pixels[:]
uvl = me.uv_layers.active.data
vuv = {}
for p in me.polygons:
    for li in p.loop_indices:
        vuv[me.loops[li].vertex_index] = uvl[li].uv
def col(i):
    u, v = vuv[i]
    x = min(w - 1, max(0, int(u * w))); y = min(h - 1, max(0, int(v * h))); k = (y * w + x) * 4
    return px[k], px[k + 1], px[k + 2]
def olive(c):
    r, g, b = c
    return g > b * 1.05 and g >= r * 0.9 and 0.06 < g < 0.6

mantle = {i for i in range(len(co)) if Z_MIN < co[i].z < HOOD_Z and olive(col(i))}
# drop speckles: keep connected mantle components of >= 200 verts
bm = bmesh.new(); bm.from_mesh(me); bm.verts.ensure_lookup_table()
seen, keep = set(), set()
for s in mantle:
    if s in seen: continue
    comp, st = [], [s]; seen.add(s)
    while st:
        x = st.pop(); comp.append(x)
        for e in bm.verts[x].link_edges:
            y = e.other_vert(bm.verts[x]).index
            if y in mantle and y not in seen: seen.add(y); st.append(y)
    if len(comp) >= 200: keep |= set(comp)
bm.free()
mantle = keep
print("CLOAK mantle verts", len(mantle))

kd = KDTree(len(mantle)); idx = list(mantle)
for k, i in enumerate(idx):
    kd.insert(Vector((co[i].x, co[i].y, 0.0)), k)
kd.balance()
red = {}
for i in mantle:
    hem = min(co[idx[k]].z for _, k, _ in kd.find_range(Vector((co[i].x, co[i].y, 0.0)), HEM_R))
    t = 1.0 - min(1.0, max(0.0, (co[i].z - hem) / FRINGE))
    red[i] = t * t * (3 - 2 * t)
# gate: only far enough (along the surface) from the top of the mantle, so the neck and clasp stay pinned
import heapq
bm = bmesh.new(); bm.from_mesh(me); bm.verts.ensure_lookup_table()
anchor = [i for i in mantle if co[i].z > ANCHOR_Z]
dist = {i: 0.0 for i in anchor}; pq = [(0.0, i) for i in anchor]
while pq:
    g, i = heapq.heappop(pq)
    if g > dist[i]: continue
    for e in bm.verts[i].link_edges:
        j = e.other_vert(bm.verts[i]).index
        if j in mantle:
            ng = g + (co[i] - co[j]).length
            if ng < dist.get(j, 9): dist[j] = ng; heapq.heappush(pq, (ng, j))
bm.free()
for i in mantle:
    t = min(1.0, max(0.0, (dist.get(i, 0.0) - GATE0) / (GATE1 - GATE0)))
    red[i] *= t * t * (3 - 2 * t)
print("CLOAK anchor verts", len(anchor))
# seam: a vertex shared by a cloak face and a body face is split in two in Unreal (cloth copy + skinned copy), so it
# must stay pinned or the seam tears open (designer 2026-11-03: holes in the back). Fade in over SEAM_R of surface distance.
in_cloak = lambda p: all(v in mantle for v in p.vertices)
cloak_v, body_v = set(), set()
for p in me.polygons:
    (cloak_v if in_cloak(p) else body_v).update(p.vertices)
seam = cloak_v & body_v
bm = bmesh.new(); bm.from_mesh(me); bm.verts.ensure_lookup_table()
sd = {i: 0.0 for i in seam}; pq = [(0.0, i) for i in seam]
while pq:
    g, i = heapq.heappop(pq)
    if g > sd[i] or g > SEAM_R: continue
    for e in bm.verts[i].link_edges:
        j = e.other_vert(bm.verts[i]).index
        if j in mantle:
            ng = g + (co[i] - co[j]).length
            if ng < sd.get(j, 9): sd[j] = ng; heapq.heappush(pq, (ng, j))
bm.free()
for i in mantle:
    t = min(1.0, sd.get(i, 9) / SEAM_R)
    red[i] *= t * t * (3 - 2 * t)
print("CLOAK seam verts (pinned)", len(seam), "free seam verts", sum(1 for i in seam if red.get(i, 0) > 0.0))
print("CLOAK fringe verts (red > 0.05)", sum(1 for r in red.values() if r > 0.05))

# vertex colours (FBX exports the byte colour attribute on the corners). Unreal imports only the first colour layer:
# drop the empty one the AccuRIG FBX carries, or the mask is read as 0 everywhere (nothing moves).
for old in list(me.color_attributes):
    me.color_attributes.remove(old)
attr = me.color_attributes.new("Col", "BYTE_COLOR", "CORNER")
for li, loop in enumerate(me.loops):
    r = red.get(loop.vertex_index, 0.0)
    attr.data[li].color = (r, 0.0, 0.0, 1.0)
me.color_attributes.active_color = attr
# cloak slot: faces whose vertices are all mantle
base = me.materials[0] if me.materials else bpy.data.materials.new("M_Hero")
if not me.materials: me.materials.append(base)
base.name = "M_Hero"
cloak = bpy.data.materials.new("Cloak"); me.materials.append(cloak)
n = 0
for p in me.polygons:
    if all(v in mantle for v in p.vertices):
        p.material_index = 1; n += 1
print("CLOAK faces in the Cloak slot", n)

for o in bpy.data.objects:
    o.select_set(o in (m, rig))
bpy.ops.export_scene.fbx(filepath=dst, use_selection=True, object_types={"ARMATURE", "MESH"}, add_leaf_bones=False,
                         bake_anim=False, use_armature_deform_only=False, colors_type="LINEAR")
print("CLOAK exported", dst, os.path.getsize(dst))

# previews: red mask on grey
os.makedirs(prev, exist_ok=True)
mat = bpy.data.materials.new("Preview"); mat.use_nodes = True
nt = mat.node_tree; bsdf = next(nd for nd in nt.nodes if nd.type == "BSDF_PRINCIPLED")
ca = nt.nodes.new("ShaderNodeVertexColor"); ca.layer_name = "Col"
mix = nt.nodes.new("ShaderNodeMix"); mix.data_type = "RGBA"
mix.inputs[6].default_value = (0.6, 0.6, 0.6, 1); mix.inputs[7].default_value = (1, 0, 0, 1)
sep = nt.nodes.new("ShaderNodeSeparateColor")
nt.links.new(ca.outputs["Color"], sep.inputs["Color"]); nt.links.new(sep.outputs["Red"], mix.inputs[0])
nt.links.new(mix.outputs[2], bsdf.inputs["Base Color"])
for i in range(len(me.materials)): me.materials[i] = mat
sc = bpy.context.scene
cam = C.setup_camera(800)
sc.display.shading.color_type = "VERTEX"
for name, loc, rot in (("front", (0, -3, 1.35), (math.radians(90), 0, 0)), ("back", (0, 3, 1.35), (math.radians(90), 0, math.radians(180))),
                       ("side", (3, 0, 1.35), (math.radians(90), 0, math.radians(90)))):
    cam.location = loc; cam.rotation_euler = rot; cam.data.ortho_scale = 0.9
    sc.render.filepath = os.path.join(prev, "cloak_" + name + ".png"); bpy.ops.render.render(write_still=True)
