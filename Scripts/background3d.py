import unreal
lib=unreal.MaterialEditingLibrary
assets=unreal.AssetToolsHelpers.get_asset_tools()
root='/Game/HookOrCrook'
task=unreal.AssetImportTask()
task.filename='C:/WORK/Video Game/Hook or Crook/by my assets/game_ui/bg_game.png'
task.destination_path=root+'/Textures';task.destination_name='T_GameBackground';task.automated=True;task.save=True
assets.import_asset_tasks([task])
texture=unreal.load_asset(task.imported_object_paths[0])

def textured(name,tex,unlit=False):
    path=root+'/Materials/'+name
    if unreal.EditorAssetLibrary.does_asset_exist(path):return unreal.load_asset(path)
    mat=assets.create_asset(name,root+'/Materials',unreal.Material,unreal.MaterialFactoryNew())
    sample=lib.create_material_expression(mat,unreal.MaterialExpressionTextureSample);sample.texture=tex
    if unlit:
        mat.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
        lib.connect_material_property(sample,'RGB',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    else:
        lib.connect_material_property(sample,'RGB',unreal.MaterialProperty.MP_BASE_COLOR)
        gain=lib.create_material_expression(mat,unreal.MaterialExpressionMultiply);gain.set_editor_property('const_b',0.3)
        lib.connect_material_expressions(sample,'RGB',gain,'A');lib.connect_material_property(gain,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        rough=lib.create_material_expression(mat,unreal.MaterialExpressionConstant);rough.r=0.52
        lib.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(mat);unreal.EditorAssetLibrary.save_loaded_asset(mat);return mat

bg=textured('M_GameBackground',texture,True)
for i in range(4):textured('M_PhysicalCard_%02d'%i,unreal.load_asset(root+'/Textures/T_PreviewCard_%02d'%i))
back=textured('M_PhysicalActionBack',unreal.load_asset(root+'/Textures/T_ActionBack'))
bullet=textured('M_PhysicalBulletBack',unreal.load_asset(root+'/Textures/T_BulletBack'))
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert levels.load_level(root+'/Maps/MainTable')
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for actor in actors.get_all_level_actors():
    if isinstance(actor,unreal.StaticMeshActor):actors.destroy_actor(actor)
    elif isinstance(actor,unreal.CameraActor):
        actor.set_actor_location(unreal.Vector(0,0,1500),False,False)
        actor.set_actor_rotation(unreal.Rotator(pitch=-90,yaw=0,roll=0),False)
        actor.camera_component.set_editor_property('projection_mode',unreal.CameraProjectionMode.PERSPECTIVE)
        actor.camera_component.set_editor_property('field_of_view',56.0)
        actor.camera_component.set_editor_property('constrain_aspect_ratio',False)
        actor.camera_component.set_editor_property('auto_calculate_ortho_planes',False)
        actor.camera_component.set_editor_property('ortho_near_clip_plane',1.0)
        actor.camera_component.set_editor_property('ortho_far_clip_plane',3000.0)
        unreal.EditorLevelLibrary.set_level_viewport_camera_info(actor.get_actor_location(),actor.get_actor_rotation())
    elif isinstance(actor,unreal.DirectionalLight):
        actor.get_component_by_class(unreal.DirectionalLightComponent).set_editor_property('intensity',1.4)

def mesh(name,shape,location,scale,material):
    actor=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(*location),unreal.Rotator(pitch=0,yaw=90,roll=0))
    actor.set_actor_label(name);actor.set_folder_path('GameTable')
    actor.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/'+shape))
    actor.static_mesh_component.set_material(0,material)
    actor.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    actor.set_actor_scale3d(unreal.Vector(*scale))
    return actor
mesh('Background_UserArtwork','Plane',(0,0,0),(16,8.96,1),bg)
edge=unreal.load_asset(root+'/Materials/M_CardEdges')
for name,y,mat in [('Actions',-155,back),('Bullets',157,bullet)]:
    mesh(name+'_PhysicalDeck','Cube',(-51,y,9),(0.93,1.3,0.14),edge)
    mesh(name+'_PrintedBack','Plane',(-51,y,16.1),(0.93,1.3,1),mat)
assert levels.save_current_level()
unreal.log('HOC_3D_BACKGROUND_READY')


