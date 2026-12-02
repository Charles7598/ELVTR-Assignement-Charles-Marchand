"""Builds the single Hero skeletal mesh: body + cursed arm in one mesh, cloak ready for Chaos Cloth
(designer, W1-ANIM-52; one mesh instead of body + arm, 2026-11-02). Editor tooling only.
  - material slots: "Body", "Cloak" (Unreal simulates cloth per mesh section), "Arm" (the cursed arm keeps its own slot)
  - the cloth max distance is baked into the vertex colour red channel (read by ClothToolsLibrary):
    0 on the anchors (hood, shoulders, every cloak vertex welded to the body), then growing with the distance
    along the cloak from those anchors, up to MAX_CM at the strip ends
  - the shoulder cloth is not simulated (designer, 2026-11-02): everything above ANCHOR_HEIGHT is pinned, and faces
    left fully pinned go back to the "Body" section, so the cloth section only holds the hanging strips
  - renders the mask (black = pinned, red = free) and exports the FBX
usage: blender -b --factory-startup --python hero_cloak_cloth.py -- <body.fbx> <basecolor.png> <out.fbx> <render_dir> [<arm.fbx>]"""
import os, sys, heapq
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
import hero_cloak_lib as L

args = sys.argv[sys.argv.index("--") + 1:]
src, tex, dst, out = args[:4]
arm_src = args[4] if len(args) > 4 else None
P = dict(hue_min=40.0, hue_max=95.0, sat_min=0.18, val_min=0.12, val_max=0.85, vote_iterations=25, vote_threshold=0.3)
MAX_CM = 30.0          # max distance at red = 255 (pass the same value to CreateClothFromSection)
FREE_AFTER_CM = 6.0    # distance from the anchors that stays pinned
RAMP_CM = 35.0         # distance over which the allowance grows to MAX_CM
ARM_TOP_BONE = "upperarm_r"
ARM_BONE_PREFIXES = ("upperarm", "lowerarm", "hand", "thumb", "index", "middle", "ring", "pinky")
ARM_RIM_ABOVE = -0.01  # m from the shoulder joint: arm faces above this are the cut rim, under the shoulder cloth
SLEEVE_START = 0.03    # m before the shoulder joint where the cloak starts to follow the upper arm
SLEEVE_BLEND = 0.12    # m along the arm to reach SLEEVE_MAX
SLEEVE_RADIUS = 0.20   # m from the upper-arm bone: cloak further away does not follow it
SLEEVE_FADE = 0.08     # m over which the follow fades out towards SLEEVE_RADIUS
SLEEVE_MAX = 0.8       # share of upperarm_r at full follow (the rest stays on the shoulder bones)
ANCHOR_HEIGHT = 0.64   # cloak above this fraction of the body height is pinned (hood, shoulders, down to the armpits)

arm, mesh = L.load_fbx(src)
me = mesh.data
cols = L.vertex_colors_from_texture(mesh, tex)
nb = L.neighbours(mesh)
mask, _ = L.cloth_mask(cols, nb, P)

mw = mesh.matrix_world
pos = [mw @ v.co for v in me.vertices]
to_cm = 100.0  # world units are metres after the FBX import
zs = [p.z for p in pos]; zmin, zmax = min(zs), max(zs)

# the right shoulder cloak only followed the clavicle: when the cursed arm moved forward or up (cast, fall) it went
# through the cloth (W1-ANIM-55, 2026-11-02). Cloak vertices over the upper arm now also follow upperarm_r, more and
# more along the arm, fading out with the distance from the bone
up_bone = arm.data.bones[ARM_TOP_BONE]
up_head = arm.matrix_world @ up_bone.head_local
up_axis = ((arm.matrix_world @ up_bone.tail_local) - up_head).normalized()
up_group = mesh.vertex_groups.get(ARM_TOP_BONE) or mesh.vertex_groups.new(name=ARM_TOP_BONE)
followed = 0
for i, v in enumerate(me.vertices):
    if not mask[i] or pos[i].x >= 0:
        continue
    d = pos[i] - up_head
    t = d.dot(up_axis)
    r = (d - up_axis * t).length
    w = min(1.0, max(0.0, (t + SLEEVE_START) / SLEEVE_BLEND)) * min(1.0, max(0.0, (SLEEVE_RADIUS - r) / SLEEVE_FADE))
    w *= SLEEVE_MAX
    if w <= 0.0:
        continue
    for g in v.groups:
        g.weight *= (1.0 - w)
    up_group.add([i], w, "ADD")
    followed += 1
print("SLEEVE cloak vertices following %s: %d" % (ARM_TOP_BONE, followed))

# faces of the cloak -> material slot 1
if len(me.materials) < 2:
    me.materials.append(bpy.data.materials.new("Cloak"))
me.materials[0].name = "Body"
me.materials[1].name = "Cloak"
cloak_faces = 0
for f in me.polygons:
    if all(mask[i] for i in f.vertices):
        f.material_index = 1; cloak_faces += 1
in_cloak = [False] * len(me.vertices)
for f in me.polygons:
    if f.material_index == 1:
        for i in f.vertices:
            in_cloak[i] = True

# anchors: cloak vertices touching a non-cloak face (welded to the body), or high on the body
touches_body = [False] * len(me.vertices)
for f in me.polygons:
    if f.material_index != 1:
        for i in f.vertices:
            touches_body[i] = True
anchors = [i for i in range(len(pos)) if in_cloak[i] and (touches_body[i] or (zs[i] - zmin) / (zmax - zmin) >= ANCHOR_HEIGHT)]

# geodesic distance along the cloak from the anchors (Dijkstra on cloak edges)
INF = float("inf")
dist = [INF] * len(pos)
heap = []
for i in anchors:
    dist[i] = 0.0; heap.append((0.0, i))
heapq.heapify(heap)
while heap:
    d, i = heapq.heappop(heap)
    if d > dist[i]:
        continue
    for j in nb[i]:
        if not in_cloak[j]:
            continue
        nd = d + (pos[i] - pos[j]).length * to_cm
        if nd < dist[j]:
            dist[j] = nd; heapq.heappush(heap, (nd, j))

red = [0.0] * len(pos)
for i in range(len(pos)):
    if in_cloak[i] and dist[i] < INF:
        t = min(1.0, max(0.0, (dist[i] - FREE_AFTER_CM) / RAMP_CM))
        red[i] = t
# faces that cannot move (every vertex pinned) are not cloth: back to the body section
pinned_faces = 0
for f in me.polygons:
    if f.material_index == 1 and all(red[i] <= 0.0 for i in f.vertices):
        f.material_index = 0; pinned_faces += 1
in_cloak = [False] * len(me.vertices)
for f in me.polygons:
    if f.material_index == 1:
        for i in f.vertices:
            in_cloak[i] = True
free = sum(1 for r in red if r > 0)
print("CLOTH faces=%d (pinned, back to the body: %d) verts=%d anchors=%d free=%d unreachable=%d" % (
    cloak_faces - pinned_faces, pinned_faces, sum(in_cloak), len(anchors), free,
    sum(1 for i in range(len(pos)) if in_cloak[i] and dist[i] == INF)))

# preview of the mask, then the byte colour attribute that goes in the FBX
L.set_point_colors(mesh, [(r, 0.0, 0.0) if in_cloak[i] else (0.55, 0.55, 0.55) for i, r in enumerate(red)], "preview")
cam = L.setup_render(700)
for yaw, tag in ((0, "front"), (180, "back"), (90, "side")):
    L.render_view(cam, mesh, os.path.join(out, "clothmask_%s.png" % tag), yaw)
me.color_attributes.remove(me.color_attributes["preview"])

# the cursed arm joins the body mesh (same skeleton, vertex groups matched by bone name), in its own slot "Arm"
if arm_src:
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=arm_src)
    new = [o for o in bpy.data.objects if o not in before]
    arm_rig = next(o for o in new if o.type == "ARMATURE")
    arm_mesh = next(o for o in new if o.type == "MESH")
    worst = max(((arm_rig.matrix_world @ b.head_local) - (arm.matrix_world @ arm.data.bones[b.name].head_local)).length
                for b in arm_rig.data.bones if b.name in arm.data.bones)
    print("ARM rest pose gap with the body skeleton: %.4f m" % worst)
    for slot in arm_mesh.data.materials:
        slot.name = "Arm"
    # only the arm itself, the largest connected part: the small pieces at the shoulder are leftovers of the cut
    # from the body, with the cyan texture on them, and poke through the cloak (designer, 2026-11-02)
    anb = L.neighbours(arm_mesh)
    part = [-1] * len(arm_mesh.data.vertices)
    sizes = []
    for s in range(len(part)):
        if part[s] >= 0:
            continue
        part[s] = len(sizes); stack = [s]; count = 0
        while stack:
            i = stack.pop(); count += 1
            for j in anb[i]:
                if part[j] < 0:
                    part[j] = len(sizes); stack.append(j)
        sizes.append(count)
    keep = sizes.index(max(sizes))
    bpy.ops.object.select_all(action="DESELECT")
    bpy.context.view_layer.objects.active = arm_mesh; arm_mesh.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.select_mode(type="VERT"); bpy.ops.mesh.select_all(action="DESELECT")
    bpy.ops.object.mode_set(mode="OBJECT")
    for v in arm_mesh.data.vertices:
        v.select = part[v.index] != keep
    bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.delete(type="VERT"); bpy.ops.object.mode_set(mode="OBJECT")
    print("ARM pieces removed: %d (%d vertices)" % (len(sizes) - 1, sum(sizes) - max(sizes)))
    # the top of the arm was skinned to the chest (spine_04, clavicle_r): when the arm lifts (fall, cast) that part
    # stayed behind, stretched the arm and pushed its jagged rim out through the shoulder cloth (W1-ANIM-55,
    # 2026-11-02). The whole arm follows the arm bones: chest / clavicle weight goes to upperarm_r
    up = arm_mesh.vertex_groups.get(ARM_TOP_BONE) or arm_mesh.vertex_groups.new(name=ARM_TOP_BONE)
    moved = 0
    for v in arm_mesh.data.vertices:
        extra = 0.0
        for g in list(v.groups):
            name = arm_mesh.vertex_groups[g.group].name
            if not name.startswith(ARM_BONE_PREFIXES):
                extra += g.weight
                arm_mesh.vertex_groups[g.group].remove([v.index])
        if extra > 0.0:
            up.add([v.index], extra, "ADD"); moved += 1
    # the jagged rim at the cut (above the shoulder joint) is hidden by the shoulder cloth: removed, so it cannot poke out
    sh_z = (arm_rig.matrix_world @ arm_rig.data.bones[ARM_TOP_BONE].head_local).z
    bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.select_mode(type="FACE"); bpy.ops.mesh.select_all(action="DESELECT")
    bpy.ops.object.mode_set(mode="OBJECT")
    amw = arm_mesh.matrix_world
    rim = 0
    for f in arm_mesh.data.polygons:
        f.select = (amw @ f.center).z > sh_z + ARM_RIM_ABOVE
        rim += f.select
    bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.delete(type="FACE"); bpy.ops.object.mode_set(mode="OBJECT")
    print("ARM reweighted to %s: %d vertices; rim faces removed: %d" % (ARM_TOP_BONE, moved, rim))
    arm_mesh.modifiers.clear()
    keep = arm_mesh.matrix_world.copy()
    arm_mesh.parent = None
    arm_mesh.matrix_world = keep
    bpy.ops.object.select_all(action="DESELECT")
    arm_mesh.select_set(True); mesh.select_set(True)
    bpy.context.view_layer.objects.active = mesh
    bpy.ops.object.join()
    bpy.data.objects.remove(arm_rig)
    me = mesh.data
    red += [0.0] * (len(me.vertices) - len(red))
    print("MERGED verts=%d slots=%s" % (len(me.vertices), [m.name for m in me.materials]))
attr = me.color_attributes.new(name="Col", type="BYTE_COLOR", domain="POINT")
for i, r in enumerate(red):
    attr.data[i].color_srgb = (r, 0.0, 0.0, 1.0)
me.color_attributes.active_color = attr

L.export_for_unreal(arm, [mesh], dst, colors_type="SRGB")
print("EXPORTED", dst)
