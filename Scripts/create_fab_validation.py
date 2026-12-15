import unreal
root='/Game/HookOrCrook/VisualLab'
assets=unreal.AssetToolsHelpers.get_asset_tools()
lib=unreal.MaterialEditingLibrary
sources={
 'MI_TableLeather':'/Game/AutomotiveMaterials/Materials/Interior/Leather/MI_Leather_Black',
 'MI_TableFelt':'/Game/AutomotiveMaterials/Materials/Interior/Textile/MI_TextilePlain_Black',
 'MI_TableMetal':'/Game/AutomotiveMaterials/Materials/Interior/Metal/MI_Metal_Chrome_Black'
}
mats=[]
for name,path in sources.items():
    target=root+'/Materials/'+name
    mat=unreal.load_asset(target) if unreal.EditorAssetLibrary.does_asset_exist(target) else assets.duplicate_asset(name,root+'/Materials',unreal.load_asset(path))
    assert mat
    lib.set_material_instance_scalar_parameter_value(mat,'Roughness Min',.45)
    lib.set_material_instance_scalar_parameter_value(mat,'Roughness Max',.72)
    lib.update_material_instance(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat)
    mats.append(mat)
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert not unreal.EditorAssetLibrary.does_asset_exist(root+'/Maps/FabValidation'), 'Validation map already exists; refusing to overwrite'
assert levels.new_level(root+'/Maps/FabValidation')
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for i,mat in enumerate(mats):
    a=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(0,(i-1)*180,0))
    a.set_actor_label(list(sources)[i])
    a.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Cube'))
    a.static_mesh_component.set_material(0,mat)
    a.set_actor_scale3d(unreal.Vector(1.5,1.5,.15))
light=actors.spawn_actor_from_class(unreal.DirectionalLight,unreal.Vector(0,0,500),unreal.Rotator(-55,-30,0))
light.light_component.set_editor_property('intensity',3.0)
sky=actors.spawn_actor_from_class(unreal.SkyLight,unreal.Vector(0,0,300))
for i,name in enumerate(['token_turn_front','token_poison_front','token_freeze_front','token_no_target_front','wound_token']):
    a=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(200,(i-2)*100,10))
    a.set_actor_label(name)
    a.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Plane'))
    a.static_mesh_component.set_material(0,unreal.load_asset('/Game/HookOrCrook/Materials/Tokens/M_'+name))
    a.set_actor_scale3d(unreal.Vector(.6,.9 if name!='wound_token' else .6,1))
fx=actors.spawn_actor_from_class(unreal.NiagaraActor,unreal.Vector(0,0,80))
fx.set_actor_label('Preview_SparkBurst')
fx.get_component_by_class(unreal.NiagaraComponent).set_asset(unreal.load_asset('/Game/NiagaraExamples/FX_Sparks/NS_Spark_Burst'))
camera=actors.spawn_actor_from_class(unreal.CameraActor,unreal.Vector(550,0,650),unreal.Rotator(-55,180,0))
unreal.EditorLevelLibrary.set_level_viewport_camera_info(camera.get_actor_location(),camera.get_actor_rotation())
assert levels.save_current_level()
unreal.log('HOC_FAB_VALIDATION_MAP_READY')
