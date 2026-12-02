import bpy, sys, os
a = sys.argv[sys.argv.index("--")+1:]
bpy.ops.wm.open_mainfile(filepath=a[0])
for o in list(bpy.data.objects):
    if o.name != "SKM_Hero": bpy.data.objects.remove(o)
bpy.ops.export_scene.fbx(filepath=a[1], object_types={'MESH'}, path_mode='COPY', embed_textures=True)
print("EXP", a[1], os.path.getsize(a[1]), len(bpy.data.objects["SKM_Hero"].data.vertices))
