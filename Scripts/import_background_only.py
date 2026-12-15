import unreal,os
t=unreal.AssetImportTask();t.filename=os.path.join(unreal.Paths.project_dir(),'SourceArt','TableUI','rendered','TableBackground.png');t.destination_path='/Game/HookOrCrook/Textures/TableUI';t.destination_name='T_TableBackground';t.automated=True;t.replace_existing=True;t.save=True
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
tex=unreal.load_asset('/Game/HookOrCrook/Textures/TableUI/T_TableBackground');tex.set_editor_property('srgb',False);tex.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON);tex.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS);unreal.EditorAssetLibrary.save_loaded_asset(tex)
