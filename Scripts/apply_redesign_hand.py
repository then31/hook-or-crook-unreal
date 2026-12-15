"""Rediseño v1, etapa 4: importa las cartas de la mano, los retratos y el botón principal.

Genera antes las imágenes con Scripts/generate_redesign_hand.py. Ejecutar con `py` en la consola del editor.
- /Game/HookOrCrook/Textures/Redesign/Hand/T_Hand_XX, T_Hand_XX_Play, T_Hand_XX_Dim (sRGB, BC7, con mipmaps)
- /Game/HookOrCrook/Materials/Actions/M_Action_XX pasa a usar T_Hand_XX (todas las caras de acción en la mesa).
- /Game/HookOrCrook/Materials/Redesign/Hand/M_ActionPlay_XX y M_ActionDim_XX: cartas jugables y apagadas.
- /Game/HookOrCrook/Textures/Redesign/UI/T_Portrait_<personaje>, T_Button_Primary(Hover|Off) (interfaz Slate).
"""
import os
import unreal

tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary
lib = unreal.MaterialEditingLibrary
project = unreal.Paths.project_dir()


def import_texture(src, dest_dir, name, ui):
    t = unreal.AssetImportTask()
    t.filename = src
    t.destination_path = dest_dir
    t.destination_name = name
    t.automated = True
    t.replace_existing = True
    t.save = True
    tools.import_asset_tasks([t])
    tex = unreal.load_asset(dest_dir + '/' + name)
    tex.set_editor_property('srgb', True)
    tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_BC7)
    tex.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_FROM_TEXTURE_GROUP)
    tex.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_UI if ui else unreal.TextureGroup.TEXTUREGROUP_WORLD)
    tex.set_editor_property('never_stream', True)
    tex.set_editor_property('virtual_texture_streaming', False)
    tex.set_editor_property('address_x', unreal.TextureAddress.TA_CLAMP)
    tex.set_editor_property('address_y', unreal.TextureAddress.TA_CLAMP)
    eal.save_loaded_asset(tex)
    return tex


def card_material(path, tex):
    folder, name = path.rsplit('/', 1)
    mat = unreal.load_asset(path) if eal.does_asset_exist(path) else tools.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
    lib.delete_all_material_expressions(mat)
    mat.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED)
    sample = lib.create_material_expression(mat, unreal.MaterialExpressionTextureSample)
    sample.texture = tex
    sample.set_editor_property('sampler_type', unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    assert lib.connect_material_property(sample, 'RGB', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    assert lib.connect_material_property(sample, 'A', unreal.MaterialProperty.MP_OPACITY_MASK)
    lib.recompile_material(mat)
    eal.save_loaded_asset(mat)


hand_src = os.path.join(project, 'SourceArt', 'Redesign', 'Hand')
hand_tex = '/Game/HookOrCrook/Textures/Redesign/Hand'
for i in range(17):
    for suffix, mat_path in (('', '/Game/HookOrCrook/Materials/Actions/M_Action_%02d' % i),
                             ('_Play', '/Game/HookOrCrook/Materials/Redesign/Hand/M_ActionPlay_%02d' % i),
                             ('_Dim', '/Game/HookOrCrook/Materials/Redesign/Hand/M_ActionDim_%02d' % i)):
        name = 'T_Hand_%02d%s' % (i, suffix)
        tex = import_texture(os.path.join(hand_src, name + '.png'), hand_tex, name, False)
        card_material(mat_path, tex)

ui_src = os.path.join(project, 'SourceArt', 'Redesign', 'UI')
for name in ('T_Portrait_gatlia', 'T_Portrait_lecler', 'T_Portrait_outlaw', 'T_Portrait_tmat8', 'T_Portrait_veyra',
             'T_Button_Primary', 'T_Button_PrimaryHover', 'T_Button_PrimaryOff'):
    import_texture(os.path.join(ui_src, name + '.png'), '/Game/HookOrCrook/Textures/Redesign/UI', name, True)
unreal.log('HOC_HAND_APPLIED')
