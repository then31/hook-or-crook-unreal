import unreal, os
assets=unreal.AssetToolsHelpers.get_asset_tools()
lib=unreal.MaterialEditingLibrary
root='/Game/HookOrCrook'
source=os.path.join(unreal.Paths.project_dir(),'SourceArt','Dice')
for name,file in [('Marked','die_face_mark.png'),('Empty','die_face_empty.png')]:
    task=unreal.AssetImportTask();task.filename=os.path.join(source,file)
    task.destination_path=root+'/Textures/Dice';task.destination_name='T_Die'+name
    task.automated=True;task.replace_existing=True;task.save=True;assets.import_asset_tasks([task])
    tex=unreal.load_asset(root+'/Textures/Dice/T_Die'+name)
    tex.set_editor_property('srgb',False)
    tex.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    unreal.EditorAssetLibrary.save_loaded_asset(tex)
    path=root+'/Materials/Dice/M_Die'+name
    mat=unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else assets.create_asset('M_Die'+name,root+'/Materials/Dice',unreal.Material,unreal.MaterialFactoryNew())
    lib.delete_all_material_expressions(mat)
    mat.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
    texnode=lib.create_material_expression(mat,unreal.MaterialExpressionTextureSample);texnode.texture=tex
    texnode.set_editor_property('sampler_type',unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    shade=lib.create_material_expression(mat,unreal.MaterialExpressionScalarParameter);shade.set_editor_property('parameter_name','Shade');shade.set_editor_property('default_value',1.)
    # Lift the dark stock toward slate blue while preserving the gold symbol.
    inverse=lib.create_material_expression(mat,unreal.MaterialExpressionOneMinus)
    assert lib.connect_material_expressions(texnode,'R',inverse,'')
    tint=lib.create_material_expression(mat,unreal.MaterialExpressionConstant3Vector)
    tint.set_editor_property('constant',unreal.LinearColor(.05,.07,.10,1))
    lift=lib.create_material_expression(mat,unreal.MaterialExpressionMultiply)
    lib.connect_material_expressions(inverse,'',lift,'A');lib.connect_material_expressions(tint,'',lift,'B')
    colored=lib.create_material_expression(mat,unreal.MaterialExpressionAdd)
    lib.connect_material_expressions(texnode,'RGB',colored,'A');lib.connect_material_expressions(lift,'',colored,'B')
    multiply=lib.create_material_expression(mat,unreal.MaterialExpressionMultiply)
    lib.connect_material_expressions(colored,'',multiply,'A');lib.connect_material_expressions(shade,'',multiply,'B')
    power=lib.create_material_expression(mat,unreal.MaterialExpressionPower);power.set_editor_property('const_exponent',2.2)
    lib.connect_material_expressions(multiply,'',power,'Base');lib.connect_material_property(power,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.recompile_material(mat);unreal.EditorAssetLibrary.save_loaded_asset(mat)
unreal.log('HOC_DICE_ASSETS_READY')
