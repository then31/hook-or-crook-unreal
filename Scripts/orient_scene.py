import unreal
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert levels.load_level('/Game/HookOrCrook/Maps/MainTable')
for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
    if isinstance(a,unreal.CameraActor):
        a.set_actor_rotation(unreal.Rotator(pitch=-90,yaw=0,roll=0),False)
        unreal.EditorLevelLibrary.set_level_viewport_camera_info(a.get_actor_location(),a.get_actor_rotation())
    elif isinstance(a,unreal.StaticMeshActor):
        a.set_actor_rotation(unreal.Rotator(pitch=0,yaw=90,roll=0),False)
    elif isinstance(a,unreal.DirectionalLight):
        a.set_actor_rotation(unreal.Rotator(pitch=-65,yaw=-30,roll=0),False)
assert levels.save_current_level()
