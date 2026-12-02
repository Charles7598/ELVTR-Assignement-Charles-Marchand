"""Probe: fingertip candidates of each hand (geodesic extremities from the wrist), printed and rendered as coloured
spheres (sorted by distance: red, orange, yellow, green, blue, purple, white...).
usage: blender -b --factory-startup --python-exit-code 1 -P probe_tips.py -- <s2.blend> <joints.json> <out_dir>"""
import json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
from mathutils import Vector
import common as C
import fit as F

blend, jp, out = C.args()
bpy.ops.wm.open_mainfile(filepath=blend)
mesh = bpy.data.objects["SKM_Hero"]
P = {k: Vector(v) for k, v in json.load(open(jp)).items()}
body = F.Body(mesh)
cols = [(1, 0, 0), (1, .5, 0), (1, 1, 0), (0, 1, 0), (0, .4, 1), (.6, 0, 1), (1, 1, 1), (0, 1, 1), (1, 0, 1), (.4, .2, 0)]
cam = C.setup_camera(800)
bpy.context.scene.display.shading.color_type = "MATERIAL"
for s in ("r", "l"):
    hand, low = P["hand_" + s], P["lowerarm_" + s]
    hd = (hand - low).normalized()
    region = {i[1] for i in body.kd.find_range(hand, 0.26) if (body.verts[i[1]] - hand).dot(hd) > -0.01}
    wv = min(region, key=lambda i: (body.verts[i] - hand).length)
    dist, _ = body.geodesic_far(wv, region)
    cands = []
    for i, d in dist.items():
        if d < 0.04:
            continue
        near = [j[1] for j in body.kd.find_range(body.verts[i], 0.02) if j[1] in dist]
        if all(dist[j] <= d for j in near):
            cands.append(i)
    cands.sort(key=lambda i: -dist[i])
    sel = []
    for i in cands:
        if all((body.verts[i] - body.verts[j]).length > 0.025 for j in sel):
            sel.append(i)
    for n, i in enumerate(sel[:10]):
        p = body.verts[i]
        print("TIP %s #%d geo %.3f pos (%.3f,%.3f,%.3f) rel_hand (%.3f,%.3f,%.3f)" % (
            s, n, dist[i], p.x, p.y, p.z, *(p - hand)))
        m = bpy.data.materials.new("t%s%d" % (s, n)); m.diffuse_color = (*cols[n], 1)
        bpy.ops.mesh.primitive_ico_sphere_add(radius=0.005, location=p)
        bpy.context.object.data.materials.append(m)
    c = hand + hd * 0.08
    for yaw, t in ((0, "front"), (90, "left"), (270, "right")):
        C.shoot(cam, [mesh], os.path.join(out, "tips_%s_%s.png" % (s, t)), yaw, center=c, size=0.26)
print("TIP done")
