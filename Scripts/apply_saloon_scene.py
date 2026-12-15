"""Rediseño v1, etapa 1: importa el ambiente del saloon y lo coloca en MainTable.

Capas (cámara ortográfica cenital, 1 uu = 1 unidad de diseño):
  z 0  TableBackground  -> M_SaloonBackdrop (opaco, sin iluminación)
  z 2  (etapa 2: rivales, entre el fondo y la mesa)
  z 4  SaloonTable      -> M_SaloonTable (translúcido, sin iluminación)
  z 12+ mazos, dado y cartas 3D
Los rieles de cuero HOC_3D_Rail_* se ocultan (no se borran).
Genera antes las imágenes con Scripts/generate_saloon_scene.py.
"""
import os
import unreal

root = '/Game/HookOrCrook'
tex_dir = root + '/Textures/Redesign'
mat_dir = root + '/Materials/Redesign'
src = os.path.join(unreal.Paths.project_dir(), 'SourceArt', 'Redesign', 'Scene')
tools = unreal.AssetToolsHelpers.get_asset_tools()
lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary


def import_texture(file, name):
    t = unreal.AssetImportTask()
    t.filename = os.path.join(src, file)
    t.destination_path = tex_dir
    t.destination_name = name
    t.automated = True
    t.replace_existing = True
    t.save = True
    tools.import_asset_tasks([t])
    tex = unreal.load_asset(tex_dir + '/' + name)
    tex.set_editor_property('srgb', True)
    tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property('never_stream', True)
    tex.set_editor_property('virtual_texture_streaming', False)
    eal.save_loaded_asset(tex)
    return tex


def unlit_material(name, tex, translucent):
    path = mat_dir + '/' + name
    mat = unreal.load_asset(path) if eal.does_asset_exist(path) else tools.create_asset(name, mat_dir, unreal.Material, unreal.MaterialFactoryNew())
    lib.delete_all_material_expressions(mat)
    mat.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT if translucent else unreal.BlendMode.BLEND_OPAQUE)
    sample = lib.create_material_expression(mat, unreal.MaterialExpressionTextureSample)
    sample.texture = tex
    sample.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_COLOR
    lib.connect_material_property(sample, 'RGB', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    if translucent:
        lib.connect_material_property(sample, 'A', unreal.MaterialProperty.MP_OPACITY)
    lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    return mat


backdrop_tex = import_texture('SaloonBackdrop.png', 'T_SaloonBackdrop')
table_tex = import_texture('SaloonTable.png', 'T_SaloonTable')
backdrop_mat = unlit_material('M_SaloonBackdrop', backdrop_tex, False)
table_mat = unlit_material('M_SaloonTable', table_tex, True)

levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert levels.load_level(root + '/Maps/MainTable')
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
plane = unreal.load_asset('/Engine/BasicShapes/Plane')
table_actor = None
for actor in actors.get_all_level_actors():
    label = actor.get_actor_label()
    if label == 'TableBackground':
        actor.static_mesh_component.set_material(0, backdrop_mat)
        actor.static_mesh_component.set_cast_shadow(False)
    elif label == 'SaloonTable':
        table_actor = actor
    elif label.startswith('HOC_3D_Rail_'):
        actor.set_actor_hidden_in_game(True)
        actor.set_is_temporarily_hidden_in_editor(True)
        actor.static_mesh_component.set_visibility(False)

if table_actor is None:
    table_actor = actors.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(0, 0, 4))
    table_actor.set_actor_label('SaloonTable')
    table_actor.set_folder_path('Table3D')
c = table_actor.static_mesh_component
c.set_static_mesh(plane)
c.set_material(0, table_mat)
c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
c.set_cast_shadow(False)
table_actor.set_actor_location(unreal.Vector(0, 0, 4), False, False)
table_actor.set_actor_rotation(unreal.Rotator(roll=0, pitch=0, yaw=90), False)  # como TableBackground
table_actor.set_actor_scale3d(unreal.Vector(38.4, 21.6, 1))
assert levels.save_current_level()
unreal.log('HOC_SALOON_APPLIED rot=%s' % table_actor.get_actor_rotation())
