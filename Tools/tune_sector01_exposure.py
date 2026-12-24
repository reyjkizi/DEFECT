"""Neutralize overly bright auto-exposure in the indoor blockout (visual-only)."""
import unreal
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if not levels.load_level("/Game/Defect/Maps/Lvl_Sector01"):raise RuntimeError("Cannot load sector")
existing=[a for a in actors.get_all_level_actors() if a.get_actor_label()=="SectorExposure"]
pp=existing[0] if existing else actors.spawn_actor_from_class(unreal.PostProcessVolume,unreal.Vector(1500,0,150),unreal.Rotator())
pp.set_actor_label("SectorExposure")
pp.set_editor_property("unbound",True)
settings=pp.get_editor_property("settings")
settings.set_editor_property("override_auto_exposure_bias",True)
settings.set_editor_property("auto_exposure_bias",-1.0)
pp.set_editor_property("settings",settings)
if abs(pp.get_editor_property("settings").get_editor_property("auto_exposure_bias")+1.0)>0.01:
    raise RuntimeError("Exposure settings not applied")
import time
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
unreal.SystemLibrary.execute_console_command(world,"RebuildNavigation")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
deadline=time.monotonic()+30
def tick(dt):
    path=unreal.NavigationSystemV1.find_path_to_location_synchronously(world,unreal.Vector(-1450,0,40),unreal.Vector(700,-350,40))
    if path and path.is_valid() and not path.is_partial():
        unreal.unregister_slate_post_tick_callback(handle)
        if levels.save_current_level():unreal.log("DEFECT_SECTOR_EXPOSURE_TUNED")
        else:unreal.log_error("DEFECT_SECTOR_EXPOSURE_FAILED: save")
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)
    elif time.monotonic()>=deadline:
        unreal.unregister_slate_post_tick_callback(handle)
        unreal.log_error("DEFECT_SECTOR_EXPOSURE_FAILED: route unavailable")
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)
handle=unreal.register_slate_post_tick_callback(tick)
