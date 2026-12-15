import unreal
root='/Game/HookOrCrook'
assets=unreal.AssetToolsHelpers.get_asset_tools()
lib=unreal.MaterialEditingLibrary
path=root+'/Materials/TableUI/M_TableSurface3D'
mat=unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else assets.create_asset('M_TableSurface3D',root+'/Materials/TableUI',unreal.Material,unreal.MaterialFactoryNew())
lib.delete_all_material_expressions(mat)
mat.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
mat.set_editor_property('blend_mode',unreal.BlendMode.BLEND_MASKED)
tex=lib.create_material_expression(mat,unreal.MaterialExpressionTextureSample)
tex.texture=unreal.load_asset(root+'/Textures/TableUI/T_TableBackground')
tex.sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
power=lib.create_material_expression(mat,unreal.MaterialExpressionPower);power.set_editor_property('const_exponent',2.2)
lib.connect_material_expressions(tex,'RGB',power,'Base')
base_gain=lib.create_material_expression(mat,unreal.MaterialExpressionMultiply);base_gain.set_editor_property('const_b',.35)
lib.connect_material_expressions(power,'',base_gain,'A')
lib.connect_material_property(base_gain,'',unreal.MaterialProperty.MP_BASE_COLOR)
specular=lib.create_material_expression(mat,unreal.MaterialExpressionConstant);specular.r=.1
lib.connect_material_property(specular,'',unreal.MaterialProperty.MP_SPECULAR)
gain=lib.create_material_expression(mat,unreal.MaterialExpressionMultiply);gain.set_editor_property('const_b',.65)
lib.connect_material_expressions(power,'',gain,'A')
lib.connect_material_property(gain,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
lib.connect_material_property(tex,'A',unreal.MaterialProperty.MP_OPACITY_MASK)
rough=lib.create_material_expression(mat,unreal.MaterialExpressionConstant);rough.r=.85
lib.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS)
normal=lib.create_material_expression(mat,unreal.MaterialExpressionTextureSample)
normal.texture=unreal.load_asset('/Game/AutomotiveMaterials/Materials/Interior/Textile/Textures/T_TextilePlain_N')
normal.sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
uv=lib.create_material_expression(mat,unreal.MaterialExpressionTextureCoordinate);uv.set_editor_property('u_tiling',30);uv.set_editor_property('v_tiling',17)
lib.connect_material_expressions(uv,'',normal,'UVs')
flat=lib.create_material_expression(mat,unreal.MaterialExpressionConstant3Vector);flat.constant=unreal.LinearColor(0,0,1,1)
blend=lib.create_material_expression(mat,unreal.MaterialExpressionLinearInterpolate);blend.set_editor_property('const_alpha',.25)
lib.connect_material_expressions(flat,'',blend,'A');lib.connect_material_expressions(normal,'RGB',blend,'B')
lib.connect_material_property(blend,'',unreal.MaterialProperty.MP_NORMAL)
lib.recompile_material(mat);unreal.EditorAssetLibrary.save_loaded_asset(mat)
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert levels.load_level(root+'/Maps/MainTable')
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for actor in actors.get_all_level_actors():
    if actor.get_actor_label()=='TableBackground':actor.static_mesh_component.set_material(0,mat)
    if actor.get_actor_label().startswith('HOC_3D_Rail_'):actors.destroy_actor(actor)
    if isinstance(actor,unreal.DirectionalLight):
        c=actor.get_component_by_class(unreal.DirectionalLightComponent)
        c.set_editor_property('cast_shadows',True)
        c.set_editor_property('light_source_angle',5.0)
        c.set_editor_property('intensity',1.5)
        c.set_mobility(unreal.ComponentMobility.MOVABLE)
leather=unreal.load_asset(root+'/VisualLab/Materials/MI_TableLeather')
metal=unreal.load_asset(root+'/VisualLab/Materials/MI_TableMetal')
for name,pos,scale,material in [
 ('Top',(1060,0,2),(.32,38.4,.18),leather),
 ('Bottom',(-1060,0,2),(.32,38.4,.18),leather),
 ('Left',(0,-1900,2),(21.0,.32,.18),leather),
 ('Right',(0,1900,2),(21.0,.32,.18),leather),
 ('TopTrim',(1038,0,4),(.05,37.5,.05),metal),
 ('BottomTrim',(-1038,0,4),(.05,37.5,.05),metal)]:
    a=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(*pos))
    a.set_actor_label('HOC_3D_Rail_'+name);a.set_folder_path('Table3D')
    a.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Cube'))
    a.static_mesh_component.set_material(0,material)
    a.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    a.set_actor_scale3d(unreal.Vector(*scale))
assert levels.save_current_level()
unreal.log('HOC_TABLE3D_APPLIED')


