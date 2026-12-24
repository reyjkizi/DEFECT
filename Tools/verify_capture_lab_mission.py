"""Verify actual lab objectives in PIE, leaving map unchanged."""
import time
import unreal
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if not levels.load_level("/Game/Defect/Maps/Lvl_CaptureLab"):
    raise RuntimeError("Could not load lab")
objective_cls = unreal.load_class(None, "/Script/DEFECT.DefectLabObjective")
target_cls = unreal.load_class(None, "/Script/DEFECT.DefectTarget")
if not objective_cls:
    raise RuntimeError("DEFECT_MISSION_RED: objective actor class is missing")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
levels.editor_request_begin_play()
state = 0
deadline = time.monotonic() + 25
hard_deadline = time.monotonic() + 45
def check(ok, message):
    if not ok:
        raise RuntimeError(message)
def finish(ok, message):
    global state
    (unreal.log if ok else unreal.log_error)(("DEFECT_MISSION_PIE_VERIFIED: " if ok else "DEFECT_MISSION_PIE_FAILED: ") + message)
    levels.editor_request_end_play()
    state = 99
def tick(dt):
    global state, deadline, mission, pawn, targets, scout, energy, completion_time
    try:
        if state == 99:
            if not levels.is_in_play_in_editor():
                unreal.unregister_slate_post_tick_callback(handle)
                unreal.EditorPythonScripting.set_keep_python_script_alive(False)
            return
        if time.monotonic() > hard_deadline:
            raise RuntimeError("Mission PIE timed out")
        world = editor.get_game_world()
        if not world:
            return
        if state == 0:
            pawn = unreal.GameplayStatics.get_player_pawn(world, 0)
            if not pawn:
                return
            missions = unreal.GameplayStatics.get_all_actors_of_class(world, objective_cls)
            check(len(missions) == 1, "one mission actor required")
            mission = missions[0]
            targets = {a.get_actor_label():a for a in unreal.GameplayStatics.get_all_actors_of_class(world,target_cls)}
            scout = targets["CaptureScout"]
            energy = pawn.get_editor_property("implant_energy")
            check(mission.get_completed_count() == 0 and not mission.is_complete(), "initial progress")
            check("Neutralize a robot" in mission.get_objective_text(), "initial hint")
            pawn.set_actor_location(unreal.Vector(1640,0,105),False,True)
            state = 1
            deadline = time.monotonic()+1
        elif time.monotonic() >= deadline and state == 1:
            check(not mission.is_complete(), "early exit must not complete")
            pawn.set_actor_location(unreal.Vector(-500,0,105),False,True)
            check(targets["CaptureTarget_B"].try_capture(), "terminal capture")
            check(mission.get_completed_count() == 1, "terminal progress")
            scout.set_actor_location(unreal.Vector(20,-420,42),False,True)
            scout.set_actor_rotation(unreal.Rotator(0,0,0),True)
            check(scout.try_capture() and scout.try_activate_panel(), "service panel activation")
            check(mission.get_completed_count() == 2, "panel progress")
            scout.set_actor_location(unreal.Vector(1640,0,42),False,True)
            pawn.set_actor_location(unreal.Vector(1640,0,105),False,True)
            state = 2
            deadline = time.monotonic()+1
        elif time.monotonic() >= deadline and state == 2:
            check(not mission.is_complete(), "no ally must not complete")
            pawn.set_actor_location(unreal.Vector(-500,0,105),False,True)
            robot = targets["CaptureTarget_A"]
            # Lower integrity using the actual game method.
            # The capture still consumes the standard energy and ally slot.
            check(robot.apply_weakening() and robot.apply_weakening(), "robot weakening")
            check(energy.try_capture(robot), "ally capture through energy component")
            check(mission.get_completed_count() == 3, "ally progress")
            check("reach the EXIT" in mission.get_objective_text(), "exit hint")
            state = 3
            deadline = time.monotonic()+2
        elif time.monotonic() >= deadline and state == 3:
            check(not mission.is_complete(), "scout alone must not complete")
            scout.set_actor_location(unreal.Vector(-260,-160,42),False,True)
            pawn.set_actor_location(unreal.Vector(1410,0,105),False,True)
            pawn.set_actor_location(unreal.Vector(1640,0,105),True,False)
            check(pawn.get_actor_location().x < 1550, "closed barrier blocked player")
            check(targets["InterferenceSwitch"].try_capture(), "field activation")
            pawn.set_actor_location(unreal.Vector(1640,0,105),True,False)
            check(pawn.get_actor_location().x > 1635, "open passage")
            state = 4
            deadline = time.monotonic()+1
        elif time.monotonic() >= deadline and state == 4:
            check(mission.is_complete() and mission.get_completed_count() == 4, "mission did not finish")
            check(mission.get_objective_text() == "TRIAL COMPLETE", "completion hint")
            completion_time = mission.get_elapsed_seconds()
            check(unreal.GameplayStatics.get_player_controller(world, 0).can_leave_trial(), "completion permits restart and exit")
            unreal.SystemLibrary.execute_console_command(world, "Shot")
            pawn.set_actor_location(unreal.Vector(1410,0,105),False,True)
            state = 5
            deadline = time.monotonic()+1
        elif time.monotonic() >= deadline and state == 5:
            check(mission.is_complete() and mission.get_completed_count() == 4, "completion must persist")
            check(abs(mission.get_elapsed_seconds()-completion_time)<0.1, "completion time must stay fixed")
            finish(True,"all objectives, early exit rejection, scout rejection, actual field crossing, persistent completion")
    except Exception as exc:
        finish(False,repr(exc))
handle = unreal.register_slate_post_tick_callback(tick)
