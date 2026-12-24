"""Rebuild the lab navigation data after adding actors, then save the map once verified."""
import unreal
import time
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if not levels.load_level("/Game/Defect/Maps/Lvl_CaptureLab"):
    raise RuntimeError("Could not load lab")
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
unreal.SystemLibrary.execute_console_command(world, "RebuildNavigation")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
deadline = time.monotonic() + 30

def tick(dt):
    p = unreal.NavigationSystemV1.find_path_to_location_synchronously(
        world, unreal.Vector(-350, 0, 40), unreal.Vector(50, 0, 40))
    if p and p.is_valid() and not p.is_partial() and len(p.path_points) >= 3:
        unreal.unregister_slate_post_tick_callback(handle)
        if levels.save_current_level():
            unreal.log("DEFECT_NAV_REBUILT_SAVED: path around pillar verified")
        else:
            unreal.log_error("DEFECT_NAV_REBUILD_FAILED: save failed")
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)
    elif time.monotonic() >= deadline:
        unreal.unregister_slate_post_tick_callback(handle)
        unreal.log_error("DEFECT_NAV_REBUILD_FAILED: no complete pillar route")
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)

handle = unreal.register_slate_post_tick_callback(tick)
