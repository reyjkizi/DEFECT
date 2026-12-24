"""One-time upgrade of the existing capture lab. Do not overwrite unrelated maps."""
import unreal

MAP = "/Game/Defect/Maps/Lvl_CaptureLab"
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if not levels.load_level(MAP):
    raise RuntimeError("Capture lab could not be loaded")
by_label = {actor.get_actor_label(): actor for actor in actors.get_all_level_actors()}
required = {"RearWall", "CaptureTarget_A", "CaptureTarget_B", "CaptureLabStart"}
new_labels = {"RearWallRight", "LabDoor", "ExitFloor", "ExitLeft", "ExitRight", "ExitWall"}
if not required.issubset(by_label) or new_labels.intersection(by_label):
    raise RuntimeError("Unexpected lab layout; refusing to modify the level")

cube = unreal.load_asset("/Engine/BasicShapes/Cube.Cube")
door_class = unreal.load_class(None, "/Script/DEFECT.DefectDoor")
if not cube or not door_class:
    raise RuntimeError("Missing door class or cube")

def spawn(cls, label, pos):
    actor = actors.spawn_actor_from_class(cls, unreal.Vector(*pos), unreal.Rotator())
    if not actor:
        raise RuntimeError("Failed to spawn " + label)
    actor.set_actor_label(label)
    return actor

def block(label, pos, scale):
    actor = spawn(unreal.StaticMeshActor, label, pos)
    actor.static_mesh_component.set_static_mesh(cube)
    actor.set_actor_scale3d(unreal.Vector(*scale))
    return actor

# Keep the existing wall as one half, add its other half and a moving door.
rear = by_label["RearWall"]
rear.set_actor_location(unreal.Vector(710, -350, 150), False, False)
rear.set_actor_scale3d(unreal.Vector(1, 5, 3))
block("RearWallRight", (710, 350, 150), (1, 5, 3))
door = spawn(door_class, "LabDoor", (710, 0, 150))
door.set_editor_property("terminal", by_label["CaptureTarget_B"])
block("ExitFloor", (1050, 0, -50), (5, 4, 1))
block("ExitLeft", (1050, -210, 150), (5, 0.2, 3))
block("ExitRight", (1050, 210, 150), (5, 0.2, 3))
block("ExitWall", (1300, 0, 150), (0.2, 4.4, 3))
by_label["CaptureLabStart"].set_actor_rotation(unreal.Rotator(0, 0, 14), False)
if door.get_editor_property("terminal") != by_label["CaptureTarget_B"]:
    raise RuntimeError("Door link did not persist")
if not levels.save_current_level():
    raise RuntimeError("Lab could not be saved")
unreal.log("DEFECT_DOOR_LAB_UPDATED: terminal links to door; exit room saved")

