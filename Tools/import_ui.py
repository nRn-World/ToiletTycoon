import unreal
t = unreal.AssetImportTask()
t.filename = r"D:/APPS By nRn World/Games/ToiletTycoonUE/Branding/icon_512.png"
t.destination_path = "/Game/UI"; t.automated = True; t.save = True; t.replace_existing = True
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
tex = unreal.load_asset("/Game/UI/icon_512")
tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
unreal.EditorAssetLibrary.save_loaded_asset(tex)
unreal.log("IMPORTED_UI")
