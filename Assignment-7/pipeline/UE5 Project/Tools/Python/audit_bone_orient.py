"""Bind-pose bone orientation audit (editor tooling only): for each bone, the angle between its local rotation (relative
to its parent) on a mesh and on SKM_Manny_Simple. Animations of the shared skeleton set these local rotations directly,
so any difference twists the mesh (elbow, fingers...). Also the local offset length ratio.
usage: run_ue_python.ps1 -Script audit_bone_orient.py -ScriptArgs "<mesh path> [...]" """
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L


def local_pose(path):
    actor = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(0, 0, -100000))
    c = actor.skeletal_mesh_component; c.set_skeletal_mesh_asset(unreal.load_asset(path))
    out = {}
    for n in c.get_all_socket_names():
        if c.get_bone_index(n) < 0:
            continue
        t = c.get_socket_transform(n, unreal.RelativeTransformSpace.RTS_PARENT_BONE_SPACE)
        out[str(n)] = (t.rotation, t.translation.length())
    actor.destroy_actor()
    return out


ref = local_pose(L.MANNY_MESH)
for path in [a for a in sys.argv[1:] if a.startswith("/Game/")]:
    pose = local_pose(path)
    L.log("ORIENT %s bones=%d" % (path, len(pose)))
    rows = []
    for b, (q, ln) in pose.items():
        if b not in ref:
            continue
        rq, rln = ref[b]
        d = rq.inversed() * q
        ang = math.degrees(2 * math.acos(min(1.0, abs(d.w))))
        rows.append((ang, b, ln / rln if rln > 0.5 else 1.0))
    rows.sort(reverse=True)
    L.log("ORIENT %s: %d bones over 5 deg, %d over 20 deg" % (path.split("/")[-1], sum(1 for r in rows if r[0] > 5), sum(1 for r in rows if r[0] > 20)))
    for r in rows[:40]:
        L.log("ORIENT   %-24s %5.1f deg  len x%.2f" % (r[1], r[0], r[2]))
