"""Add a scout-only service passage and a second gate to the existing lab."""
import time
import unreal

MAP = "/Game/Defect/Maps/Lvl_CaptureLab"
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if not levels.load_level(MAP):
    raise RuntimeError("Capture lab could not be loaded")
by_label = {a.get_actor_label(): a for a in actors.get_all_level_actors()}
required = {"CaptureScout", "LabDoor", "ExitWall", "LabNavigation"}
new = {"ServicePanel", "ServiceRoof", "ServiceSideA", "ServiceSideB", "ServiceBack",
       "ServiceSign", "ServiceGate", "ExitWallRight", "FinalFloor", "FinalLeft", "FinalRight", "FinalWall", "GateSign"}
if not required.issubset(by_label) or new.intersection(by_label):
    raise RuntimeError("Unexpected lab layout")
cube = unreal.load_asset("/Engine/BasicShapes/Cube.Cube")
target_class = unreal.load_class(None, "/Script/DEFECT.DefectTarget")
door_class = unreal.load_class(None, "/Script/DEFECT.DefectDoor")
if not cube or not target_class or not door_class:
    raise RuntimeError("Missing required assets")

def spawn(cls, label, pos, rotation=None):
    obj = actors.spawn_actor_from_class(cls, unreal.Vector(*pos), rotation or unreal.Rotator())
    if not obj:
        raise RuntimeError("Could not spawn " + label)
    obj.set_actor_label(label)
    return obj

def block(label, pos, scale):
    obj = spawn(unreal.StaticMeshActor, label, pos)
    obj.static_mesh_component.set_static_mesh(cube)
    obj.static_mesh_component.set_editor_property("mobility", unreal.ComponentMobility.STATIC)
    obj.set_actor_scale3d(unreal.Vector(*scale))
    return obj

def sign(label, pos, caption):
    obj = spawn(unreal.TextRenderActor, label, pos, unreal.Rotator(0, 0, 180))
    component = obj.get_component_by_class(unreal.TextRenderComponent)
    component.set_text(caption)
    component.set_world_size(20)
    component.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
    component.set_text_render_color(unreal.Color(r=255, g=188, b=52, a=255))
    return obj

# 110 cm clear height, 180 cm clear width: the 82 cm scout fits, the body cannot.
block("ServiceRoof", (40, -420, 205), (3.6, 2.2, 1.9))
block("ServiceSideA", (40, -520, 150), (3.6, 0.2, 3.0))
block("ServiceSideB", (40, -320, 150), (3.6, 0.2, 3.0))
block("ServiceBack", (230, -420, 150), (0.2, 2.2, 3.0))
panel = spawn(target_class, "ServicePanel", (199, -420, 75))
panel.set_actor_scale3d(unreal.Vector(0.2, 0.75, 0.7))
panel.set_editor_property("scout_only", True)
sign("ServiceSign", (-155, -420, 190), "SCOUT ACCESS")

# Replace only the old end wall with a second linked gate.
wall = by_label["ExitWall"]
wall.set_actor_location(unreal.Vector(1300, -160, 150), False, False)
wall.set_actor_scale3d(unreal.Vector(0.2, 1.2, 3.0))
block("ExitWallRight", (1300, 160, 150), (0.2, 1.2, 3.0))
gate = spawn(door_class, "ServiceGate", (1300, 0, 150))
gate.set_editor_property("terminal", panel)
sign("GateSign", (1239, 0, 270), "SERVICE GATE")
block("FinalFloor", (1500, 0, -50), (4, 4, 1))
block("FinalLeft", (1500, -210, 150), (4, 0.2, 3))
block("FinalRight", (1500, 210, 150), (4, 0.2, 3))
block("FinalWall", (1700, 0, 150), (0.2, 4.4, 3))

volume = by_label["LabNavigation"]
_, extent = volume.get_actor_bounds(False)
scale = volume.get_actor_scale3d()
volume.set_actor_location(unreal.Vector(400, 0, 150), False, False)
volume.set_actor_scale3d(unreal.Vector(scale.x * 1375 / extent.x, scale.y, scale.z))
if gate.get_editor_property("terminal") != panel or not panel.get_editor_property("scout_only"):
    raise RuntimeError("Service gate link not set")
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
unreal.SystemLibrary.execute_console_command(world, "RebuildNavigation")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
deadline = time.monotonic() + 30

def tick(dt):
    path = unreal.NavigationSystemV1.find_path_to_location_synchronously(
        world, unreal.Vector(-350,0,40), unreal.Vector(50,0,40))
    if path and path.is_valid() and not path.is_partial() and len(path.path_points) >= 3:
        unreal.unregister_slate_post_tick_callback(handle)
        if levels.save_current_level():
            unreal.log("DEFECT_SERVICE_LAB_UPDATED: scout channel, panel and second gate saved; pillar route ready")
        else:
            unreal.log_error("DEFECT_SERVICE_LAB_FAILED: save failed")
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)
    elif time.monotonic() >= deadline:
        unreal.unregister_slate_post_tick_callback(handle)
        unreal.log_error("DEFECT_SERVICE_LAB_FAILED: no pillar route; map not saved")
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)

handle = unreal.register_slate_post_tick_callback(tick)
