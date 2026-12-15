import unreal, os, json
assets=unreal.AssetToolsHelpers.get_asset_tools();lib=unreal.MaterialEditingLibrary
root='/Game/HookOrCrook';source=r'C:\WORK\Video Game\Hook or Crook\by my assets\mini'
for name,filename in [('ActionBack','cards_back_actions.png'),('BulletBack','cards_bullets_back.png')]:
    task=unreal.AssetImportTask();task.filename=os.path.join(source,filename);task.destination_path=root+'/Textures/Cards';task.destination_name='T_'+name;task.automated=True;task.replace_existing=True;task.save=True
    assets.import_asset_tasks([task]);tex=unreal.load_asset(root+'/Textures/Cards/T_'+name)
    assert tex, filename
    tex.set_editor_property('srgb',False);tex.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON);tex.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    unreal.EditorAssetLibrary.save_loaded_asset(tex)
    folder=root+'/Materials/Cards';path=folder+'/M_'+name
    mat=unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else assets.create_asset('M_'+name,folder,unreal.Material,unreal.MaterialFactoryNew())
    lib.delete_all_material_expressions(mat);mat.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT);mat.set_editor_property('blend_mode',unreal.BlendMode.BLEND_MASKED);mat.set_editor_property('two_sided',False)
    sample=lib.create_material_expression(mat,unreal.MaterialExpressionTextureSample);sample.texture=tex;sample.set_editor_property('sampler_type',unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    power=lib.create_material_expression(mat,unreal.MaterialExpressionPower);power.set_editor_property('const_exponent',2.2)
    assert lib.connect_material_expressions(sample,'RGB',power,'Base')
    assert lib.connect_material_property(power,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    assert lib.connect_material_property(sample,'A',unreal.MaterialProperty.MP_OPACITY_MASK)
    lib.recompile_material(mat);assert unreal.EditorAssetLibrary.save_loaded_asset(mat)
    assert mat.get_editor_property('two_sided') == False
unreal.log('HOC_INDIVIDUAL_CARD_BACKS_READY')
