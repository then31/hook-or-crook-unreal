import unreal
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert levels.load_level('/Game/HookOrCrook/Maps/MainTable')
for actor in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
    if isinstance(actor,unreal.CameraActor):
        actor.camera_component.set_editor_property('projection_mode',unreal.CameraProjectionMode.PERSPECTIVE)
        actor.camera_component.set_editor_property('field_of_view',56.0)
assert levels.save_current_level()
