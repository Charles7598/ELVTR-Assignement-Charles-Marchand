"""Shared helpers for the Hero v2 rebuild (designer, 2026-11-02: clean base from the new Meshy model, skeleton identical
to the UE5 Mannequin). Editor tooling only, Blender 5.2."""
import math
import os
import sys

import bpy
from mathutils import Vector

ROOT = r"E:/GitHub/BB/DarkTouch"
SRC_DIR = ROOT + "/Art/Characters/Hero_Meshy_v2/Meshy_AI_The_Umbral_Warden_1102022951_texture_fbx"
SRC_FBX = SRC_DIR + "/Meshy_AI_The_Umbral_Warden_1102022951_texture.fbx"
TEX = {k: SRC_DIR + "/Meshy_AI_The_Umbral_Warden_1102022951_texture%s.png" % s
       for k, s in (("base", ""), ("metallic", "_metallic"), ("normal", "_normal"), ("roughness", "_roughness"))}
SKILLS = r"%USERPROFILE%/Desktop/blender-skills-main/skills"


def args():
    return sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []


def empty_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def import_fbx(path):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=path)
    return [o for o in bpy.data.objects if o not in before]


def textured_material(name="M_Hero"):
    """Principled material with the four Meshy maps (normal and data maps as Non-Color)."""
    m = bpy.data.materials.new(name)
    nt = m.node_tree
    bsdf = next(n for n in nt.nodes if n.type == "BSDF_PRINCIPLED")
    def tex(key, data):
        n = nt.nodes.new("ShaderNodeTexImage")
        n.image = bpy.data.images.load(TEX[key], check_existing=True)
        if data:
            n.image.colorspace_settings.is_data = True
        return n
    nt.links.new(tex("base", False).outputs["Color"], bsdf.inputs["Base Color"])
    nt.links.new(tex("metallic", True).outputs["Color"], bsdf.inputs["Metallic"])
    nt.links.new(tex("roughness", True).outputs["Color"], bsdf.inputs["Roughness"])
    nm = nt.nodes.new("ShaderNodeNormalMap")
    nt.links.new(tex("normal", True).outputs["Color"], nm.inputs["Color"])
    nt.links.new(nm.outputs["Normal"], bsdf.inputs["Normal"])
    return m


def setup_camera(res=800, ortho=True):
    sc = bpy.context.scene
    sc.render.engine = "BLENDER_WORKBENCH"
    sc.display.shading.light = "STUDIO"
    sc.display.shading.color_type = "TEXTURE"
    sc.render.resolution_x = sc.render.resolution_y = res
    sc.world = sc.world or bpy.data.worlds.new("W")
    sc.world.color = (0.25, 0.25, 0.27)
    cd = bpy.data.cameras.new("Cam")
    cd.type = "ORTHO" if ortho else "PERSP"
    cam = bpy.data.objects.new("Cam", cd)
    sc.collection.objects.link(cam)
    sc.camera = cam
    return cam


def bounds(objs):
    pts = []
    dg = bpy.context.evaluated_depsgraph_get()
    for o in objs:
        if o.type != "MESH":
            continue
        eo = o.evaluated_get(dg)
        me = eo.to_mesh()
        step = max(1, len(me.vertices) // 20000)
        pts += [eo.matrix_world @ me.vertices[i].co for i in range(0, len(me.vertices), step)]
        eo.to_mesh_clear()
    lo = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
    hi = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
    return lo, hi


def shoot(cam, objs, path, yaw=0.0, pitch=0.0, center=None, size=None):
    """Orthographic shot around the objects. yaw 0 = from the front (-Y), 90 = from the character's left (+X)."""
    lo, hi = bounds(objs)
    c = center if center is not None else (lo + hi) / 2
    s = size or max(hi - lo) * 1.08
    cam.data.ortho_scale = s
    d = s * 4
    a, p = math.radians(yaw), math.radians(pitch)
    cam.location = c + Vector((d * math.sin(a) * math.cos(p), -d * math.cos(a) * math.cos(p), d * math.sin(p)))
    cam.rotation_euler = (c - cam.location).to_track_quat("-Z", "Y").to_euler()
    bpy.context.scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    return path
