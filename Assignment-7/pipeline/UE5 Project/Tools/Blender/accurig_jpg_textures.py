"""Second step after prepare_for_accurig.py: re-encodes the BaseColor and Normal maps embedded in the FBX as JPG (q92),
in place. ActorCore refused the Blademaster upload at a 19 MB package (designer, 2026-11-11) while 12-15 MB ones went
through; PNG maps made Mage, Tank and Berserker ~21 MB. BaseColor is saved raw (save_render darkened it); the Normal
map goes through save_render, which keeps Non-Color data exact (average colour checked against the source).
usage: blender -b --factory-startup --python accurig_jpg_textures.py -- <for_accurig.fbx> <tmp_dir>
Only maps named *BaseColor* / *Normal* are converted (raw Meshy exports name them differently: left as they are)."""
import bpy, sys, os
src, tmp = sys.argv[sys.argv.index("--") + 1:]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=src)
os.makedirs(tmp, exist_ok=True)
sc = bpy.context.scene
sc.render.image_settings.file_format = "JPEG"; sc.render.image_settings.quality = 92
for img in list(bpy.data.images):
    if not any(k in img.name for k in ("BaseColor", "Normal")): continue
    path = os.path.join(tmp, os.path.splitext(img.name)[0] + ".jpg")
    if "Normal" in img.name: img.save_render(path, scene=sc)
    else: img.filepath_raw = path; img.file_format = "JPEG"; img.save(quality=92)
    is_normal = "Normal" in img.name
    new = bpy.data.images.load(path); new.pack()
    if is_normal: new.colorspace_settings.name = "Non-Color"
    img.user_remap(new); bpy.data.images.remove(img)
    new.name = os.path.basename(path)
    print("JPG", new.name, os.path.getsize(path))
bpy.ops.export_scene.fbx(filepath=src, object_types={"MESH"}, path_mode="COPY", embed_textures=True)
print("EXPORTED", src, os.path.getsize(src))
