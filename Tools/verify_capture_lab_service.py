"""Prove the service passage and gate in a real PIE world without saving mutations."""
import time
import unreal

levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if not levels.load_level("/Game/Defect/Maps/Lvl_CaptureLab"):
    raise RuntimeError("Could not load lab")
target_cls = unreal.load_class(None, "/Script/DEFECT.DefectTarget")
door_cls = unreal.load_class(None, "/Script/DEFECT.DefectDoor")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
levels.editor_request_begin_play()
stage = 0
deadline = time.monotonic() + 15
last = "waiting for PIE"
gate = None
first_gate = None

def finish(ok, message):
    global stage
    if ok:
        unreal.log("DEFECT_SERVICE_PIE_VERIFIED: " + message)
    else:
        unreal.log_error("DEFECT_SERVICE_PIE_FAILED: " + message)
    levels.editor_request_end_play()
    stage = 2

def check(value, message):
    if not value:
        raise RuntimeError(message)

def tick(dt):
    global stage, deadline, last, gate, first_gate
    try:
        if stage == 2:
            if not levels.is_in_play_in_editor():
                unreal.unregister_slate_post_tick_callback(handle)
                unreal.EditorPythonScripting.set_keep_python_script_alive(False)
            return
        world = editor.get_game_world()
        if world and stage == 0:
            pawn = unreal.GameplayStatics.get_player_pawn(world, 0)
            if pawn:
                targets = {a.get_actor_label(): a for a in unreal.GameplayStatics.get_all_actors_of_class(world, target_cls)}
                doors = {a.get_actor_label(): a for a in unreal.GameplayStatics.get_all_actors_of_class(world, door_cls)}
                scout = targets["CaptureScout"]
                panel = targets["ServicePanel"]
                gate = doors["ServiceGate"]
                first_gate = doors["LabDoor"]
                check(not gate.get_editor_property("open"), "second gate should start closed")
                check(not panel.try_capture(), "body capture must fail")
                pawn.set_actor_location(unreal.Vector(-230, -420, 105), False, True)
                pawn.set_actor_location(unreal.Vector(20, -420, 105), True, False)
                check(pawn.get_actor_location().x < -140, f"body got inside channel: {pawn.get_actor_location()}")
                pawn.set_actor_location(unreal.Vector(-500, 0, 105), False, True)
                scout.set_actor_location(unreal.Vector(-260, -420, 42), False, True)
                scout.set_actor_rotation(unreal.Rotator(0,0,0), True)
                check(scout.try_capture(), "scout capture failed")
                check(not scout.try_activate_panel(), "panel must be outside interaction range before entry")
                scout.set_actor_location(unreal.Vector(20, -420, 42), True, False)
                check(abs(scout.get_actor_location().x-20) < 2, f"scout blocked: {scout.get_actor_location()}")
                check(scout.try_activate_panel(), "scout could not activate panel from inside the passage")
                check(panel.get_editor_property("is_captured"), "panel was not activated")
                check(not scout.try_activate_panel(), "panel activated twice")
                unreal.log("DEFECT_SERVICE_PIE_CHANNEL: body blocked, scout drove in and activated actual panel")
                stage = 1
                deadline = time.monotonic() + 6
        elif world and stage == 1:
            last = f"second door z={gate.get_actor_location().z}"
            if gate.get_actor_location().z >= 459:
                check(first_gate.get_actor_location().z < 151, "first gate should stay closed")
                finish(True, "body blocked, scout fits and activates panel, second gate open, first gate unchanged")
                return
    except Exception as exc:
        finish(False, repr(exc))
        return
    if time.monotonic() >= deadline:
        finish(False, last)

handle = unreal.register_slate_post_tick_callback(tick)
