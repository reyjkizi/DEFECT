"""Replace only the left placeholder in the existing test lab with a robot."""
import unreal

MAP = "/Game/Defect/Maps/Lvl_CaptureLab"
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if not levels.load_level(MAP):
    raise RuntimeError("Capture lab could not be loaded")
by_label = {actor.get_actor_label(): actor for actor in actors.get_all_level_actors()}
if not {"CaptureTarget_A", "CaptureTarget_B", "LabDoor", "CaptureLabStart"}.issubset(by_label):
    raise RuntimeError("Unexpected lab layout")
old = by_label["CaptureTarget_A"]
if old.get_class().get_name() != "DefectTarget":
    raise RuntimeError("Left target is not the original placeholder")
door = by_label["LabDoor"]
if door.get_editor_property("terminal") != by_label["CaptureTarget_B"]:
    raise RuntimeError("Door link has changed")
robot_class = unreal.load_class(None, "/Script/DEFECT.DefectRobot")
if not robot_class:
    raise RuntimeError("Robot class missing")
pos = old.get_actor_location()
rotation = old.get_actor_rotation()
robot = actors.spawn_actor_from_class(robot_class, unreal.Vector(pos.x + 250, pos.y, pos.z + 10), rotation)
if not robot or not robot.get_editor_property("requires_weakening"):
    raise RuntimeError("Robot spawn or protection failed")
if not actors.destroy_actor(old):
    raise RuntimeError("Could not replace the placeholder")
robot.set_actor_label("CaptureTarget_A")
robot.set_actor_location(unreal.Vector(pos.x, pos.y, pos.z + 10), False, False)
by_label["CaptureLabStart"].set_actor_rotation(unreal.Rotator(0, 0, -14), False)
if not levels.save_current_level():
    raise RuntimeError("Lab could not be saved")
unreal.log("DEFECT_ROBOT_LAB_UPDATED: left robot and right terminal; door link preserved")

