"""Importa los retratos grises (Scripts/generate_gray_portraits.py) a /Game/HookOrCrook/Textures/Redesign/UI.

Mismos ajustes que los retratos a color: sRGB, BC7, grupo UI, sin streaming. Ejecutar con `py` en la consola del editor.
"""
import os
import unreal

tools = unreal.AssetToolsHelpers.get_asset_tools()
src = os.path.join(unreal.Paths.project_dir(), 'SourceArt', 'Redesign', 'UI')
dest = '/Game/HookOrCrook/Textures/Redesign/UI'
for key in ('gatlia', 'lecler', 'outlaw', 'tmat8', 'veyra'):
    name = f'T_Portrait_{key}_Gray'
    t = unreal.AssetImportTask()
    t.filename = os.path.join(src, name + '.png')
    t.destination_path = dest
    t.destination_name = name
    t.automated = True
    t.replace_existing = True
    t.save = True
    tools.import_asset_tasks([t])
    tex = unreal.load_asset(dest + '/' + name)
    tex.set_editor_property('srgb', True)
    tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_BC7)
    tex.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property('never_stream', True)
    tex.set_editor_property('virtual_texture_streaming', False)
    unreal.EditorAssetLibrary.save_loaded_asset(tex)
unreal.log('HOC_GRAY_PORTRAITS_APPLIED')
