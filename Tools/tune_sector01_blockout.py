"""Adjust new sector clearance and calibrated lights after the first test; no CaptureLab edits."""
import time
import unreal
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if not levels.load_level("/Game/Defect/Maps/Lvl_Sector01"):raise RuntimeError("Cannot load sector")
labels={a.get_actor_label():a for a in actors.get_all_level_actors()}
cover=labels["Security_CoverC"]
cover.set_actor_location(unreal.Vector(500,-30,100),False,True)
values={"EntryLight":1200,"SecurityLightA":2600,"SecurityLightB":2600,
        "MaintenanceLightA":2400,"MaintenanceLightB":2400,"TunnelLight":180,
        "ConnectorLight":1400,"TurnLight":1600,"PowerLight":1800,"ExitLight":2000}
for label,value in values.items():
    c=labels[label].get_component_by_class(unreal.PointLightComponent)
    unreal.log(f"DEFECT_SECTOR_LIGHT_OLD {label} {c.get_editor_property('intensity_units')} {c.get_editor_property('intensity')}")
    c.set_editor_property("intensity_units",unreal.LightUnits.LUMENS)
    c.set_editor_property("intensity",float(value))
    c.set_editor_property("cast_shadows",True)
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
unreal.SystemLibrary.execute_console_command(world,"RebuildNavigation")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
deadline=time.monotonic()+35
def tick(dt):
    p=unreal.NavigationSystemV1.find_path_to_location_synchronously(world,unreal.Vector(-1450,0,40),unreal.Vector(700,-350,40))
    if p and p.is_valid() and not p.is_partial():
        unreal.unregister_slate_post_tick_callback(handle)
        if levels.save_current_level():unreal.log("DEFECT_SECTOR_TUNED: cover clearance and calibrated lights saved")
        else:unreal.log_error("DEFECT_SECTOR_FAILED: tuning save failed")
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)
    elif time.monotonic()>=deadline:
        unreal.unregister_slate_post_tick_callback(handle)
        unreal.log_error("DEFECT_SECTOR_FAILED: tuned route unavailable")
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)
handle=unreal.register_slate_post_tick_callback(tick)
