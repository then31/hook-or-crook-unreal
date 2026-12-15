import unreal,os
root='/Game/HookOrCrook';assets=unreal.AssetToolsHelpers.get_asset_tools()
for name in ['OpponentAvatar','OpponentBack','OpponentBackTilt','TableBackground']:
    folder='rendered' if name=='TableBackground' else 'assets'
    task=unreal.AssetImportTask();task.filename=os.path.join(unreal.Paths.project_dir(),'SourceArt','TableUI',folder,name+'.png');task.destination_path=root+'/Textures/TableUI';task.destination_name='T_'+name;task.automated=True;task.replace_existing=True;task.save=True;assets.import_asset_tasks([task])
    tex=unreal.load_asset(root+'/Textures/TableUI/T_'+name);tex.set_editor_property('srgb',False);tex.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON);tex.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS);unreal.EditorAssetLibrary.save_loaded_asset(tex)
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem);assert levels.load_level(root+'/Maps/MainTable')
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for actor in actors.get_all_level_actors():
    name=actor.get_actor_label()
    if name=='TableBulletDeck':actor.set_actor_location(unreal.Vector(-274.4145,-650.2925,12),False,False)
    if name=='TableActionDeck':actor.set_actor_location(unreal.Vector(-274.4145,650.2925,12),False,False)
    if name=='TableDie':actor.set_actor_location(unreal.Vector(16.5,-641.5,14),False,False)
assert levels.save_current_level()
unreal.log('HOC_OPPONENTS_IMPORTED')
