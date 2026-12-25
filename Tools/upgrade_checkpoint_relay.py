"""Make the checkpoint relay the sole control, and teach F/E at both plates."""
import unreal
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if not levels.load_level("/Game/Defect/Maps/Lvl_Sector01"):raise RuntimeError("Map load failed")
labels={a.get_actor_label():a for a in actors.get_all_level_actors()}
required={"CheckpointTerminal","CheckpointTerminalSign","CheckpointGate","CheckpointRelay","CheckpointRelaySign","RelaySign"}
if not required.issubset(labels):raise RuntimeError("Unexpected checkpoint state; do not edit")
gate=labels["CheckpointGate"];terminal=labels["CheckpointTerminal"]
if gate.get_editor_property("terminal")!=terminal or labels["CheckpointRelay"].get_editor_property("door")!=gate:
    raise RuntimeError("Unexpected gate link")
gate.set_editor_property("terminal",None)
for name in ("CheckpointTerminal","CheckpointTerminalSign"):
    if not actors.destroy_actor(labels[name]):raise RuntimeError("Could not remove "+name)
for name in ("RelaySign","CheckpointRelaySign"):
    labels[name].get_component_by_class(unreal.TextRenderComponent).set_text("F ALLY / E OVERRIDE")
labels["CheckpointGateSign"].get_component_by_class(unreal.TextRenderComponent).set_text("TRANSFER GATE / RELAY")
remaining={a.get_actor_label() for a in actors.get_all_level_actors()}
if "CheckpointTerminal" in remaining or gate.get_editor_property("terminal") is not None:raise RuntimeError("Duplicate terminal remains")
if not levels.save_current_level():raise RuntimeError("Map save failed")
unreal.log("DEFECT_CHECKPOINT_RELAY_SAVED: checkpoint sole relay, F/E signage.")