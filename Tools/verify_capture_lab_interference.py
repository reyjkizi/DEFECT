"""Verify the timed field on the real map in PIE; do not save runtime test changes."""
import time
import unreal

levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if not levels.load_level("/Game/Defect/Maps/Lvl_CaptureLab"):
    raise RuntimeError("Could not load lab")
switch_class = unreal.load_class(None, "/Script/DEFECT.DefectTimedSwitch")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
levels.editor_request_begin_play()
stage = 0
deadline = time.monotonic() + 20
last = "waiting for PIE"
switch = None
barrier = None
pawn = None
nav_open = False

def check(value, message):
    if not value:
        raise RuntimeError(message)

def route(world, a, b):
    p = unreal.NavigationSystemV1.find_path_to_location_synchronously(world, unreal.Vector(*a), unreal.Vector(*b))
    return bool(p and p.is_valid() and not p.is_partial())

def finish(ok, message):
    global stage
    if ok:
        unreal.log("DEFECT_FIELD_PIE_VERIFIED: " + message)
    else:
        unreal.log_error("DEFECT_FIELD_PIE_FAILED: " + message)
    levels.editor_request_end_play()
    stage = 3

def tick(dt):
    global stage, deadline, last, switch, barrier, pawn, nav_open
    try:
        if stage == 3:
            if not levels.is_in_play_in_editor():
                unreal.unregister_slate_post_tick_callback(handle)
                unreal.EditorPythonScripting.set_keep_python_script_alive(False)
            return
        world = editor.get_game_world()
        if world and stage == 0:
            pawn = unreal.GameplayStatics.get_player_pawn(world, 0)
            if pawn and route(world, (-350,0,40), (50,0,40)):
                switches = unreal.GameplayStatics.get_all_actors_of_class(world, switch_class)
                switch = next(a for a in switches if a.get_actor_label() == "InterferenceSwitch")
                barrier = switch.get_editor_property("barrier")
                check(not route(world, (1450,0,40), (1640,0,40)), "closed field should block navmesh")
                pawn.set_actor_location(unreal.Vector(1410,0,105), False, True)
                pawn.set_actor_location(unreal.Vector(1640,0,105), True, False)
                check(pawn.get_actor_location().x < 1550, "body crossed active field")
                check(switch.try_capture(), "interference activation failed")
                check(not switch.try_capture(), "active timer should not extend")
                pawn.set_actor_location(unreal.Vector(1640,0,105), True, False)
                check(pawn.get_actor_location().x > 1635, "body could not cross disabled field")
                pawn.set_actor_location(unreal.Vector(1550,0,105), False, True)
                unreal.log("DEFECT_FIELD_PIE_PASSAGE: closed field blocked player, disabled field allowed crossing")
                stage = 1
                deadline = time.monotonic() + 12
        elif world and stage == 1:
            nav_open |= route(world, (1450,0,40), (1640,0,40))
            last = f"timer={switch.get_editor_property('remaining_time')} nav_open={nav_open}"
            if switch.get_editor_property("remaining_time") <= 0:
                check(switch.get_editor_property("interference_active"), "field returned on player")
                check(not barrier.get_actor_enable_collision(), "field collision restored while occupied")
                check(nav_open, "navmesh never opened")
                pawn.set_actor_location(unreal.Vector(1640,0,105), False, True)
                stage = 2
                deadline = time.monotonic() + 8
        elif world and stage == 2:
            last = "waiting for field to solidify and navmesh to close"
            if not switch.get_editor_property("interference_active") and not route(world, (1450,0,40), (1640,0,40)):
                check(barrier.get_actor_enable_collision(), "field should be solid again")
                pawn.set_actor_location(unreal.Vector(1410,0,105), True, False)
                check(pawn.get_actor_location().x > 1550, "restored field did not block return")
                check(switch.try_capture(), "repeat use failed")
                pawn.set_actor_location(unreal.Vector(1410,0,105), True, False)
                check(pawn.get_actor_location().x < 1420, "could not return during second effect")
                finish(True, "player passed only during interference, navmesh reopened and closed, occupied field waited, repeat works")
                return
    except Exception as exc:
        finish(False, repr(exc))
        return
    if time.monotonic() >= deadline:
        finish(False, last)

handle = unreal.register_slate_post_tick_callback(tick)
