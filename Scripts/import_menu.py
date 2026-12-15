import unreal, os
assets=unreal.AssetToolsHelpers.get_asset_tools()
for name,ext in [('MenuArt','jpg'),('MenuLogo','png')]:
    task=unreal.AssetImportTask()
    task.filename=os.path.join(unreal.Paths.project_dir(),'SourceArt','Menu',name+'.'+ext)
    task.destination_path='/Game/HookOrCrook/Textures/Menu';task.destination_name='T_'+name
    task.automated=True;task.replace_existing=True;task.save=True
    assets.import_asset_tasks([task])
    tex=unreal.load_asset(task.destination_path+'/'+task.destination_name)
    assert tex
    tex.set_editor_property('srgb',False)
    tex.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    unreal.EditorAssetLibrary.save_loaded_asset(tex)
unreal.log('HOC_BETA_MENU_IMPORTED')
