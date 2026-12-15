"""Rediseño v1, etapa 5: importa el arte de los momentos de cámara.

Genera antes las imágenes con Scripts/generate_redesign_moments.py. Ejecutar con `py` en la consola del editor.
- /Game/HookOrCrook/Textures/Redesign/Moments/T_BulletFace_XX, T_Impact_Art, T_Defense_Bg, T_FigureGlow_<personaje>
  (sRGB, BC7, grupo UI, sin streaming). Las dibuja Slate (MomentsUi.inl); no hay materiales nuevos.
"""
import os
import unreal

tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary
src = os.path.join(unreal.Paths.project_dir(), 'SourceArt', 'Redesign', 'Moments')
dest = '/Game/HookOrCrook/Textures/Redesign/Moments'

# Desde el 15/12/2026 T_BulletFace_XX lo importa Scripts/apply_redesign_bullets.py.
names = ['T_Impact_Art', 'T_Defense_Bg']
names += ['T_FigureGlow_%s' % k for k in ('gatlia', 'lecler', 'outlaw', 'tmat8', 'veyra')]
for name in names:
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
unreal.log('HOC_MOMENTS_APPLIED')
