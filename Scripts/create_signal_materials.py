import unreal
assets=unreal.AssetToolsHelpers.get_asset_tools();lib=unreal.MaterialEditingLibrary
root='/Game/HookOrCrook/Materials'
def material(name,folder):
    p=folder+'/'+name
    m=unreal.load_asset(p) if unreal.EditorAssetLibrary.does_asset_exist(p) else assets.create_asset(name,folder,unreal.Material,unreal.MaterialFactoryNew())
    lib.delete_all_material_expressions(m);return m
m=material('M_SignalGold',root)
m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_TRANSLUCENT)
c=lib.create_material_expression(m,unreal.MaterialExpressionConstant3Vector);c.constant=unreal.LinearColor(1,.50,.055,1)
lib.connect_material_property(c,'',unreal.MaterialProperty.MP_BASE_COLOR)
g=lib.create_material_expression(m,unreal.MaterialExpressionMultiply);g.set_editor_property('const_b',.55)
lib.connect_material_expressions(c,'',g,'A');lib.connect_material_property(g,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
a=lib.create_material_expression(m,unreal.MaterialExpressionScalarParameter);a.set_editor_property('parameter_name','Opacity');a.set_editor_property('default_value',1.0)
lib.connect_material_property(a,'',unreal.MaterialProperty.MP_OPACITY)
lib.recompile_material(m);unreal.EditorAssetLibrary.save_loaded_asset(m)
m=material('M_TurnTokenFace',root+'/Tokens')
m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_MASKED)
s=lib.create_material_expression(m,unreal.MaterialExpressionTextureSample)
s.texture=unreal.load_asset('/Game/HookOrCrook/Textures/Tokens/T_token_turn_front');s.sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR
lib.connect_material_property(s,'RGB',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
lib.connect_material_property(s,'A',unreal.MaterialProperty.MP_OPACITY_MASK)
lib.recompile_material(m);unreal.EditorAssetLibrary.save_loaded_asset(m)
unreal.log('HOC_SIGNALS_MATERIALS_READY')
