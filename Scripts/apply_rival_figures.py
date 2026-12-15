"""Rediseño v1, etapa 2: importa las figuras de los rivales y crea M_RivalFigure.

Texturas: /Game/HookOrCrook/Textures/Redesign/Rivals/T_Rival_<nombre> y T_Rival_<nombre>_Glow
Material: /Game/HookOrCrook/Materials/Redesign/M_RivalFigure (translúcido, sin iluminación) con
  Figure, Glow (texturas), Brightness, Desaturation, GlowStrength (escalares), GlowColor (vector).
También fija la prioridad de orden translúcido de SaloonTable en 10 (las figuras usan 1 a 5),
para que el borde de la mesa tape la base de las figuras.
Genera antes las imágenes con Scripts/generate_rival_figures.py. Ejecutar con `py` en la consola del editor.
"""
import os
import unreal

root = '/Game/HookOrCrook'
tex_dir = root + '/Textures/Redesign/Rivals'
mat_dir = root + '/Materials/Redesign'
src = os.path.join(unreal.Paths.project_dir(), 'SourceArt', 'Redesign', 'Scene', 'Rivals')
tools = unreal.AssetToolsHelpers.get_asset_tools()
lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
NAMES = ['gatlia', 'lecler', 'outlaw', 'tmat8', 'veyra']


def import_texture(file, name, glow):
    t = unreal.AssetImportTask()
    t.filename = os.path.join(src, file)
    t.destination_path = tex_dir
    t.destination_name = name
    t.automated = True
    t.replace_existing = True
    t.save = True
    tools.import_asset_tasks([t])
    tex = unreal.load_asset(tex_dir + '/' + name)
    if glow:
        tex.set_editor_property('srgb', False)
        tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_GRAYSCALE)
    else:
        tex.set_editor_property('srgb', True)
        tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_BC7)
    tex.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_FROM_TEXTURE_GROUP)
    tex.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property('never_stream', True)
    tex.set_editor_property('virtual_texture_streaming', False)
    tex.set_editor_property('address_x', unreal.TextureAddress.TA_CLAMP)
    tex.set_editor_property('address_y', unreal.TextureAddress.TA_CLAMP)
    eal.save_loaded_asset(tex)
    return tex


textures = {}
for n in NAMES:
    textures[n] = import_texture('T_Rival_%s.png' % n, 'T_Rival_%s' % n, False)
    import_texture('T_Rival_%s_Glow.png' % n, 'T_Rival_%s_Glow' % n, True)

path = mat_dir + '/M_RivalFigure'
mat = unreal.load_asset(path) if eal.does_asset_exist(path) else tools.create_asset('M_RivalFigure', mat_dir, unreal.Material, unreal.MaterialFactoryNew())
lib.delete_all_material_expressions(mat)
mat.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property('two_sided', True)


def conn(a, ao, b, bi):
    if not lib.connect_material_expressions(a, ao, b, bi):
        unreal.log_error('HOC_RIVALS connect failed %s.%s -> %s.%s' % (a.get_class().get_name(), ao, b.get_class().get_name(), bi))


def node(cls, x, y):
    return lib.create_material_expression(mat, cls, x, y)


def param_scalar(name, value, x, y):
    p = node(unreal.MaterialExpressionScalarParameter, x, y)
    p.set_editor_property('parameter_name', name)
    p.set_editor_property('default_value', value)
    return p


fig = node(unreal.MaterialExpressionTextureSampleParameter2D, -1200, -200)
fig.set_editor_property('parameter_name', 'Figure')
fig.texture = textures['lecler']
fig.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_COLOR
glow = node(unreal.MaterialExpressionTextureSampleParameter2D, -1200, 300)
glow.set_editor_property('parameter_name', 'Glow')
glow.texture = unreal.load_asset(tex_dir + '/T_Rival_lecler_Glow')
glow.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE
bright = param_scalar('Brightness', 1.0, -900, -400)
desat_amount = param_scalar('Desaturation', 0.0, -900, -300)
strength = param_scalar('GlowStrength', 0.0, -900, 400)
gcolor = node(unreal.MaterialExpressionVectorParameter, -900, 550)
gcolor.set_editor_property('parameter_name', 'GlowColor')
gcolor.set_editor_property('default_value', unreal.LinearColor(1.0, 0.045, 0.028, 1.0))

desat = node(unreal.MaterialExpressionDesaturation, -700, -250)
conn(fig, 'RGB', desat, '')
conn(desat_amount, '', desat, 'Fraction')
col = node(unreal.MaterialExpressionMultiply, -500, -250)
conn(desat, '', col, 'A')
conn(bright, '', col, 'B')

g = node(unreal.MaterialExpressionMultiply, -700, 350)
conn(glow, 'R', g, 'A')
conn(strength, '', g, 'B')
inva = node(unreal.MaterialExpressionOneMinus, -700, 150)
conn(fig, 'A', inva, '')
gw = node(unreal.MaterialExpressionMultiply, -500, 300)
conn(g, '', gw, 'A')
conn(inva, '', gw, 'B')
opacity = node(unreal.MaterialExpressionAdd, -300, 200)
conn(fig, 'A', opacity, 'A')
conn(gw, '', opacity, 'B')

col_a = node(unreal.MaterialExpressionMultiply, -300, -250)
conn(col, '', col_a, 'A')
conn(fig, 'A', col_a, 'B')
gcol_rgb = node(unreal.MaterialExpressionComponentMask, -700, 550)
gcol_rgb.set_editor_property('r', True)
gcol_rgb.set_editor_property('g', True)
gcol_rgb.set_editor_property('b', True)
gcol_rgb.set_editor_property('a', False)
conn(gcolor, '', gcol_rgb, '')
glow_col = node(unreal.MaterialExpressionMultiply, -300, 450)
conn(gcol_rgb, '', glow_col, 'A')
conn(gw, '', glow_col, 'B')
num = node(unreal.MaterialExpressionAdd, -100, -100)
conn(col_a, '', num, 'A')
conn(glow_col, '', num, 'B')
safe = node(unreal.MaterialExpressionMax, -100, 200)
safe.set_editor_property('const_b', 0.001)
conn(opacity, '', safe, 'A')
emissive = node(unreal.MaterialExpressionDivide, 100, -50)
conn(num, '', emissive, 'A')
conn(safe, '', emissive, 'B')
lib.connect_material_property(emissive, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
lib.connect_material_property(opacity, '', unreal.MaterialProperty.MP_OPACITY)
lib.recompile_material(mat)
for e in (lib.get_material_compile_errors(mat) if hasattr(lib,'get_material_compile_errors') else []):
    unreal.log_error('HOC_RIVALS compile: %s' % e)
eal.save_loaded_asset(mat)

levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for actor in actors.get_all_level_actors():
    if actor.get_actor_label() == 'SaloonTable':
        actor.static_mesh_component.set_editor_property('translucency_sort_priority', 10)
assert levels.save_current_level()
unreal.log('HOC_RIVALS_APPLIED')
