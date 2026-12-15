import unreal
a=unreal.AssetToolsHelpers.get_asset_tools();lib=unreal.MaterialEditingLibrary
folder='/Game/HookOrCrook/Materials';path=folder+'/M_HandShadow'
m=unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else a.create_asset('M_HandShadow',folder,unreal.Material,unreal.MaterialFactoryNew())
lib.delete_all_material_expressions(m)
m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_TRANSLUCENT)
uv=lib.create_material_expression(m,unreal.MaterialExpressionTextureCoordinate)
c=lib.create_material_expression(m,unreal.MaterialExpressionCustom)
c.set_editor_property('code','float2 q=abs(UV-0.5)-float2(0.385,0.41); float d=length(max(q,0))+min(max(q.x,q.y),0)-0.035; return (1-smoothstep(-0.025,0.065,d))*0.48;')
c.set_editor_property('output_type',unreal.CustomMaterialOutputType.CMOT_FLOAT1)
i=unreal.CustomInput();i.set_editor_property('input_name','UV');c.set_editor_property('inputs',[i])
lib.connect_material_expressions(uv,'',c,'UV')
lib.connect_material_property(c,'',unreal.MaterialProperty.MP_OPACITY)
black=lib.create_material_expression(m,unreal.MaterialExpressionConstant3Vector);black.set_editor_property('constant',unreal.LinearColor(0,0,0,1))
lib.connect_material_property(black,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
lib.recompile_material(m);unreal.EditorAssetLibrary.save_loaded_asset(m)
unreal.log('HOC_HAND_SHADOW_READY')
