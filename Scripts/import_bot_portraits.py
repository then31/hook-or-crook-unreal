import unreal,os
assets=unreal.AssetToolsHelpers.get_asset_tools()
for i in range(5):
    name='Bot_%02d'%i
    task=unreal.AssetImportTask()
    task.filename=os.path.join(unreal.Paths.project_dir(),'SourceArt','Bots',name+'.png')
    task.destination_path='/Game/HookOrCrook/Textures/Bots';task.destination_name='T_'+name
    task.automated=True;task.replace_existing=True;task.save=True
    assets.import_asset_tasks([task])
    tex=unreal.load_asset(task.destination_path+'/'+task.destination_name)
    assert tex,'Missing '+name
    tex.set_editor_property('srgb',False)
    tex.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    unreal.EditorAssetLibrary.save_loaded_asset(tex)
    unreal.log('HOC_BOT_IMPORTED '+name)
