"""PIE regression: pause freezes time and field, restart resets the actual map."""
import time
import unreal
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if not levels.load_level("/Game/Defect/Maps/Lvl_CaptureLab"):
    raise RuntimeError("Could not load lab")
objective_cls=unreal.load_class(None,"/Script/DEFECT.DefectLabObjective")
switch_cls=unreal.load_class(None,"/Script/DEFECT.DefectTimedSwitch")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
levels.editor_request_begin_play()
state=0
deadline=time.monotonic()+45
def check(ok,message):
    if not ok: raise RuntimeError(message)
def finish(ok,message):
    global state
    (unreal.log if ok else unreal.log_error)(("DEFECT_SESSION_PIE_VERIFIED: " if ok else "DEFECT_SESSION_PIE_FAILED: ")+message)
    levels.editor_request_end_play()
    state=99
def tick(dt):
    global state, deadline, pc, mission, switch, captured_time, remaining, start
    try:
        if state==99:
            if not levels.is_in_play_in_editor():
                unreal.unregister_slate_post_tick_callback(handle)
                unreal.EditorPythonScripting.set_keep_python_script_alive(False)
            return
        if time.monotonic()>deadline: raise RuntimeError("Timed out at state "+str(state))
        world=editor.get_game_world()
        if not world: return
        if state==0:
            pc=unreal.GameplayStatics.get_player_controller(world,0)
            pawn=unreal.GameplayStatics.get_player_pawn(world,0)
            if not pc or not pawn: return
            check(hasattr(pc,"toggle_trial_pause"),"DEFECT_SESSION_RED: pause action missing")
            mission=unreal.GameplayStatics.get_all_actors_of_class(world,objective_cls)[0]
            switch=unreal.GameplayStatics.get_all_actors_of_class(world,switch_cls)[0]
            check(not pc.can_leave_trial(),"cannot accidentally restart during gameplay")
            pc.restart_trial()
            check(mission.get_completed_count()==0,"progress unexpectedly changed")
            check(switch.try_capture(),"field activation")
            pc.toggle_trial_pause()
            check(unreal.GameplayStatics.is_game_paused(world),"pause failed")
            check(pc.can_leave_trial(),"pause permits restart/exit")
            captured_time=mission.get_elapsed_seconds()
            remaining=switch.get_editor_property("remaining_time")
            start=time.monotonic();state=1
        elif state==1 and time.monotonic()-start>1.2:
            check(abs(mission.get_elapsed_seconds()-captured_time)<0.15,"mission time advanced while paused")
            check(abs(switch.get_editor_property("remaining_time")-remaining)<0.15,"field timer advanced while paused")
            pc.toggle_trial_pause()
            check(not unreal.GameplayStatics.is_game_paused(world),"resume failed")
            start=time.monotonic();state=2
        elif state==2 and time.monotonic()-start>1:
            check(mission.get_elapsed_seconds()>captured_time+0.25,"mission time did not resume")
            check(switch.get_editor_property("remaining_time")<remaining-0.25,"field timer did not resume")
            pc.toggle_trial_pause()
            pc.restart_trial()
            start=time.monotonic();state=3
        elif state==3 and time.monotonic()-start>1:
            new_missions=unreal.GameplayStatics.get_all_actors_of_class(world,objective_cls)
            new_pawn=unreal.GameplayStatics.get_player_pawn(world,0)
            if not new_missions or not new_pawn or new_missions[0]==mission: return
            check(not unreal.GameplayStatics.is_game_paused(world),"new round must not be paused")
            check(new_missions[0].get_completed_count()==0 and not new_missions[0].is_complete(),"new round must reset objectives")
            check(new_missions[0].get_elapsed_seconds()<10,"new round must reset timer")
            new_switch=unreal.GameplayStatics.get_all_actors_of_class(world,switch_cls)[0]
            check(not new_switch.get_editor_property("interference_active"),"field must reset")
            finish(True,"pause/resume froze timers, restart recreated map and reset progress")
    except Exception as exc: finish(False,repr(exc))
handle=unreal.register_slate_post_tick_callback(tick)
