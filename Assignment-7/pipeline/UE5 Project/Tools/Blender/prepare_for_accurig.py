"""Prepares a Meshy character for AccuRIG: Meshy exports about 1 million triangles and AccuRIG stalls at 70 % of the
import. Reduces the mesh in two passes so the face keeps its detail (a single pass smeared the Guard's left eye,
designer 2026-11-10): the body first, then the head (above the neck, 36 cm under the top) by HEAD_RATIO only.
Exports the mesh only (no skeleton) with its textures embedded, and renders head and full-body checks into SHOTS_DIR.
The source may also be an already rigged FBX (an old SKM_*.fbx): its armature is removed and the mesh is taken in its
rest pose, so AccuRIG rigs it from scratch.
usage: blender -b --factory-startup --python prepare_for_accurig.py -- <meshy.fbx> <out.fbx> <shots_dir> <target_tris> <head_ratio> [mesh_name]
example: ... -- Meshy_AI_Knight.fbx Guard_for_AccuRIG.fbx shots 120000 0.3 SK_Guard"""
import bpy, sys, os, math
args = sys.argv[sys.argv.index("--") + 1:]
src, out, shots, target, head_ratio = args[:5]
mesh_name = args[5] if len(args) > 5 else "SK_Guard"
target = int(target); head_ratio = float(head_ratio)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=src)
m = next(o for o in bpy.data.objects if o.type == "MESH")
m.name = m.data.name = mesh_name
# An old rig: keep the mesh in its rest pose, drop the armature and its deform modifier.
for mod in [mod for mod in m.modifiers if mod.type == "ARMATURE"]:
    m.modifiers.remove(mod)
mw = m.matrix_world.copy(); m.parent = None; m.matrix_world = mw
for o in [o for o in bpy.data.objects if o.type == "ARMATURE"]:
    bpy.data.objects.remove(o, do_unlink=True)
sc = bpy.context.scene
sc.render.engine = "BLENDER_WORKBENCH"
sc.display.shading.light = "FLAT"; sc.display.shading.color_type = "TEXTURE"
sc.render.resolution_x = sc.render.resolution_y = 900
sc.view_settings.view_transform = "Standard"
cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam")); sc.collection.objects.link(cam); sc.camera = cam
cam.data.type = "ORTHO"
zmax = max((m.matrix_world @ v.co).z for v in m.data.vertices)
NECK = zmax - 0.36
def shot(name, z, scale):
    cam.location = (0.0, -3.0, z); cam.rotation_euler = (math.pi / 2, 0.0, 0.0); cam.data.ortho_scale = scale
    sc.render.filepath = os.path.join(shots, name + ".png"); bpy.ops.render.render(write_still=True)
def tris():
    m.data.calc_loop_triangles(); return len(m.data.loop_triangles)
def decimate(group, ratio):
    d = m.modifiers.new("D", "DECIMATE"); d.decimate_type = "COLLAPSE"; d.ratio = ratio; d.use_collapse_triangulate = True
    d.vertex_group = group; d.vertex_group_factor = 1.0
    with bpy.context.temp_override(object=m, active_object=m, selected_objects=[m], selected_editable_objects=[m]):
        bpy.ops.object.modifier_apply(modifier="D")
def regroup():
    for g in list(m.vertex_groups): m.vertex_groups.remove(g)
    body = m.vertex_groups.new(name="Body"); head = m.vertex_groups.new(name="Head")
    b = [v.index for v in m.data.vertices if (m.matrix_world @ v.co).z < NECK]
    h = [v.index for v in m.data.vertices if (m.matrix_world @ v.co).z >= NECK]
    body.add(b, 1.0, "REPLACE"); head.add(h, 1.0, "REPLACE")
shot("orig_head", zmax - 0.13, 0.32)
t0 = tris()
m.data.calc_loop_triangles()
head_t = sum(1 for t in m.data.loop_triangles if min((m.matrix_world @ m.data.vertices[i].co).z for i in t.vertices) >= NECK)
head_goal = int(head_t * head_ratio); body_goal = target - head_goal
regroup(); decimate("Body", (head_t + body_goal) / t0); print("PASS1 tris", tris())
regroup(); decimate("Head", target / tris()); print("PASS2 tris", tris(), "head goal", head_goal, "verts", len(m.data.vertices))
for g in list(m.vertex_groups): m.vertex_groups.remove(g)
shot("dec_head", zmax - 0.13, 0.32); shot("dec_full", zmax * 0.5, 2.0)
# Clean textures for AccuRIG's FBX -> OBJ converter (Rogue v2, 2026-11-12: a raw Meshy export wired its colour map
# to Alpha too, through a second image with the same file name, and AccuRIG failed "converting FBX to OBJ"):
# no alpha link, one image per role, each saved under a unique name T_<Mesh>_<Role>, bytes unchanged.
ROLES = {"Base Color": "BaseColor", "Color": "Normal", "Normal": "Normal", "Roughness": "Roughness", "Metallic": "Metallic"}
tex_dir = os.path.join(shots, "textures"); os.makedirs(tex_dir, exist_ok=True)
base = mesh_name[3:] if mesh_name.startswith("SK_") else mesh_name
for mat in m.data.materials:
    if not (mat and mat.use_nodes):
        continue
    nt = mat.node_tree
    for link in [l for l in nt.links if l.to_socket.name == "Alpha"]:
        nt.links.remove(link)
    for node in [n for n in nt.nodes if n.type == "TEX_IMAGE" and n.image]:
        targets = [l.to_socket.name for o in node.outputs for l in o.links]
        role = next((ROLES[t] for t in targets if t in ROLES), None)
        if role is None:
            nt.nodes.remove(node); continue
        img = node.image
        ext = ".jpg" if img.file_format == "JPEG" else ".png"
        path = os.path.join(tex_dir, "T_%s_%s%s" % (base, role, ext))
        if role == "BaseColor" and ext == ".png":
            # A PNG colour map with an alpha channel is exported as a transparency texture too: JPG has no alpha.
            # Raw save (no view transform): colours unchanged (checked on the Mage, 2026-11-11).
            path = path[:-4] + ".jpg"
            img.filepath_raw = path; img.file_format = "JPEG"; img.save(quality=92)
        elif img.packed_file:
            with open(path, "wb") as f: f.write(img.packed_file.data)
        else:
            with open(bpy.path.abspath(img.filepath), "rb") as s, open(path, "wb") as f: f.write(s.read())
        space = img.colorspace_settings.name
        new = bpy.data.images.load(path); new.colorspace_settings.name = space; new.pack()
        new.name = os.path.basename(path); node.image = new
        print("TEXTURE", role, new.name, os.path.getsize(path))
for img in [i for i in bpy.data.images if i.users == 0]:
    bpy.data.images.remove(img)
bpy.ops.export_scene.fbx(filepath=out, object_types={"MESH"}, path_mode="COPY", embed_textures=True)
print("EXPORTED", out, os.path.getsize(out))
