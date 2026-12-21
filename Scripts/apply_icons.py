"""Importa los iconos de SourceArt/Redesign/Icons/512 (siluetas blancas) a /Game/HookOrCrook/Textures/Redesign/Icons.

Ejecutar con `py` en la consola del editor, o sin abrirlo:
  UnrealEditor-Cmd.exe unreal.uproject -run=pythonscript -script=Scripts/apply_icons.py
La interfaz los dibuja teñidos (SignalIcon en VisualSignals.inl). Llevan mips para que se vean limpios en pequeño.
"""
import glob
import os
import unreal

tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary
dest = '/Game/HookOrCrook/Textures/Redesign/Icons'
src = os.path.join(unreal.Paths.project_dir(), 'SourceArt', 'Redesign', 'Icons', '512')

for path in sorted(glob.glob(os.path.join(src, 'T_Icon_*.png'))):
    name = os.path.splitext(os.path.basename(path))[0]
    t = unreal.AssetImportTask()
    t.filename = path
    t.destination_path = dest
    t.destination_name = name
    t.automated = True
    t.replace_existing = True
    t.save = True
    tools.import_asset_tasks([t])
    tex = unreal.load_asset(dest + '/' + name)
    tex.set_editor_property('srgb', True)
    tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
    tex.set_editor_property('never_stream', True)
    tex.set_editor_property('address_x', unreal.TextureAddress.TA_CLAMP)
    tex.set_editor_property('address_y', unreal.TextureAddress.TA_CLAMP)
    eal.save_loaded_asset(tex)
unreal.log('HOC_ICONS_APPLIED')
