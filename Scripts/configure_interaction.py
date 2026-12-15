import unreal
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert levels.load_level('/Game/HookOrCrook/Maps/MainTable')
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
mode=unreal.load_class(None,'/Script/HookOrCrook.HookTableGameMode')
assert mode
world.get_world_settings().set_editor_property('default_game_mode',mode)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for actor in actors.get_all_level_actors():
    if actor.get_actor_label().startswith('Preview_Hand_'):
        actors.destroy_actor(actor)
    elif isinstance(actor,unreal.RectLight):
        light=actor.get_component_by_class(unreal.RectLightComponent)
        light.set_editor_property('intensity_units',unreal.LightUnits.LUMENS)
        light.set_editor_property('intensity',2400.0 if actor.get_actor_label()=='Key_Warm' else 1500.0)
assert levels.save_current_level()
unreal.log('HOC_INTERACTION_MAP_CONFIGURED')
