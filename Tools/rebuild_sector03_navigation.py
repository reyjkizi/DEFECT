"""Build core navigation and assert both bays/exit remain sealed."""
import time,unreal
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if not levels.load_level("/Game/Defect/Maps/Lvl_Sector03_Core"):raise RuntimeError("Core sector missing")
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
unreal.SystemLibrary.execute_console_command(world,"RebuildNavigation")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
deadline=time.monotonic()+35
def route(a,b):
    p=unreal.NavigationSystemV1.find_path_to_location_synchronously(world,unreal.Vector(*a),unreal.Vector(*b))
    return bool(p and p.is_valid() and not p.is_partial())
def tick(dt):
    entry=route((-1000,0,40),(-450,350,40))
    arena=route((-450,350,40),(800,350,40))
    north=not route((-50,-500,40),(-50,-850,40))
    south=not route((-50,500,40),(-50,850,40))
    exit_closed=not route((800,0,40),(1300,0,40))
    if entry and arena and north and south and exit_closed:
        unreal.unregister_slate_post_tick_callback(handle)
        if levels.save_current_level():unreal.log("DEFECT_CORE_NAV_VERIFIED: entry + arena reachable, both bays and exit sealed")
        else:unreal.log_error("DEFECT_CORE_NAV_FAILED: save")
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)
    elif time.monotonic()>=deadline:
        unreal.unregister_slate_post_tick_callback(handle)
        unreal.log_error(f"DEFECT_CORE_NAV_FAILED: {entry=} {arena=} {north=} {south=} {exit_closed=}")
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)
handle=unreal.register_slate_post_tick_callback(tick)
