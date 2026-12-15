import unreal
task=unreal.AssetImportTask()
task.filename=r"C:\WORK\Video Game\Hook or Crook\unreal\SourceArt\Audio\ExplosionReveal.wav"
task.destination_path="/Game/HookOrCrook/Audio"
task.destination_name="S_ExplosionReveal"
task.automated=True
task.replace_existing=True
task.save=True
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
sound=unreal.load_asset("/Game/HookOrCrook/Audio/S_ExplosionReveal")
assert isinstance(sound,unreal.SoundWave), "Sound import failed"
sound.set_editor_property("looping",False)
unreal.EditorAssetLibrary.save_loaded_asset(sound)
unreal.log("HOC_EXPLOSION_AUDIO_IMPORTED duration="+str(sound.get_editor_property("duration")))
