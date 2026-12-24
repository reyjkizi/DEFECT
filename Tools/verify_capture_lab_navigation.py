"""Verify Unreal NavMesh routes around the gray test pillar, without saving changes."""
import time
import math
import unreal

MAP = "/Game/Defect/Maps/Lvl_CaptureLab"
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if not levels.load_level(MAP):
    raise RuntimeError("Could not load capture lab")
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
if not world:
    raise RuntimeError("No editor world")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
deadline = time.monotonic() + 25
start = unreal.Vector(-350, 0, 40)
end = unreal.Vector(50, 0, 40)
last_error = "navigation not ready"

def stop(success, message):
    unreal.unregister_slate_post_tick_callback(handle)
    if success:
        unreal.log("DEFECT_NAV_ROUTE_VERIFIED: " + message)
    else:
        unreal.log_error("DEFECT_NAV_ROUTE_FAILED: " + message)
    unreal.EditorPythonScripting.set_keep_python_script_alive(False)

def tick(dt):
    global last_error
    try:
        path = unreal.NavigationSystemV1.find_path_to_location_synchronously(world, start, end)
        if path and path.is_valid() and not path.is_partial():
            points = list(path.path_points)
            length = sum(math.hypot(p.x-q.x, p.y-q.y) for p, q in zip(points, points[1:]))
            if len(points) >= 3 and length > 420:
                stop(True, f"{len(points)} waypoints, {length:.1f} cm vs 400 cm straight line")
                return
            last_error = f"route has {len(points)} points, length {length:.1f}"
        else:
            last_error = "no complete path yet"
    except Exception as exc:
        last_error = repr(exc)
    if time.monotonic() >= deadline:
        stop(False, last_error)

handle = unreal.register_slate_post_tick_callback(tick)
