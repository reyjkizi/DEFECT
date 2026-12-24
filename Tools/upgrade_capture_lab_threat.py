"""Turn a single existing robot into a clearly identified hostile, preserve navigation."""
import time
import unreal
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if not levels.load_level("/Game/Defect/Maps/Lvl_CaptureLab"):
    raise RuntimeError("Could not load lab")
labels={a.get_actor_label():a for a in actors.get_all_level_actors()}
required={"CaptureTarget_A","CaptureRobot_C","CaptureRobot_D","LabNavigation","LabMission"}
if not required.issubset(labels): raise RuntimeError("Unexpected lab layout")
enemy=labels["CaptureRobot_D"]
enemy.set_editor_property("hostile",True)
if not enemy.get_editor_property("hostile"):raise RuntimeError("Hostile flag not set")
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
unreal.SystemLibrary.execute_console_command(world,"RebuildNavigation")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
deadline=time.monotonic()+30
def tick(dt):
    p=unreal.NavigationSystemV1.find_path_to_location_synchronously(world,unreal.Vector(-350,0,40),unreal.Vector(50,0,40))
    if p and p.is_valid() and not p.is_partial() and len(p.path_points)>=3:
        unreal.unregister_slate_post_tick_callback(handle)
        if levels.save_current_level():unreal.log("DEFECT_THREAT_LAB_UPDATED: one hostile, nav route verified")
        else:unreal.log_error("DEFECT_THREAT_LAB_FAILED: save failed")
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)
    elif time.monotonic()>=deadline:
        unreal.unregister_slate_post_tick_callback(handle)
        unreal.log_error("DEFECT_THREAT_LAB_FAILED: nav route unavailable")
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)
handle=unreal.register_slate_post_tick_callback(tick)
