import os
import unreal

ROOT = '/Game/HookOrCrook'
SOURCE = os.path.join(unreal.Paths.project_dir(), 'SourceArt', 'Tokens')
assets = unreal.AssetToolsHelpers.get_asset_tools()
lib = unreal.MaterialEditingLibrary
names = ['token_' + kind + '_' + side for kind in ['turn', 'poison', 'freeze', 'no_target'] for side in ['front', 'back']] + ['wound_token']

for name in names:
    task = unreal.AssetImportTask()
    task.filename = os.path.join(SOURCE, name + '.png')
    task.destination_path = ROOT + '/Textures/Tokens'
    task.destination_name = 'T_' + name
    task.automated = True
    task.replace_existing = False
    task.save = True
    path = task.destination_path + '/' + task.destination_name
    if not unreal.EditorAssetLibrary.does_asset_exist(path):
        assets.import_asset_tasks([task])
    tex = unreal.load_asset(path)
    assert tex, 'Missing token: ' + name
    tex.set_editor_property('srgb', True)
    tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_DEFAULT)
    tex.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_FROM_TEXTURE_GROUP)
    unreal.EditorAssetLibrary.save_loaded_asset(tex)

    mat_path = ROOT + '/Materials/Tokens/M_' + name
    mat = unreal.load_asset(mat_path)
    if mat is None:
        mat = assets.create_asset('M_' + name, ROOT + '/Materials/Tokens', unreal.Material, unreal.MaterialFactoryNew())
    lib.delete_all_material_expressions(mat)
    mat.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED)
    mat.set_editor_property('two_sided', False)
    sample = lib.create_material_expression(mat, unreal.MaterialExpressionTextureSample)
    sample.texture = tex
    sample.set_editor_property('sampler_type', unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    assert lib.connect_material_property(sample, 'RGB', unreal.MaterialProperty.MP_BASE_COLOR)
    assert lib.connect_material_property(sample, 'A', unreal.MaterialProperty.MP_OPACITY_MASK)
    roughness = lib.create_material_expression(mat, unreal.MaterialExpressionConstant)
    roughness.set_editor_property('r', .48)
    assert lib.connect_material_property(roughness, '', unreal.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat)
    unreal.log('HOC_TOKEN_READY ' + name)

unreal.log('HOC_TOKENS_COMPLETE 9 textures; 9 lit materials')
