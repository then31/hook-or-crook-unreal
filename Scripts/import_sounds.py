"""Importa SourceArt/Audio/S_*.wav (Scripts/generate_sounds.py) a /Game/HookOrCrook/Audio.

  UnrealEditor-Cmd.exe unreal.uproject -run=pythonscript -script=Scripts/import_sounds.py
"""
import glob
import os
import unreal

tools = unreal.AssetToolsHelpers.get_asset_tools()
dest = '/Game/HookOrCrook/Audio'
src = os.path.join(unreal.Paths.project_dir(), 'SourceArt', 'Audio')
done = 0
for path in sorted(glob.glob(os.path.join(src, 'S_*.wav'))):
    name = os.path.splitext(os.path.basename(path))[0]
    t = unreal.AssetImportTask()
    t.filename = path
    t.destination_path = dest
    t.destination_name = name
    t.automated = True
    t.replace_existing = True
    t.save = True
    tools.import_asset_tasks([t])
    sound = unreal.load_asset(dest + '/' + name)
    assert isinstance(sound, unreal.SoundWave), name
    sound.set_editor_property('looping', False)
    unreal.EditorAssetLibrary.save_loaded_asset(sound)
    done += 1
unreal.log('HOC_SOUNDS_IMPORTED %d' % done)
