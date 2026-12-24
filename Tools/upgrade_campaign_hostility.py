"""Make every normal robot hostile in the two playable campaign maps; leave CaptureLab unchanged."""
import unreal
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
robot_cls=unreal.load_class(None,"/Script/DEFECT.DefectRobot")
for map_name,expected in (("Lvl_Sector01",6),("Lvl_Sector02_Power",2)):
    if not levels.load_level("/Game/Defect/Maps/"+map_name):raise RuntimeError("Could not load "+map_name)
    robots=[a for a in actors.get_all_level_actors() if a.get_class()==robot_cls]
    # The placed robots use the native class; scout is a different actor type.
    if len(robots)!=expected:raise RuntimeError("Unexpected robot count "+str(len(robots)))
    for robot in robots:
        robot.set_editor_property("hostile",True)
    if not all(r.get_editor_property("hostile") for r in robots):raise RuntimeError("Hostility flag did not persist")
    if not levels.save_current_level():raise RuntimeError("Could not save "+map_name)
    unreal.log(f"DEFECT_CAMPAIGN_HOSTILITY_SAVED: {map_name} {len(robots)} robots hostile")