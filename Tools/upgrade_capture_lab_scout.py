"""Add a separate non-combat scout to the capture lab."""
import unreal

MAP = "/Game/Defect/Maps/Lvl_CaptureLab"
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if not levels.load_level(MAP):
    raise RuntimeError("Capture lab could not be loaded")
labels = {a.get_actor_label() for a in actors.get_all_level_actors()}
if not {"NavigationPillar", "LabNavigation", "CaptureRobot_C", "LabDoor"}.issubset(labels):
    raise RuntimeError("Unexpected lab layout")
if "CaptureScout" in labels:
    raise RuntimeError("Scout already present")
scout_class = unreal.load_class(None, "/Script/DEFECT.DefectScout")
if not scout_class:
    raise RuntimeError("Scout class missing")
scout = actors.spawn_actor_from_class(scout_class, unreal.Vector(-260, -160, 42), unreal.Rotator())
if not scout:
    raise RuntimeError("Scout could not be spawned")
scout.set_actor_label("CaptureScout")
if not levels.save_current_level():
    raise RuntimeError("Lab could not be saved")
unreal.log("DEFECT_SCOUT_LAB_UPDATED: CaptureScout saved")
