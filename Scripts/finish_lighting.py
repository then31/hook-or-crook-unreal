import unreal
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert levels.load_level('/Game/HookOrCrook/Maps/MainTable')
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for actor in actors.get_all_level_actors():
    if isinstance(actor,unreal.RectLight):
        actor.get_component_by_class(unreal.RectLightComponent).set_editor_property('intensity',0.0)
sun=actors.spawn_actor_from_class(unreal.DirectionalLight,unreal.Vector(0,0,600),unreal.Rotator(-65,-30,0))
sun.set_actor_label('Table_SoftLight')
sun.set_folder_path('Lighting')
component=sun.get_component_by_class(unreal.DirectionalLightComponent)
component.set_editor_property('intensity',1.5)
component.set_editor_property('cast_shadows',False)
assert levels.save_current_level()
unreal.log('HOC_LIGHTING_VERIFIED')
