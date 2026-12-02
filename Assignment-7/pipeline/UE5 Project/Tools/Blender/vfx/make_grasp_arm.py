"""Ghost arm of Grasp, from the designer's Meshy model (2026-11-10). Editor tooling only.
Cuts off the rocks at the base, keeps the arm alone, lowers its polygon count and exports one static mesh:
origin where it leaves the ground, forearm up along +Z, hand reaching toward +X (the side that faces the target).
usage: blender -b --factory-startup --python-exit-code 1 -P make_grasp_arm.py -- <meshy.fbx> <out_dir> [preview.png]"""
import math
import os
import sys

import bmesh
import bpy
from mathutils import Vector

args = sys.argv[sys.argv.index("--") + 1:]
SOURCE, OUT_DIR = args[0], args[1]
PREVIEW = args[2] if len(args) > 2 else ""
CUT_Z = 0.150      # Metres: below this, the rocks of the Meshy base.
GROUND_Z = 0.165   # Metres: where the arm leaves the ground (a little above the cut, so the cut stays hidden).
TARGET_TRIANGLES = 9000  # Four arms per target: every triangle counts four times.

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=SOURCE)
arm = next(o for o in bpy.data.objects if o.type == "MESH")
for other in [o for o in bpy.data.objects if o != arm]:
    bpy.data.objects.remove(other)
bpy.context.view_layer.objects.active = arm
arm.select_set(True)
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)

# Cut the base off, then keep only the biggest connected piece (bits of rock stay loose after the cut).
mesh = bmesh.new()
mesh.from_mesh(arm.data)
cut = mesh.verts[:] + mesh.edges[:] + mesh.faces[:]
bmesh.ops.bisect_plane(mesh, geom=cut, plane_co=(0, 0, CUT_Z), plane_no=(0, 0, 1), clear_inner=True)
mesh.verts.ensure_lookup_table()
seen = set()
pieces = []
for start in mesh.verts:
    if start.index in seen:
        continue
    seen.add(start.index)
    stack, piece = [start], []
    while stack:
        vert = stack.pop()
        piece.append(vert)
        for edge in vert.link_edges:
            other = edge.other_vert(vert)
            if other.index not in seen:
                seen.add(other.index)
                stack.append(other)
    pieces.append(piece)
pieces.sort(key=len, reverse=True)
print("PY_ARM pieces %d, biggest %d verts" % (len(pieces), len(pieces[0])))
loose = [v for piece in pieces[1:] for v in piece]
bmesh.ops.delete(mesh, geom=loose, context="VERTS")
mesh.to_mesh(arm.data)
mesh.free()
arm.data.update()

# Where the arm comes out of the ground: the centre of its section just above the cut.
near = [v.co for v in arm.data.vertices if abs(v.co.z - GROUND_Z) < 0.01]
ground_centre = Vector((sum(c.x for c in near) / len(near), sum(c.y for c in near) / len(near), GROUND_Z))
arm.data.transform(__import__("mathutils").Matrix.Translation(-ground_centre))
arm.data.update()

before = sum(len(p.vertices) - 2 for p in arm.data.polygons)
decimate = arm.modifiers.new("Decimate", "DECIMATE")
decimate.ratio = min(1.0, TARGET_TRIANGLES / before)
bpy.ops.object.modifier_apply(modifier=decimate.name)
bpy.ops.object.shade_smooth()
arm.name = "SM_GraspArm"
while len(arm.data.materials) > 1:
    arm.data.materials.pop()

points = [v.co for v in arm.data.vertices]
top = max(p.z for p in points)
tip = max(p.x for p in points)
hand = [p for p in points if p.z > top * 0.5]
print("PY_ARM triangles %d (was %d), height %.3f, below ground %.3f, x %.3f..%.3f (hand back %.3f), y %.3f..%.3f" % (
    sum(len(p.vertices) - 2 for p in arm.data.polygons), before, top, min(p.z for p in points),
    min(p.x for p in points), tip, min(p.x for p in hand), min(p.y for p in points), max(p.y for p in points)))

os.makedirs(OUT_DIR, exist_ok=True)
bpy.ops.export_scene.fbx(filepath=os.path.join(OUT_DIR, "SM_GraspArm.fbx"), use_selection=True, mesh_smooth_type="FACE",
                         axis_forward="-Z", axis_up="Y", apply_unit_scale=True, add_leaf_bones=False, bake_anim=False)

if PREVIEW:
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.render.resolution_x = scene.render.resolution_y = 600
    scene.display.shading.light = "STUDIO"
    scene.display.shading.color_type = "SINGLE"
    scene.display.shading.single_color = (0.25, 0.85, 0.75)
    data = bpy.data.cameras.new("Cam")
    data.type = "ORTHO"
    data.ortho_scale = 0.75
    cam = bpy.data.objects.new("Cam", data)
    bpy.context.collection.objects.link(cam)
    scene.camera = cam
    centre = Vector((0.0, 0.0, 0.3))
    base, ext = os.path.splitext(PREVIEW)
    for label, offset in (("side", Vector((0, -2, 0))), ("front", Vector((2, 0, 0))), ("three", Vector((1.4, -1.4, 0.3)))):
        cam.location = centre + offset
        cam.rotation_euler = (-offset).to_track_quat("-Z", "Y").to_euler()
        scene.render.filepath = base + "_" + label + ext
        bpy.ops.render.render(write_still=True)
