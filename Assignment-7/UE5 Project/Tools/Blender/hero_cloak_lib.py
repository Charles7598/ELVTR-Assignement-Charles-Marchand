"""Shared helpers for the Hero cloak skinning fix (Blender, editor tooling only)."""
import colorsys
import math
import bpy
import bmesh
from mathutils import Vector


def load_fbx(path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=path)
    arm = next(o for o in bpy.data.objects if o.type == "ARMATURE")
    mesh = next(o for o in bpy.data.objects if o.type == "MESH")
    return arm, mesh


def vertex_colors_from_texture(mesh, image_path):
    """Base colour of each vertex: the texture sampled at the mean UV of its corners."""
    img = bpy.data.images.load(image_path)
    w, h = img.size
    px = img.pixels[:]
    me = mesh.data
    uv = me.uv_layers.active.data
    acc = [[0.0, 0.0, 0] for _ in me.vertices]
    for loop in me.loops:
        a = acc[loop.vertex_index]
        a[0] += uv[loop.index].uv.x; a[1] += uv[loop.index].uv.y; a[2] += 1
    cols = []
    for a in acc:
        if a[2] == 0:
            cols.append((0.0, 0.0, 0.0)); continue
        u = (a[0] / a[2]) % 1.0; v = (a[1] / a[2]) % 1.0
        x = min(w - 1, int(u * w)); y = min(h - 1, int(v * h))
        i = (y * w + x) * 4
        cols.append((px[i], px[i + 1], px[i + 2]))
    return cols


def is_cloth(rgb, p):
    """Olive cloth of the cloak (hue yellow-green, some saturation, not too dark)."""
    hh, ss, vv = colorsys.rgb_to_hsv(*rgb)
    hue = hh * 360.0
    return p["hue_min"] <= hue <= p["hue_max"] and ss >= p["sat_min"] and p["val_min"] <= vv <= p["val_max"]


def neighbours(mesh):
    me = mesh.data
    nb = [[] for _ in me.vertices]
    for e in me.edges:
        a, b = e.vertices
        nb[a].append(b); nb[b].append(a)
    return nb


def smooth_scalar(values, nb, iterations):
    """Averages each vertex value with its edge neighbours, iterations times."""
    cur = list(values)
    for _ in range(iterations):
        nxt = cur[:]
        for i, ns in enumerate(nb):
            if ns:
                nxt[i] = (cur[i] + sum(cur[j] for j in ns)) / (len(ns) + 1)
        cur = nxt
    return cur


def cloth_mask(cols, nb, p):
    """Cloth classification by texture colour, then a neighbourhood vote (removes speckles and holes)."""
    raw = [1.0 if is_cloth(c, p) else 0.0 for c in cols]
    sm = smooth_scalar(raw, nb, p["vote_iterations"])
    return [s >= p["vote_threshold"] for s in sm], sm


def set_point_colors(mesh, cols, name="cls"):
    me = mesh.data
    if name in me.color_attributes:
        me.color_attributes.remove(me.color_attributes[name])
    attr = me.color_attributes.new(name=name, type="FLOAT_COLOR", domain="POINT")
    for i, c in enumerate(cols):
        attr.data[i].color = (c[0], c[1], c[2], 1.0)
    me.color_attributes.active_color = attr
    return attr


def setup_render(res=900):
    sc = bpy.context.scene
    sc.render.engine = "BLENDER_WORKBENCH"
    sc.display.shading.light = "STUDIO"
    sc.display.shading.color_type = "VERTEX"
    sc.render.resolution_x = res; sc.render.resolution_y = res
    sc.render.film_transparent = False
    sc.world = sc.world or bpy.data.worlds.new("W")
    cam_data = bpy.data.cameras.new("Cam"); cam_data.type = "ORTHO"; cam_data.ortho_scale = 230
    cam = bpy.data.objects.new("Cam", cam_data); sc.collection.objects.link(cam); sc.camera = cam
    return cam


def render_view(cam, mesh, path, yaw_deg, height=None):
    bpy.context.view_layer.update()
    dg = bpy.context.evaluated_depsgraph_get()
    vs = mesh.evaluated_get(dg).data.vertices
    pts = [mesh.matrix_world @ vs[i].co for i in range(0, len(vs), 50)]
    zs = [p.z for p in pts]; size = max(max(zs) - min(zs), max(p.x for p in pts) - min(p.x for p in pts))
    cz = (min(zs) + max(zs)) / 2 if height is None else height
    cx = sum(p.x for p in pts) / len(pts); cy = sum(p.y for p in pts) / len(pts)
    cam.data.ortho_scale = size * 1.15
    dist = size * 4
    a = math.radians(yaw_deg)
    cam.location = (cx + dist * math.sin(a), cy - dist * math.cos(a), cz)
    cam.rotation_euler = (math.radians(90), 0, a)
    bpy.context.scene.render.filepath = path
    bpy.ops.render.render(write_still=True)


def export_for_unreal(arm, meshes, path, **extra):
    """Exports a skinned mesh for Unreal in centimetres, scale baked into the bones and the mesh.
    The source files are in metres with a scale-1 armature: exported as is, Unreal puts a x100 scale on the root bone
    and every bone offset stays in metres, so the mesh collapses or distorts as soon as an animation of the UE5
    Mannequin (root scale 1, offsets in cm) drives it (skeleton audit, 2026-11-02, W1-ANIM-55)."""
    sc = bpy.context.scene
    sc.unit_settings.system = "METRIC"
    sc.unit_settings.scale_length = 0.01
    bpy.ops.object.mode_set(mode="OBJECT") if bpy.context.object and bpy.context.object.mode != "OBJECT" else None
    arm.scale = (arm.scale[0] * 100.0, arm.scale[1] * 100.0, arm.scale[2] * 100.0)
    bpy.context.view_layer.update()
    bpy.ops.object.select_all(action="DESELECT")
    arm.select_set(True)
    for m in meshes:
        m.select_set(True)
    bpy.context.view_layer.objects.active = arm
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={"ARMATURE", "MESH"}, add_leaf_bones=False,
                             bake_anim=False, mesh_smooth_type="FACE", path_mode="AUTO", apply_unit_scale=True,
                             apply_scale_options="FBX_SCALE_NONE", global_scale=1.0, **extra)
