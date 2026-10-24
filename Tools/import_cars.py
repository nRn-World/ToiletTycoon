import unreal
ROOT = r"D:/APPS By nRn World/Games/ToiletTycoonUE/ThirdParty/cars/Models/FBX format/"
tasks = []
for n in ["sedan", "suv", "taxi", "hatchback-sports", "delivery", "van"]:
    t = unreal.AssetImportTask()
    t.filename = ROOT + n + ".fbx"; t.destination_path = "/Game/Models/Cars"
    t.automated = True; t.save = True; t.replace_existing = True
    ui = unreal.FbxImportUI()
    ui.import_mesh = True; ui.import_textures = True; ui.import_materials = True; ui.import_as_skeletal = False
    ui.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    ui.static_mesh_import_data.combine_meshes = True
    t.options = ui
    tasks.append(t)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
ar = unreal.AssetRegistryHelpers.get_asset_registry()
for a in ar.get_assets_by_path("/Game/Models/Cars", recursive=False):
    o = a.get_asset()
    if isinstance(o, unreal.Texture2D):
        o.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        o.set_editor_property("filter", unreal.TextureFilter.TF_NEAREST)
        unreal.EditorAssetLibrary.save_loaded_asset(o)
unreal.log("IMPORTED_CARS")
