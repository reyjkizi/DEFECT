"""Add two robots to the capture lab for testing the ally limit."""
import unreal

MAP = "/Game/Defect/Maps/Lvl_CaptureLab"
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if not levels.load_level(MAP):
    raise RuntimeError("Capture lab could not be loaded")
by_label = {actor.get_actor_label(): actor for actor in actors.get_all_level_actors()}
if not {"CaptureTarget_A", "CaptureTarget_B", "LabDoor"}.issubset(by_label):
    raise RuntimeError("Unexpected lab layout")
robot_class = unreal.load_class(None, "/Script/DEFECT.DefectRobot")
if not robot_class or by_label["CaptureTarget_A"].get_class() != robot_class:
    raise RuntimeError("Original robot missing")
if "CaptureRobot_C" in by_label or "CaptureRobot_D" in by_label:
    raise RuntimeError("Extra robots already present; refusing duplicate spawn")
if by_label["LabDoor"].get_editor_property("terminal") != by_label["CaptureTarget_B"]:
    raise RuntimeError("Unexpected door link")
for label, pos in (("CaptureRobot_C", (320, -420, 100)), ("CaptureRobot_D", (320, 420, 100))):
    robot = actors.spawn_actor_from_class(robot_class, unreal.Vector(*pos), unreal.Rotator())
    if not robot or not robot.get_editor_property("requires_weakening"):
        raise RuntimeError("Robot spawn failed: " + label)
    robot.set_actor_label(label)
if not levels.save_current_level():
    raise RuntimeError("Lab could not be saved")
unreal.log("DEFECT_ALLY_LIMIT_LAB_UPDATED: three robots and linked terminal")

