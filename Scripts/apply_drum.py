"""Rediseño v1, etapa 3: importa las capas del tambor de revólver.

Texturas: /Game/HookOrCrook/Textures/Redesign/Table/T_Drum, T_Drum_Shadow, T_Drum_Shine
El widget de la mesa (RivalsUi.inl / CenterTableUi.inl) las muestra en planos con M_RivalFigure.
Genera antes las imágenes con Scripts/generate_drum.py. Ejecutar con `py` en la consola del editor.
"""
import os
import unreal

tex_dir = '/Game/HookOrCrook/Textures/Redesign/Table'
src = os.path.join(unreal.Paths.project_dir(), 'SourceArt', 'Redesign', 'Scene', 'Drum')
tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary

for name in ('T_Drum', 'T_Drum_Shadow', 'T_Drum_Shine'):
    t = unreal.AssetImportTask()
    t.filename = os.path.join(src, name + '.png')
    t.destination_path = tex_dir
    t.destination_name = name
    t.automated = True
    t.replace_existing = True
    t.save = True
    tools.import_asset_tasks([t])
    tex = unreal.load_asset(tex_dir + '/' + name)
    tex.set_editor_property('srgb', True)
    tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_BC7)
    tex.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_FROM_TEXTURE_GROUP)
    tex.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property('never_stream', True)
    tex.set_editor_property('virtual_texture_streaming', False)
    tex.set_editor_property('address_x', unreal.TextureAddress.TA_CLAMP)
    tex.set_editor_property('address_y', unreal.TextureAddress.TA_CLAMP)
    eal.save_loaded_asset(tex)
unreal.log('HOC_DRUM_APPLIED')
