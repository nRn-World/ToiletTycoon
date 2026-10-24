import unreal, os
ROOT = r"D:/APPS By nRn World/Games/ToiletTycoonUE/ThirdParty"

def fbx_task(src, dest):
    t = unreal.AssetImportTask()
    t.filename = src; t.destination_path = dest; t.automated = True; t.save = True; t.replace_existing = True
    ui = unreal.FbxImportUI()
    ui.import_mesh = True; ui.import_textures = True; ui.import_materials = True; ui.import_as_skeletal = False
    ui.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    ui.static_mesh_import_data.combine_meshes = True
    t.options = ui
    return t

tasks = []
mdir = ROOT + "/chars_mini/Models/FBX format/"
for n in ["female-a","female-b","female-c","female-d","female-e","female-f","male-a","male-b","male-c","male-d","male-e","male-f"]:
    tasks.append(fbx_task(mdir + "character-%s.fbx" % n, "/Game/Models/People"))
for n in ["aid-glasses", "aid-sunglasses", "aid-cane", "aid-crutch", "aid-mask"]:
    tasks.append(fbx_task(mdir + n + ".fbx", "/Game/Models/People"))
for f in sorted(os.listdir(ROOT + "/palettes")):
    t = unreal.AssetImportTask()
    t.filename = ROOT + "/palettes/" + f; t.destination_path = "/Game/Models/Palettes"
    t.automated = True; t.save = True; t.replace_existing = True
    tasks.append(t)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)

ar = unreal.AssetRegistryHelpers.get_asset_registry()
for a in ar.get_assets_by_path("/Game/Models/People", recursive=False):
    obj = a.get_asset()
    if isinstance(obj, unreal.MaterialInterface):
        names = [str(p) for p in unreal.MaterialEditingLibrary.get_texture_parameter_names(obj)] if hasattr(unreal.MaterialEditingLibrary, "get_texture_parameter_names") else []
        unreal.log("MATINFO %s %s %s" % (a.asset_name, obj.get_class().get_name(), names))
for a in ar.get_assets_by_path("/Game/Models/Palettes", recursive=False):
    tex = a.get_asset()
    if isinstance(tex, unreal.Texture2D):
        tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        tex.set_editor_property("filter", unreal.TextureFilter.TF_NEAREST)
        unreal.EditorAssetLibrary.save_loaded_asset(tex)
for a in ar.get_assets_by_path("/Game/Models/People", recursive=False):
    tex = a.get_asset()
    if isinstance(tex, unreal.Texture2D):
        tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        tex.set_editor_property("filter", unreal.TextureFilter.TF_NEAREST)
        unreal.EditorAssetLibrary.save_loaded_asset(tex)
unreal.log("IMPORTED_PEOPLE %d" % len(tasks))
