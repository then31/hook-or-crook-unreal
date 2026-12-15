"""Rediseño v1, etapa 6: importa los fondos del menú, de "Elige tu pistolero" y del fin de la partida.

Genera antes las imágenes con Scripts/generate_redesign_screens.py. Ejecutar con `py` en la consola del editor.
- /Game/HookOrCrook/Textures/Redesign/Screens/T_Menu_Bg, T_Setup_Bg, T_Victory_Bg (sRGB, BC7, grupo UI).
"""
import os
import unreal

tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary
src = os.path.join(unreal.Paths.project_dir(), 'SourceArt', 'Redesign', 'Screens')
dest = '/Game/HookOrCrook/Textures/Redesign/Screens'
for name in ('T_Menu_Bg', 'T_Setup_Bg', 'T_Victory_Bg'):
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
    tex.set_editor_property('address_x', unreal.TextureAddress.TA_CLAMP)
    tex.set_editor_property('address_y', unreal.TextureAddress.TA_CLAMP)
    eal.save_loaded_asset(tex)
unreal.log('HOC_SCREENS_APPLIED')
