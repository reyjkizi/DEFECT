"""Add a timed field and a switch reachable from either side of the field."""
import time
import unreal
MAP = "/Game/Defect/Maps/Lvl_CaptureLab"
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if not levels.load_level(MAP):
    raise RuntimeError("Could not load lab")
labels = {a.get_actor_label() for a in actors.get_all_level_actors()}
required = {"ServiceGate", "FinalFloor", "FinalWall", "FinalLeft", "FinalRight", "LabNavigation"}
new = {"EnergyBarrier", "EnergyBarrierPost", "InterferenceSwitch", "FieldSign", "FieldReturnSign"}
if not required.issubset(labels) or new.intersection(labels):
    raise RuntimeError("Unexpected lab layout")
cube = unreal.load_asset("/Engine/BasicShapes/Cube.Cube")
material = unreal.load_asset("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")
switch_class = unreal.load_class(None, "/Script/DEFECT.DefectTimedSwitch")
if not cube or not material or not switch_class:
    raise RuntimeError("Missing required assets")

def spawn(cls, label, pos, rotation=None):
    a = actors.spawn_actor_from_class(cls, unreal.Vector(*pos), rotation or unreal.Rotator())
    if not a:
        raise RuntimeError("Could not spawn " + label)
    a.set_actor_label(label)
    return a

def block(label, pos, scale, movable=False):
    a = spawn(unreal.StaticMeshActor, label, pos)
    mesh = a.static_mesh_component
    mesh.set_static_mesh(cube)
    mesh.set_material(0, material)
    mesh.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE if movable else unreal.ComponentMobility.STATIC)
    a.set_actor_scale3d(unreal.Vector(*scale))
    if movable:
        mesh.set_collision_profile_name("BlockAllDynamic")
    return a

def sign(label, pos, yaw, caption):
    a = spawn(unreal.TextRenderActor, label, pos, unreal.Rotator(0,0,yaw))
    c = a.get_component_by_class(unreal.TextRenderComponent)
    c.set_text(caption)
    c.set_world_size(18)
    c.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
    c.set_text_render_color(unreal.Color(r=255,g=188,b=52,a=255))

field = block("EnergyBarrier", (1550,0,150), (.16,3.2,3), True)
block("EnergyBarrierPost", (1550,-180,150), (1,.4,3))
switch = spawn(switch_class, "InterferenceSwitch", (1550,180,150))
switch.set_actor_scale3d(unreal.Vector(1,.4,3))
switch.set_editor_property("barrier", field)
sign("FieldSign", (1493,0,280), 180, "TEMPORARY FIELD")
sign("FieldReturnSign", (1607,0,280), 0, "TEMPORARY FIELD")
if switch.get_editor_property("barrier") != field:
    raise RuntimeError("Barrier link missing")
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
            unreal.log("DEFECT_FIELD_LAB_UPDATED: timed field saved, pillar route verified")
        else:
            unreal.log_error("DEFECT_FIELD_LAB_FAILED: save failed")
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)
    elif time.monotonic() >= deadline:
        unreal.unregister_slate_post_tick_callback(handle)
        unreal.log_error("DEFECT_FIELD_LAB_FAILED: nav route unavailable")
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)

handle = unreal.register_slate_post_tick_callback(tick)
