"""Add a navigation volume and a blocker to the existing capture lab."""
import unreal

MAP = "/Game/Defect/Maps/Lvl_CaptureLab"
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if not levels.load_level(MAP):
    raise RuntimeError("Capture lab could not be loaded")
by_label = {actor.get_actor_label(): actor for actor in actors.get_all_level_actors()}
if not {"CaptureTarget_A", "CaptureTarget_B", "CaptureRobot_C", "CaptureRobot_D", "LabDoor"}.issubset(by_label):
    raise RuntimeError("Unexpected lab layout")
if "LabNavigation" in by_label or "NavigationPillar" in by_label:
    raise RuntimeError("Navigation actors already present")
cube = unreal.load_asset("/Engine/BasicShapes/Cube.Cube")
if not cube:
    raise RuntimeError("Cube mesh missing")
volume = actors.spawn_actor_from_class(unreal.NavMeshBoundsVolume, unreal.Vector(250, 0, 150), unreal.Rotator())
if not volume:
    raise RuntimeError("Could not spawn navigation volume")
volume.set_actor_label("LabNavigation")
origin, extent = volume.get_actor_bounds(False)
if min(extent.x, extent.y, extent.z) <= 1:
    raise RuntimeError("Navigation volume has no brush extent: " + str(extent))
scale = volume.get_actor_scale3d()
volume.set_actor_scale3d(unreal.Vector(scale.x * 1100 / extent.x, scale.y * 700 / extent.y, scale.z * 300 / extent.z))
pillar = actors.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(-150, 0, 125), unreal.Rotator())
if not pillar:
    raise RuntimeError("Could not spawn test pillar")
pillar.set_actor_label("NavigationPillar")
pillar.static_mesh_component.set_static_mesh(cube)
pillar.static_mesh_component.set_editor_property("mobility", unreal.ComponentMobility.STATIC)
pillar.set_actor_scale3d(unreal.Vector(1.2, 1.2, 2.5))
_, bounds = volume.get_actor_bounds(False)
if bounds.x < 1000 or bounds.y < 600 or bounds.z < 250:
    raise RuntimeError("Navigation volume too small: " + str(bounds))
if not levels.save_current_level():
    raise RuntimeError("Lab could not be saved")
unreal.log("DEFECT_NAV_LAB_UPDATED: bounds " + str(bounds) + "; test pillar saved")
