"""Bind pose probe: component-space scale and local translation of a few bones, per mesh. Editor tooling only."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal, dt_anim_lib as L
for path in [L.MANNY_MESH, "/Game/DarkTouch/Characters/SKM_Hero", "/Game/DarkTouch/Characters/SKM_Guard"]:
    m = unreal.load_asset(path)
    actor = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(0, 0, -100000))
    c = actor.skeletal_mesh_component; c.set_skeletal_mesh_asset(m)
    out = []
    for b in ["root", "pelvis", "spine_01", "thigh_l", "calf_l", "foot_l", "upperarm_r", "hand_r", "head"]:
        t = c.get_socket_transform(b, unreal.RelativeTransformSpace.RTS_COMPONENT)
        p = c.get_socket_transform(b, unreal.RelativeTransformSpace.RTS_PARENT_BONE_SPACE)
        out.append("%s cs=(%.1f,%.1f,%.1f) s=%.3f local=(%.2f,%.2f,%.2f) ls=%.3f" % (b, t.translation.x, t.translation.y, t.translation.z, t.scale3d.x, p.translation.x, p.translation.y, p.translation.z, p.scale3d.x))
    L.log("BIND %s | %s" % (path.split("/")[-1], " | ".join(out)))
    actor.destroy_actor()
