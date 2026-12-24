"""Create the small, isolated capture test level once; leave existing levels intact."""
import unreal

MAP = "/Game/Defect/Maps/Lvl_CaptureLab"
unreal.EditorAssetLibrary.make_directory("/Game/Defect/Maps")
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

if unreal.EditorAssetLibrary.does_asset_exist(MAP):
    if not levels.load_level(MAP):
        raise RuntimeError("Could not open capture lab")
    if actors.get_all_level_actors():
        raise RuntimeError("Capture lab is not empty; refusing to overwrite it.")
else:
    if not levels.new_level(MAP):
        raise RuntimeError("Could not create capture lab")
unreal.log("DEFECT_LAB_EMPTY_READY")

cube = unreal.load_asset("/Engine/BasicShapes/Cube.Cube")
target_class = unreal.load_class(None, "/Script/DEFECT.DefectTarget")
if not cube or not target_class:
    raise RuntimeError("Missing test cube or DefectTarget class")

def spawn(cls, label, pos, rot=(0, 0, 0)):
    unreal.log("Spawning " + label)
    actor = actors.spawn_actor_from_class(cls, unreal.Vector(*pos), unreal.Rotator(*rot))
    if not actor:
        raise RuntimeError("Failed to spawn " + label)
    actor.set_actor_label(label)
    return actor

def block(label, pos, scale):
    actor = spawn(unreal.StaticMeshActor, label, pos)
    actor.static_mesh_component.set_static_mesh(cube)
    actor.set_actor_scale3d(unreal.Vector(*scale))
    return actor

block("LabFloor", (0, 0, -50), (16, 12, 1))
block("RearWall", (710, 0, 150), (1, 12, 3))
block("LeftWall", (0, -610, 150), (16, 1, 3))
block("RightWall", (0, 610, 150), (16, 1, 3))
spawn(unreal.PlayerStart, "CaptureLabStart", (-500, 0, 105), (0, 0, -14))
protected_target = spawn(target_class, "CaptureTarget_A", (120, -150, 90))
protected_target.set_editor_property("requires_weakening", True)
spawn(target_class, "CaptureTarget_B", (120, 150, 90))
sun = spawn(unreal.DirectionalLight, "LabSun", (0, 0, 500), (-35, -45, 0))
sun.get_component_by_class(unreal.DirectionalLightComponent).set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
spawn(unreal.SkyAtmosphere, "LabSky", (0, 0, 0))
spawn(unreal.SkyLight, "LabAmbient", (0, 0, 400))
if not levels.save_current_level():
    raise RuntimeError("Could not save capture lab")
unreal.log("DEFECT_CAPTURE_LAB_CREATED")

