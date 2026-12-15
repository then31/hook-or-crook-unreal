"""Rediseño v1: importa el estilo nuevo de las cartas de bala (Scripts/generate_redesign_bullets.py).

Ejecutar con `py` en la consola del editor. Reemplaza las texturas existentes con el mismo nombre, así que ni el
código ni los materiales cambian:
- /Game/HookOrCrook/Textures/Bullets/T_Bullet_XX: carta de mesa. Mismos ajustes que import_bullets.py (sin sRGB,
  TC_EDITOR_ICON); M_Bullet_XX la sigue elevando a 2,2 y usa su alfa como máscara.
- /Game/HookOrCrook/Textures/Redesign/Moments/T_BulletFace_XX: cara grande con 80 de margen para el brillo.
  Mismos ajustes que apply_redesign_moments.py.
"""
import os
import unreal

tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary
src = os.path.join(unreal.Paths.project_dir(), 'SourceArt', 'Redesign', 'Bullets')


def load(name, dest):
    t = unreal.AssetImportTask()
    t.filename = os.path.join(src, name + '.png')
    t.destination_path = dest
    t.destination_name = name
    t.automated = True
    t.replace_existing = True
    t.save = True
    tools.import_asset_tasks([t])
    return unreal.load_asset(dest + '/' + name)


for i in range(10):
    tex = load('T_Bullet_%02d' % i, '/Game/HookOrCrook/Textures/Bullets')
    tex.set_editor_property('srgb', False)
    tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    eal.save_loaded_asset(tex)
    face = load('T_BulletFace_%02d' % i, '/Game/HookOrCrook/Textures/Redesign/Moments')
    face.set_editor_property('srgb', True)
    face.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_BC7)
    face.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_UI)
    face.set_editor_property('never_stream', True)
    face.set_editor_property('virtual_texture_streaming', False)
    face.set_editor_property('address_x', unreal.TextureAddress.TA_CLAMP)
    face.set_editor_property('address_y', unreal.TextureAddress.TA_CLAMP)
    eal.save_loaded_asset(face)
for i in range(10):
    unreal.MaterialEditingLibrary.recompile_material(unreal.load_asset('/Game/HookOrCrook/Materials/Bullets/M_Bullet_%02d' % i))
unreal.log('HOC_BULLETS_APPLIED')
