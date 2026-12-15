import unreal
path='/Game/HookOrCrook/Materials/M_RevealSpark'
a=unreal.AssetToolsHelpers.get_asset_tools();l=unreal.MaterialEditingLibrary
m=unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else a.create_asset('M_RevealSpark','/Game/HookOrCrook/Materials',unreal.Material,unreal.MaterialFactoryNew())
l.delete_all_material_expressions(m);m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
c=l.create_material_expression(m,unreal.MaterialExpressionConstant3Vector);c.constant=unreal.LinearColor(1,.5,.045,1)
l.connect_material_property(c,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
l.recompile_material(m);unreal.EditorAssetLibrary.save_loaded_asset(m)
