"""Rebuild and verify both branches of the saved power sector."""
import time,unreal
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if not levels.load_level("/Game/Defect/Maps/Lvl_Sector02_Power"):raise RuntimeError("Power sector missing")
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
labels={a.get_actor_label():a for a in actors.get_all_level_actors()}
if not {"PowerNavigation","PowerGate","SectorPowerGrid","PowerObjective","HubEnergyCell"}.issubset(labels):
    raise RuntimeError("Power sector geometry incomplete")
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
unreal.SystemLibrary.execute_console_command(world,"RebuildNavigation")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
deadline=time.monotonic()+35
def route(a,b):
    p=unreal.NavigationSystemV1.find_path_to_location_synchronously(world,unreal.Vector(*a),unreal.Vector(*b))
    return bool(p and p.is_valid() and not p.is_partial())
def tick(dt):
    a=route((-1100,0,40),(300,-800,40))
    b=route((-1100,0,40),(-400,800,40))
    closed=not route((500,0,40),(800,0,40))
    if a and b and closed:
        unreal.unregister_slate_post_tick_callback(handle)
        if levels.save_current_level():unreal.log("DEFECT_POWER_NAV_VERIFIED: both branches, gate closed")
        else:unreal.log_error("DEFECT_POWER_NAV_FAILED: save")
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)
    elif time.monotonic()>=deadline:
        unreal.unregister_slate_post_tick_callback(handle)
        unreal.log_error(f"DEFECT_POWER_NAV_FAILED: A={a} B={b} closed={closed}")
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)
handle=unreal.register_slate_post_tick_callback(tick)
