"""Add the ally relay alternative to the first gate and verify navigation."""
import time
import unreal
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if not levels.load_level("/Game/Defect/Maps/Lvl_CaptureLab"):
    raise RuntimeError("Could not load lab")
labels={a.get_actor_label():a for a in actors.get_all_level_actors()}
required={"LabDoor","LabMission","LabNavigation","CaptureTarget_B"}
if not required.issubset(labels) or {"AllyRelay","AllyRelaySign"}.intersection(labels):
    raise RuntimeError("Unexpected lab layout")
cls=unreal.load_class(None,"/Script/DEFECT.DefectAllyRelay")
if not cls:raise RuntimeError("Missing relay class")
relay=actors.spawn_actor_from_class(cls,unreal.Vector(530,-235,6),unreal.Rotator())
relay.set_actor_label("AllyRelay")
relay.set_editor_property("door",labels["LabDoor"])
labels["LabMission"].set_editor_property("first_gate",labels["LabDoor"])
if relay.get_editor_property("door") != labels["LabDoor"] or labels["LabMission"].get_editor_property("first_gate") != labels["LabDoor"]:
    raise RuntimeError("Missing relay or mission link")
sign=actors.spawn_actor_from_class(unreal.TextRenderActor,unreal.Vector(585,-235,170),unreal.Rotator(0,0,180))
sign.set_actor_label("AllyRelaySign")
c=sign.get_component_by_class(unreal.TextRenderComponent)
c.set_text("ALLY RELAY")
c.set_world_size(20)
c.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
c.set_text_render_color(unreal.Color(r=60,g=235,b=255,a=255))
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
unreal.SystemLibrary.execute_console_command(world,"RebuildNavigation")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
deadline=time.monotonic()+30
def path(a,b):
    p=unreal.NavigationSystemV1.find_path_to_location_synchronously(world,unreal.Vector(*a),unreal.Vector(*b))
    return p if p and p.is_valid() and not p.is_partial() else None
def tick(dt):
    route=path((-350,0,40),(50,0,40))
    pad=path((-300,-150,40),(530,-235,40))
    if route and len(route.path_points)>=3 and pad:
        unreal.unregister_slate_post_tick_callback(handle)
        if levels.save_current_level():unreal.log("DEFECT_ALLY_RELAY_LAB_UPDATED: relay and first gate linked; two routes verified")
        else:unreal.log_error("DEFECT_ALLY_RELAY_LAB_FAILED: save failed")
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)
    elif time.monotonic()>=deadline:
        unreal.unregister_slate_post_tick_callback(handle)
        unreal.log_error("DEFECT_ALLY_RELAY_LAB_FAILED: nav route unavailable")
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)
handle=unreal.register_slate_post_tick_callback(tick)
