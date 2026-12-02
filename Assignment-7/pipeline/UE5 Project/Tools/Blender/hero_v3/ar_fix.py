"""AccuRIG Hero fixes (designer 2026-11-02). Editor tooling only.
  - removes the cyan strand hanging alone from the cursed shoulder (flattened into the arm: same vertices, UVs, weights)
  - frees the cloak strips on the gloved (left) side from the forearm: one smooth weight field along their length
    (shoulder at the top, lower back at the bottom), blended into the rest of the mantle at the junction
Selections come from sel.json (select step: strand = geodesic patches from the two strand tips, strips = olive texels on
the left side whose main bone is an arm bone). The skeleton is not touched.
usage: blender -b --factory-startup --python-exit-code 1 -P ar_fix.py -- <acc_src.blend> <sel.json> <out.fbx>"""
import bpy, bmesh, sys, os, json
from mathutils import Vector

a = sys.argv[sys.argv.index("--") + 1:]
bpy.ops.wm.open_mainfile(filepath=a[0])
sel = json.load(open(a[1]))
m = next(o for o in bpy.data.objects if o.type == "MESH")
rig = next(o for o in bpy.data.objects if o.type == "ARMATURE")
me = m.data
W = m.matrix_world
Wi = W.inverted()

# 1. strand: Laplacian relax with the border fixed -> collapses onto the patch spanning its base
strand = set(sel["strand"])
bm = bmesh.new(); bm.from_mesh(me); bm.verts.ensure_lookup_table()
border = {i for i in strand if any(e.other_vert(bm.verts[i]).index not in strand for e in bm.verts[i].link_edges)}
inner = [bm.verts[i] for i in strand - border]
for _ in range(400):
    new = {v.index: sum((e.other_vert(v).co for e in v.link_edges), Vector()) / len(v.link_edges) for v in inner}
    for v in inner:
        v.co = new[v.index]
ring = ({e.other_vert(bm.verts[i]).index for i in strand for e in bm.verts[i].link_edges} - strand) | border
for _ in range(4):
    new = {i: sum((e.other_vert(bm.verts[i]).co for e in bm.verts[i].link_edges), Vector()) / len(bm.verts[i].link_edges) for i in ring}
    for i in ring:
        bm.verts[i].co = bm.verts[i].co.lerp(new[i], 0.5)
bm.to_mesh(me); me.update(); bm.free()
print("FIX strand flattened: %d verts" % len(strand))

# 2. strips: one smooth weight field along their length (no arm/torso split, which stretched them into spikes):
#    top = shoulder (clavicle, upper chest, a little upper arm), bottom = lower back (never the forearm, hand or legs);
#    the junction with the rest of the mantle blends from its own weights over BLEND m of surface distance.
import heapq
co = [W @ v.co for v in me.vertices]
Z_CUT, Z_SEED = 1.32, 1.27   # m: the part lying on the upper arm (above Z_CUT) keeps its arm weights
strips = {i for i in sel["strips"] if co[i].z < Z_CUT}
names = {g.index: g.name for g in m.vertex_groups}
co = [W @ v.co for v in me.vertices]
TOP = {"clavicle_l": 0.35, "spine_05": 0.35, "upperarm_l": 0.3}
BOTTOM = {"spine_03": 0.5, "spine_02": 0.3, "pelvis": 0.2}
Z_TOP, Z_BOTTOM, BLEND = 1.40, 0.70, 0.06
for n in list(TOP) + list(BOTTOM):
    if n not in m.vertex_groups:
        m.vertex_groups.new(name=n)
names = {g.index: g.name for g in m.vertex_groups}
bm = bmesh.new(); bm.from_mesh(me); bm.verts.ensure_lookup_table()
seeds = {i for i in strips if co[i].z > Z_SEED and any(e.other_vert(bm.verts[i]).index not in strips for e in bm.verts[i].link_edges)}
dist = {i: 0.0 for i in seeds}; pq = [(0.0, i) for i in seeds]
while pq:
    g, i = heapq.heappop(pq)
    if g > dist[i] or g > BLEND: continue
    for e in bm.verts[i].link_edges:
        j = e.other_vert(bm.verts[i]).index
        if j in strips:
            ng = g + (co[i] - co[j]).length
            if ng < dist.get(j, 9): dist[j] = ng; heapq.heappush(pq, (ng, j))
bm.free()
for i in strips:
    v = me.vertices[i]
    h = min(1.0, max(0.0, (Z_TOP - co[i].z) / (Z_TOP - Z_BOTTOM)))
    field = {}
    for n, w in TOP.items(): field[n] = field.get(n, 0.0) + w * (1 - h)
    for n, w in BOTTOM.items(): field[n] = field.get(n, 0.0) + w * h
    t = min(1.0, dist.get(i, BLEND) / BLEND)   # 0 on the junction, 1 inside the strip
    old = {names[g.group]: g.weight for g in v.groups}
    new = {n: w * (1 - t) for n, w in old.items()}
    for n, w in field.items(): new[n] = new.get(n, 0.0) + w * t
    top = sorted(new.items(), key=lambda x: -x[1])[:4]
    s = sum(w for _, w in top)
    for g in list(v.groups):
        m.vertex_groups[g.group].remove([i])
    for n, w in top:
        if w / s > 1e-4:
            m.vertex_groups[n].add([i], w / s, "REPLACE")
print("FIX strips: %d verts on the shoulder-to-lower-back field (%d in the junction blend)" % (len(strips), sum(1 for i in strips if dist.get(i, BLEND) < BLEND)))

# checks: weights normalized, <= 4 influences
bad = 0
for v in me.vertices:
    ws = [g.weight for g in v.groups if g.weight > 1e-4]
    bad += (not ws) or len(ws) > 4 or abs(sum(ws) - 1) > 0.01
print("FIX weight check: %d bad verts" % bad)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(os.path.dirname(a[1]), "acc_fixed.blend"))
for o in bpy.data.objects:
    o.select_set(o in (m, rig))
bpy.ops.export_scene.fbx(filepath=a[2], use_selection=True, object_types={"ARMATURE", "MESH"}, add_leaf_bones=False,
                         bake_anim=False, use_armature_deform_only=False, path_mode="AUTO")
print("FIX exported", a[2], os.path.getsize(a[2]))
