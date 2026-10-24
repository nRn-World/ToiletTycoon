import unreal

at = unreal.AssetToolsHelpers.get_asset_tools()
name, path = "M_Flat", "/Game/Materials"
if unreal.EditorAssetLibrary.does_asset_exist(path + "/" + name):
    unreal.EditorAssetLibrary.delete_asset(path + "/" + name)
mat = at.create_asset(name, path, unreal.Material, unreal.MaterialFactoryNew())
mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
node = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -300, 0)
node.set_editor_property("parameter_name", "Color")
node.set_editor_property("default_value", unreal.LinearColor(0.5, 0.5, 0.5, 1.0))
unreal.MaterialEditingLibrary.connect_material_property(node, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
unreal.MaterialEditingLibrary.recompile_material(mat)
unreal.EditorAssetLibrary.save_loaded_asset(mat)
unreal.log("MADE_FLAT")
