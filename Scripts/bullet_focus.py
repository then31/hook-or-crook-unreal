import unreal
root='/Game/HookOrCrook'
assets=unreal.AssetToolsHelpers.get_asset_tools()
task=unreal.AssetImportTask()
task.filename='C:/WORK/Video Game/Hook or Crook/by my assets/bullets_deck/Eat_Lead![face,1].png'
task.destination_path=root+'/Textures';task.destination_name='T_FeaturedBullet';task.automated=True;task.save=True
if not unreal.EditorAssetLibrary.does_asset_exist(root+'/Textures/T_FeaturedBullet'):
    assets.import_asset_tasks([task])
tex=unreal.load_asset(root+'/Textures/T_FeaturedBullet')
mat=unreal.load_asset(root+'/Materials/M_FeaturedBullet')
if not mat:
    mat=assets.create_asset('M_FeaturedBullet',root+'/Materials',unreal.Material,unreal.MaterialFactoryNew())
    lib=unreal.MaterialEditingLibrary
    sample=lib.create_material_expression(mat,unreal.MaterialExpressionTextureSample);sample.texture=tex
    lib.connect_material_property(sample,'RGB',unreal.MaterialProperty.MP_BASE_COLOR)
    gain=lib.create_material_expression(mat,unreal.MaterialExpressionMultiply);gain.set_editor_property('const_b',0.3)
    lib.connect_material_expressions(sample,'RGB',gain,'A');lib.connect_material_property(gain,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.recompile_material(mat);unreal.EditorAssetLibrary.save_loaded_asset(mat)
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert levels.load_level(root+'/Maps/MainTable')
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for a in actors.get_all_level_actors():
    label=a.get_actor_label()
    if label.startswith('Actions_'):
        p=a.get_actor_location();p.y=157;a.set_actor_location(p,False,False)
    elif label.startswith('Bullets_'):
        p=a.get_actor_location();p.y=-155;a.set_actor_location(p,False,False)
    elif label.startswith('FeaturedBullet_'):
        actors.destroy_actor(a)
for name,shape,location,scale,material in [
    ('FeaturedBullet_Stock','Cube',(0,0,12),(1.72,2.44,0.035),unreal.load_asset(root+'/Materials/M_CardEdges')),
    ('FeaturedBullet_Face','Plane',(0,0,14),(1.7,2.42,1),mat)]:
    a=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(*location),unreal.Rotator(pitch=0,yaw=90,roll=0))
    a.set_actor_label(name);a.set_folder_path('GameTable/Bullet')
    a.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/'+shape));a.static_mesh_component.set_material(0,material)
    a.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    a.set_actor_scale3d(unreal.Vector(*scale))
assert levels.save_current_level()
unreal.log('HOC_BULLET_FOCUS_READY')


