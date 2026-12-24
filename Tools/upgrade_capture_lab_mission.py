"""Place the mission's exit volume and sign, then verify and save navigation."""
import time
import unreal
MAP = "/Game/Defect/Maps/Lvl_CaptureLab"
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if not levels.load_level(MAP):
    raise RuntimeError("Could not load lab")
labels = {a.get_actor_label():a for a in actors.get_all_level_actors()}
required = {"CaptureTarget_B","ServicePanel","InterferenceSwitch","EnergyBarrier","FinalWall"}
if not required.issubset(labels) or {"LabMission","ExitSign"}.intersection(labels):
    raise RuntimeError("Unexpected lab layout")
cls = unreal.load_class(None,"/Script/DEFECT.DefectLabObjective")
if not cls:
    raise RuntimeError("Missing mission class")
mission = actors.spawn_actor_from_class(cls,unreal.Vector(1640,0,105),unreal.Rotator())
mission.set_actor_label("LabMission")
mission.set_editor_property("terminal",labels["CaptureTarget_B"])
mission.set_editor_property("service_panel",labels["ServicePanel"])
if mission.get_editor_property("terminal") != labels["CaptureTarget_B"] or mission.get_editor_property("service_panel") != labels["ServicePanel"]:
    raise RuntimeError("Mission links missing")
sign = actors.spawn_actor_from_class(unreal.TextRenderActor,unreal.Vector(1643,0,235),unreal.Rotator(0,0,180))
sign.set_actor_label("ExitSign")
c = sign.get_component_by_class(unreal.TextRenderComponent)
c.set_text("EXIT")
c.set_world_size(30)
c.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
c.set_text_render_color(unreal.Color(r=70,g=255,b=150,a=255))
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
unreal.SystemLibrary.execute_console_command(world,"RebuildNavigation")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
deadline = time.monotonic()+30
def tick(dt):
    p = unreal.NavigationSystemV1.find_path_to_location_synchronously(world,unreal.Vector(-350,0,40),unreal.Vector(50,0,40))
    if p and p.is_valid() and not p.is_partial() and len(p.path_points)>=3:
        unreal.unregister_slate_post_tick_callback(handle)
        if levels.save_current_level():
            unreal.log("DEFECT_MISSION_LAB_UPDATED: mission linked and saved, pillar route verified")
        else:
            unreal.log_error("DEFECT_MISSION_LAB_FAILED: save failed")
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)
    elif time.monotonic()>=deadline:
        unreal.unregister_slate_post_tick_callback(handle)
        unreal.log_error("DEFECT_MISSION_LAB_FAILED: nav route unavailable")
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)
handle = unreal.register_slate_post_tick_callback(tick)
