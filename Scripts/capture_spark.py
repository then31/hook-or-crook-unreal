import unreal, time, os
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert levels.load_level('/Game/HookOrCrook/Maps/MainTable')
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
camera=next(a for a in actors.get_all_level_actors() if isinstance(a,unreal.CameraActor))
unreal.SystemLibrary.execute_console_command(None,'ShowFlag.Tonemapper 0')
unreal.SystemLibrary.execute_console_command(None,'ShowFlag.EyeAdaptation 0')
fx=actors.spawn_actor_from_class(unreal.NiagaraActor,unreal.Vector(-465.3175,-245,192))
comp=fx.get_component_by_class(unreal.NiagaraComponent)
comp.set_auto_activate(False)
comp.set_asset(unreal.load_asset('/Game/NiagaraExamples/FX_Sparks/NS_Spark_Burst'))
comp.set_editor_property('allow_scalability',False)

fx.set_actor_scale3d(unreal.Vector(2,2,2))
started=time.monotonic(); requested=False
output=os.path.join(unreal.Paths.project_saved_dir(),'Screenshots','Spark_QA.png')
def tick(dt):
    global requested
    elapsed=time.monotonic()-started
    if elapsed>12 and not requested:
        requested=True
        comp.activate(True)
        comp.advance_simulation(12,1.0/60.0)
        comp.set_paused(True)
        unreal.AutomationLibrary.take_high_res_screenshot(1280,720,output,camera=camera)
        unreal.log('HOC_QA_SCREENSHOT_REQUESTED')
    if (requested and elapsed>22 and os.path.exists(output)) or elapsed>65:
        unreal.unregister_slate_post_tick_callback(handle)
        unreal.SystemLibrary.quit_editor()
handle=unreal.register_slate_post_tick_callback(tick)






