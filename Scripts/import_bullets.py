import unreal,os
root='/Game/HookOrCrook'
assets=unreal.AssetToolsHelpers.get_asset_tools();lib=unreal.MaterialEditingLibrary
source=os.path.join(unreal.Paths.project_dir(),'SourceArt','BulletMini')
for i in range(10):
    task=unreal.AssetImportTask();task.filename=os.path.join(source,'Bullet_%02d.png'%i)
    task.destination_path=root+'/Textures/Bullets';task.destination_name='T_Bullet_%02d'%i
    task.automated=True;task.replace_existing=True;task.save=True;assets.import_asset_tasks([task])
    tex=unreal.load_asset(root+'/Textures/Bullets/T_Bullet_%02d'%i)
    tex.set_editor_property('srgb',False);tex.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    unreal.EditorAssetLibrary.save_loaded_asset(tex)
    path=root+'/Materials/Bullets/M_Bullet_%02d'%i
    mat=unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else assets.create_asset('M_Bullet_%02d'%i,root+'/Materials/Bullets',unreal.Material,unreal.MaterialFactoryNew())
    lib.delete_all_material_expressions(mat);mat.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property('blend_mode',unreal.BlendMode.BLEND_MASKED)
    sample=lib.create_material_expression(mat,unreal.MaterialExpressionTextureSample);sample.texture=tex
    sample.set_editor_property('sampler_type',unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    power=lib.create_material_expression(mat,unreal.MaterialExpressionPower);power.set_editor_property('const_exponent',2.2)
    assert lib.connect_material_expressions(sample,'RGB',power,'Base')
    assert lib.connect_material_property(power,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    assert lib.connect_material_property(sample,'A',unreal.MaterialProperty.MP_OPACITY_MASK)
    lib.recompile_material(mat);unreal.EditorAssetLibrary.save_loaded_asset(mat)
unreal.log('HOC_BULLET_MATERIALS_READY')
