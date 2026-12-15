import unreal, time, os
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert levels.load_level('/Game/HookOrCrook/Maps/MainTable')
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
camera=next(a for a in actors.get_all_level_actors() if isinstance(a,unreal.CameraActor))
unreal.SystemLibrary.execute_console_command(None,'ShowFlag.Tonemapper 0')
unreal.SystemLibrary.execute_console_command(None,'ShowFlag.EyeAdaptation 0')
burst=actors.spawn_actor_from_class(unreal.HookRevealBurst,unreal.Vector(-150.3175,-245,222))
burst.set_progress(.45)
started=time.monotonic(); requested=False
output=os.path.join(unreal.Paths.project_saved_dir(),'Screenshots','RevealBurst_QA.png')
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





