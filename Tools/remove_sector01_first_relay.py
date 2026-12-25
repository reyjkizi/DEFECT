"""Remove the redundant first-sector plate; first terminal and checkpoint relay are separate tasks."""
import unreal
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if not levels.load_level("/Game/Defect/Maps/Lvl_Sector01"):raise RuntimeError("Load failed")
labels={a.get_actor_label():a for a in actors.get_all_level_actors()}
required={"SectorRelay","RelaySign","SectorTerminal","SecurityGate","CheckpointRelay","CheckpointGate","SectorObjective","GateSign"}
if not required.issubset(labels):raise RuntimeError("Unexpected map; refusing edit")
if labels["SectorRelay"].get_editor_property("door")!=labels["SecurityGate"] or labels["SecurityGate"].get_editor_property("terminal")!=labels["SectorTerminal"]:
    raise RuntimeError("Unexpected first gate links")
if labels["CheckpointGate"].get_editor_property("terminal") is not None or labels["CheckpointRelay"].get_editor_property("door")!=labels["CheckpointGate"]:
    raise RuntimeError("Unexpected checkpoint links")
for name in ("SectorRelay","RelaySign"):
    if not actors.destroy_actor(labels[name]):raise RuntimeError("Remove failed: "+name)
labels["GateSign"].get_component_by_class(unreal.TextRenderComponent).set_text("SECURITY GATE / TERMINAL")
labels["SectorObjective"].set_editor_property("first_gate_hint","Capture the security terminal (E)")
if not levels.save_current_level():raise RuntimeError("Map save failed")
unreal.log("DEFECT_DISTINCT_GATES_SAVED: first terminal only, checkpoint relay only, objective hint")