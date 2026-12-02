"""Prints the content and skin weights of a skinned FBX. Editor tooling only.
usage: blender -b --factory-startup --python inspect_skin.py -- <file.fbx>"""
import sys
import bpy

path = sys.argv[sys.argv.index("--") + 1]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=path)

for ob in bpy.data.objects:
    print("OBJ", ob.name, ob.type, "parent=", ob.parent.name if ob.parent else None)
    if ob.type == "MESH":
        me = ob.data
        print("  verts", len(me.vertices), "faces", len(me.polygons), "uv", [u.name for u in me.uv_layers],
              "mats", [m.name if m else None for m in me.materials], "groups", len(ob.vertex_groups))
        names = {g.index: g.name for g in ob.vertex_groups}
        dominant = {}
        for v in me.vertices:
            if not v.groups:
                dominant["<none>"] = dominant.get("<none>", 0) + 1
                continue
            g = max(v.groups, key=lambda e: e.weight)
            n = names[g.group]
            dominant[n] = dominant.get(n, 0) + 1
        for n, c in sorted(dominant.items(), key=lambda kv: -kv[1])[:40]:
            print("   dom", n, c)
        # loose parts
        import bmesh
        bm = bmesh.new(); bm.from_mesh(me); bm.verts.ensure_lookup_table()
        seen = set(); islands = []
        for v in bm.verts:
            if v.index in seen:
                continue
            stack = [v]; seen.add(v.index); n = 0
            while stack:
                x = stack.pop(); n += 1
                for e in x.link_edges:
                    o = e.other_vert(x)
                    if o.index not in seen:
                        seen.add(o.index); stack.append(o)
            islands.append(n)
        islands.sort(reverse=True)
        print("  islands", len(islands), islands[:20])
    if ob.type == "ARMATURE":
        print("  bones", len(ob.data.bones), [b.name for b in ob.data.bones][:12])
