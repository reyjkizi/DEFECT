"""Rebuild saved Sector01 nav data, verify three playable route segments, save only on success."""
import unreal
import time
MAP="/Game/Defect/Maps/Lvl_Sector01"
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if not levels.load_level(MAP):raise RuntimeError("Cannot load saved sector")
labels={a.get_actor_label():a for a in actors.get_all_level_actors()}
if not {"SectorNavigation","SectorObjective","SectorTerminal","SecurityGate","MaintenanceGate"}.issubset(labels):
    raise RuntimeError("Sector geometry missing")
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
unreal.log("DEFECT_SECTOR_NAV bounds "+str(labels["SectorNavigation"].get_actor_bounds(False)))
unreal.log("DEFECT_SECTOR_NAV data "+str([a.get_name() for a in actors.get_all_level_actors() if "RecastNavMesh" in a.get_class().get_name()]))
unreal.SystemLibrary.execute_console_command(world,"RebuildNavigation")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
deadline=time.monotonic()+45
def path(a,b):
    p=unreal.NavigationSystemV1.find_path_to_location_synchronously(world,unreal.Vector(*a),unreal.Vector(*b))
    return bool(p and p.is_valid() and not p.is_partial())
def tick(dt):
    security=path((-1450,0,40),(780,250,40))
    maintenance=path((1050,0,40),(1950,0,40))
    bend=path((2220,0,40),(3650,700,40))
    closed=not path((820,0,40),(1050,0,40))
    has_checkpoint="CheckpointGate" in labels
    supply=not has_checkpoint or path((-500,-350,40),(-500,-1050,40))
    checkpoint=not has_checkpoint or path((4400,700,40),(5530,430,40))
    exit_clear=not has_checkpoint or path((5910,700,40),(6100,700,40))
    checkpoint_closed=not has_checkpoint or not path((5700,700,40),(6100,700,40))
    if security and maintenance and bend and closed and supply and checkpoint and exit_clear and checkpoint_closed:
        unreal.unregister_slate_post_tick_callback(handle)
        if levels.save_current_level():
            unreal.log("DEFECT_SECTOR_CREATED: security/terminal, maintenance, bend, supply and checkpoint routes verified; both closed gates block nav")
        else:unreal.log_error("DEFECT_SECTOR_FAILED: save failed")
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)
    elif time.monotonic()>=deadline:
        unreal.unregister_slate_post_tick_callback(handle)
        unreal.log_error(f"DEFECT_SECTOR_FAILED: routes security={security} maintenance={maintenance} bend={bend} closed={closed} supply={supply} checkpoint={checkpoint} exit={exit_clear} checkpoint_closed={checkpoint_closed}")
        unreal.log("DEFECT_SECTOR_NAV data "+str([a.get_name() for a in actors.get_all_level_actors() if "RecastNavMesh" in a.get_class().get_name()]))
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)
handle=unreal.register_slate_post_tick_callback(tick)
