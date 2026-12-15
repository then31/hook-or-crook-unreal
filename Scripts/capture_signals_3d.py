import unreal, time, os
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert levels.load_level('/Game/HookOrCrook/Maps/MainTable')
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
camera=next(a for a in actors.get_all_level_actors() if isinstance(a,unreal.CameraActor))
unreal.SystemLibrary.execute_console_command(None,'ShowFlag.Tonemapper 0')
unreal.SystemLibrary.execute_console_command(None,'ShowFlag.EyeAdaptation 0')
signals=actors.spawn_actor_from_class(unreal.HookTableSignals,unreal.Vector(0,0,0))
signals.update_presentation(unreal.Vector(650,-1050,180),unreal.Vector(-820,1050,180),unreal.Vector(620,-800,180),.7)
started=time.monotonic(); requested=False
output=os.path.join(unreal.Paths.project_saved_dir(),'Screenshots','Signals3D_QA.png')
def tick(dt):
    global requested
    elapsed=time.monotonic()-started
    if elapsed>12 and not requested:
        requested=True
        unreal.AutomationLibrary.take_high_res_screenshot(1280,720,output,camera=camera)
        unreal.log('HOC_QA_SCREENSHOT_REQUESTED')
    if (requested and elapsed>22 and os.path.exists(output)) or elapsed>65:
        unreal.unregister_slate_post_tick_callback(handle)
        unreal.SystemLibrary.quit_editor()
handle=unreal.register_slate_post_tick_callback(tick)




