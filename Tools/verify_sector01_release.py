"""Reproduce the full-slot problem and verify release, recapture, and a no-ally victory."""
import time
import unreal
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if not levels.load_level("/Game/Defect/Maps/Lvl_Sector01"):raise RuntimeError("Could not load Sector01")
robot_cls=unreal.load_class(None,"/Script/DEFECT.DefectRobot")
target_cls=unreal.load_class(None,"/Script/DEFECT.DefectTarget")
mission_cls=unreal.load_class(None,"/Script/DEFECT.DefectLabObjective")
door_cls=unreal.load_class(None,"/Script/DEFECT.DefectDoor")
relay_cls=unreal.load_class(None,"/Script/DEFECT.DefectAllyRelay")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
levels.editor_request_begin_play()
state=0
deadline=time.monotonic()+80
def check(ok,message):
    if not ok:raise RuntimeError(message)
def finish(ok,message):
    global state
    (unreal.log if ok else unreal.log_error)(("DEFECT_RELEASE_PIE_VERIFIED: " if ok else "DEFECT_RELEASE_PIE_FAILED: ")+message)
    levels.editor_request_end_play()
    state=99
def get_targets(world):
    return {a.get_actor_label():a for a in unreal.GameplayStatics.get_all_actors_of_class(world,target_cls)}
def place(actor,x,y,z):
    actor.set_actor_location(unreal.Vector(x,y,z),False,True)
def weaken(robot):
    check(robot.apply_weakening() and robot.apply_weakening(),"weakening to 40 failed")
def tick(dt):
    global state,start,pawn,pc,energy,mission,targets,first,second,enemy,reserve,old_pawn,scout,terminal,panel,field,doors
    try:
        if state==99:
            if not levels.is_in_play_in_editor():
                unreal.unregister_slate_post_tick_callback(handle)
                unreal.EditorPythonScripting.set_keep_python_script_alive(False)
            return
        if time.monotonic()>deadline:raise RuntimeError("timeout stage "+str(state))
        world=editor.get_game_world()
        if not world:return
        if state==0:
            pawn=unreal.GameplayStatics.get_player_pawn(world,0)
            pc=unreal.GameplayStatics.get_player_controller(world,0)
            if not pawn or not pc:return
            energy=pawn.get_editor_property("implant_energy")
            mission=unreal.GameplayStatics.get_all_actors_of_class(world,mission_cls)[0]
            targets=get_targets(world)
            first=targets["SectorRecruit"];second=targets["SectorGuard"]
            enemy=targets["MaintenanceGuard"];reserve=targets["SectorReserve"]
            weaken(first);weaken(second);weaken(enemy);weaken(reserve)
            check(energy.try_capture(first),"first capture")
            place(first,-1200,-90,100);first.set_holding_position(True)
            state=1;start=time.monotonic()
        elif state==1 and time.monotonic()-start>2.2:
            if energy.try_capture(second):
                place(second,-1350,120,100);second.set_holding_position(True)
                state=2;start=time.monotonic()
        elif state==2 and energy.get_energy()>=40 and time.monotonic()-start>2.2:
            before=energy.get_energy()
            check(not energy.try_capture(enemy) and energy.get_energy()==before,"third must fail at full slots without cost")
            check(enemy.apply_weakening(),"DEFECT_RELEASE_RED: capped player cannot finish weakened enemy")
            check(enemy.get_editor_property("integrity")==10,"third pulse should leave 10")
            check(enemy.apply_weakening(),"fourth pulse should destroy enemy")
            state=3;start=time.monotonic()
        elif state==3 and time.monotonic()-start>.3:
            check("MaintenanceGuard" not in get_targets(world),"enemy actor still exists at zero")
            check(energy.get_ally_count()==2,"enemy destruction must not alter own slots")
            check(not energy.release_ally(reserve),"cannot release uncaptured robot")
            check(not first.apply_weakening(),"LMB must not damage own ally")
            place(first,-1100,-90,100)
            first.set_holding_position(True)
            cam=pawn.get_component_by_class(unreal.CameraComponent)
            pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(cam.get_world_location(),first.get_actor_location()))
            state=4;start=time.monotonic()
        elif state==4 and time.monotonic()-start>.45:
            before=energy.get_energy()
            pawn.release_aimed_ally()
            check(energy.get_ally_count()==1 and energy.get_energy()==before,"aimed T must free exactly one slot without refund")
            check("SectorRecruit" not in get_targets(world),"released ally must be destroyed")
            check(energy.try_capture(reserve),"freed slot must allow replacement")
            check(energy.get_ally_count()==2,"replacement did not occupy slot")
            check(energy.release_ally(second) and energy.release_ally(reserve),"release remaining allies")
            check(energy.get_ally_count()==0 and mission.get_completed_count()==1,"progress reset after releasing all allies")
            old_pawn=pawn;pc.toggle_trial_pause();pc.restart_trial()
            state=5;start=time.monotonic()
        elif state==5 and time.monotonic()-start>1:
            pawn=unreal.GameplayStatics.get_player_pawn(world,0)
            if not pawn or pawn==old_pawn:return
            pc=unreal.GameplayStatics.get_player_controller(world,0)
            mission=unreal.GameplayStatics.get_all_actors_of_class(world,mission_cls)[0]
            targets=get_targets(world)
            doors={d.get_actor_label():d for d in unreal.GameplayStatics.get_all_actors_of_class(world,door_cls)}
            first=targets["SectorRecruit"];terminal=targets["SectorTerminal"];scout=targets["SectorScout"];panel=targets["SectorServicePanel"];field=targets["SectorFieldSwitch"]
            check(mission.get_completed_count()==0,"restart must reset neutralization")
            for i in range(4):check(first.apply_weakening(),"destroy robot without ever capturing")
            check(mission.get_completed_count()==1,"destroying robot must satisfy first objective")
            check(terminal.try_capture(),"ordinary terminal")
            check(scout.try_capture(),"scout")
            place(scout,1550,-400,42)
            scout.set_actor_rotation(unreal.Rotator(0,0,0),True)
            check(scout.try_activate_panel(),"panel")
            check(mission.get_completed_count()==3,"no ally objective progression")
            state=6;start=time.monotonic()
        elif state==6 and time.monotonic()-start>1.25:
            check(doors["SecurityGate"].get_editor_property("open") and doors["MaintenanceGate"].get_editor_property("open"),"gates")
            place(pawn,3650,700,105)
            check(field.try_capture(),"field")
            pawn.set_actor_location(unreal.Vector(4380,700,105),True,False)
            check(pawn.get_actor_location().x>4375,"field passage")
            check(not mission.is_complete(),"old exit must not complete")
            for label in ("CheckpointGuard","CheckpointRecruit"):
                for i in range(4):check(targets[label].apply_weakening(),"neutralize checkpoint threat")
            place(pawn,5350,700,105)
            relay=next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world,relay_cls) if a.get_actor_label()=="CheckpointRelay")
            cam=pawn.get_component_by_class(unreal.CameraComponent)
            pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(cam.get_world_location(),relay.get_actor_location()))
            state=8;start=time.monotonic()
        elif state==8 and time.monotonic()-start>.35:
            check(pawn.get_aimed_relay() is not None,"aimed checkpoint relay")
            pawn.capture_input()
            check(doors["CheckpointGate"].is_unlocked(),"checkpoint accessible without ally")
            state=9
        elif state==9 and doors["CheckpointGate"].get_editor_property("open"):
            place(pawn,5700,700,105)
            pawn.set_actor_location(unreal.Vector(6100,700,105),True,False)
            check(pawn.get_actor_location().x>6095,"evacuation passage")
            state=7;start=time.monotonic()
        elif state==7 and time.monotonic()-start>.75:
            check(mission.is_complete() and mission.get_completed_count()==4,"victory without allies must work")
            check(pawn.get_editor_property("implant_energy").get_ally_count()==0,"no ally run")
            finish(True,"cap, enemy finish, actual aimed T, free slot, recapture, no reset of progress, victory without allies")
    except Exception as exc:finish(False,repr(exc))
handle=unreal.register_slate_post_tick_callback(tick)
