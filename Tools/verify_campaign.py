"""Play all three maps through the same controller used by the player; verify resource/time transfer and restart."""
import time,unreal
FIRST="/Game/Defect/Maps/Lvl_Sector01"
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
target_cls=unreal.load_class(None,"/Script/DEFECT.DefectTarget")
mission_cls=unreal.load_class(None,"/Script/DEFECT.DefectLabObjective")
door_cls=unreal.load_class(None,"/Script/DEFECT.DefectDoor")
relay_cls=unreal.load_class(None,"/Script/DEFECT.DefectAllyRelay")
if not levels.load_level(FIRST):raise RuntimeError("Could not load first sector")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
levels.editor_request_begin_play()
state=0;deadline=time.monotonic()+150;start=time.monotonic();transition_preview=False
def check(ok,msg):
    if not ok:raise RuntimeError(msg)
def finish(ok,msg):
    global state
    (unreal.log if ok else unreal.log_error)(("DEFECT_CAMPAIGN_PIE_VERIFIED: " if ok else "DEFECT_CAMPAIGN_PIE_FAILED: ")+msg)
    levels.editor_request_end_play();state=99
def sweep(actor,x,y,z=105):
    actor.set_actor_location(unreal.Vector(x,y,z),True,False)
    p=actor.get_actor_location()
    check(abs(p.x-x)<5 and abs(p.y-y)<5,f"blocked at {p} toward {x},{y}")
def setup(world):
    global pawn,pc,energy,health,mission,targets,doors
    pawn=unreal.GameplayStatics.get_player_pawn(world,0)
    pc=unreal.GameplayStatics.get_player_controller(world,0)
    if not pawn or not pc:return False
    missions=unreal.GameplayStatics.get_all_actors_of_class(world,mission_cls)
    if not missions:return False
    mission=missions[0]
    energy=pawn.get_editor_property("implant_energy")
    health=pawn.get_editor_property("health")
    targets={a.get_actor_label():a for a in unreal.GameplayStatics.get_all_actors_of_class(world,target_cls)}
    doors={a.get_actor_label():a for a in unreal.GameplayStatics.get_all_actors_of_class(world,door_cls)}
    return True
def tick(dt):
    global state,start,old_energy,old_health,old_time,pawn,pc,energy,health,mission,targets,doors,transition_preview
    try:
        if state==99:
            if not levels.is_in_play_in_editor():
                unreal.unregister_slate_post_tick_callback(handle)
                unreal.EditorPythonScripting.set_keep_python_script_alive(False)
            return
        if time.monotonic()>deadline:raise RuntimeError(f"timeout stage {state}")
        world=editor.get_game_world()
        if not world:return
        name=unreal.GameplayStatics.get_current_level_name(world,True)
        if state==0:
            if not setup(world):return
            check(hasattr(pc,"continue_trial"),"continue action missing")
            check(not pc.can_continue_trial(),"continue allowed before objective")
            pc.continue_trial()
            check(name=="Lvl_Sector01" and not mission.is_complete(),"premature transition")
            check(mission.get_completed_count()==0,"initial objectives")
            robot=targets["SectorRecruit"]
            check(robot.apply_weakening() and robot.apply_weakening() and energy.try_capture(robot),"recruit")
            robot.set_holding_position(True)
            state=1
        elif state==1 and energy.try_capture(targets["SectorTerminal"]):
            state=2
        elif state==2 and energy.try_capture(targets["SectorScout"]):
            scout=targets["SectorScout"]
            sweep(scout,1280,-200,42);sweep(scout,1280,-400,42);sweep(scout,1550,-400,42)
            scout.set_actor_rotation(unreal.Rotator(0,0,0),True)
            check(scout.try_activate_panel(),"service panel")
            state=3
        elif state==3 and mission.get_completed_count()==3 and doors["MaintenanceGate"].get_editor_property("open"):
            if energy.try_capture(targets["SectorFieldSwitch"]):
                # Existing sector route tests verify collision and normal input; here isolate travel behavior.
                pawn.set_actor_location(unreal.Vector(4380,700,105),False,True)
                state=13
        elif state==13 and energy.get_energy()>=40:
            for label in ("CheckpointGuard","CheckpointRecruit"):
                for i in range(4):check(targets[label].apply_weakening(),"checkpoint threat")
            pawn.set_actor_location(unreal.Vector(5350,700,105),False,True)
            relay=next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world,relay_cls) if a.get_actor_label()=="CheckpointRelay")
            cam=pawn.get_component_by_class(unreal.CameraComponent)
            pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(cam.get_world_location(),relay.get_actor_location()))
            state=15;start=time.monotonic()
        elif state==15 and time.monotonic()-start>.35:
            check(pawn.get_aimed_relay() is not None,"aimed checkpoint plate")
            pawn.capture_input()
            check(doors["CheckpointGate"].is_unlocked(),"paid E checkpoint")
            state=14
        elif state==14 and doors["CheckpointGate"].get_editor_property("open"):
            pawn.set_actor_location(unreal.Vector(6100,700,105),False,True)
            check(health.apply_damage(25),"damage before travel")
            state=4
        elif state==4 and mission.is_complete():
            old_energy=energy.get_energy();old_health=health.get_health();old_time=mission.get_elapsed_seconds()
            check(old_energy<90 and 0<old_health<100 and old_time>0,"meaningful state not established")
            check(unreal.GameplayStatics.is_game_paused(world),"first sector must freeze during transition")
            start=time.monotonic();state=5
        elif state==5:
            if name=="Lvl_Sector02_Power":
                state=6
            else:
                check(abs(mission.get_elapsed_seconds()-old_time)<0.01,"transition added time")
                check(abs(energy.get_energy()-old_energy)<.01 and health.get_health()==old_health,"resources changed during fade")
                if hasattr(pc,"is_transitioning"):
                    check(pc.is_transitioning() and not pc.can_leave_trial(),"transition must be protected from restart/exit")
                    check(0<=pc.get_transition_alpha()<=1,"fade alpha")
                    if time.monotonic()-start>.55 and not transition_preview:
                        unreal.SystemLibrary.execute_console_command(world,"Shot")
                        transition_preview=True
                if time.monotonic()-start>5:raise RuntimeError("sector did not transition automatically without N")
        elif state==6 and name=="Lvl_Sector02_Power":
            if not setup(world):return
            check(abs(health.get_health()-old_health)<0.01,"health reset")
            check(abs(energy.get_energy()-old_energy)<2,"energy reset")
            check(energy.get_ally_count()==0,"old actor references survived travel")
            check(old_time<=mission.get_elapsed_seconds()<old_time+3,"timer reset or doubled")
            check(not pc.can_continue_trial() and not pc.is_transitioning(),"second sector is not a transition")
            check(0<=pc.get_arrival_fade_alpha()<=1,"arrival fade alpha")
            check(mission.get_completed_count()==0,"second sector not fresh")
            unreal.log(f"DEFECT_CAMPAIGN_TRANSFER: HP {old_health}, energy {old_energy}, time {old_time}")
            robot=targets["PowerRecruit"]
            check(robot.apply_weakening() and robot.apply_weakening(),"second recruit weakened")
            state=7
        elif state==7:
            if energy.try_capture(targets["PowerRecruit"]):
                targets["PowerRecruit"].set_holding_position(True)
                pawn.set_actor_location(unreal.Vector(300,0,105),False,True)
                state=8
        elif state==8 and energy.try_capture(targets["PowerNodeA"]):
            state=9
        elif state==9 and energy.try_capture(targets["PowerScout"]):
            scout=targets["PowerScout"]
            sweep(scout,-280,650,42);sweep(scout,-280,800,42);sweep(scout,0,800,42)
            scout.set_actor_rotation(unreal.Rotator(0,0,0),True)
            check(scout.try_activate_panel(),"second panel")
            state=10
        elif state==10 and mission.get_completed_count()==3 and doors["PowerGate"].get_editor_property("open"):
            if energy.try_capture(targets["PowerFieldSwitch"]):
                pawn.set_actor_location(unreal.Vector(1370,0,105),False,True)
                state=11
        elif state==11 and mission.is_complete():
            check(mission.get_completed_count()==4 and not pawn.is_defeated(),"second sector outcome")
            old_time=mission.get_elapsed_seconds()
            old_health=health.get_health();old_energy=energy.get_energy()
            check(pc.is_transitioning() and not pc.can_leave_trial(),"second automatic transition")
            start=time.monotonic();state=16
        elif state==16:
            if name=="Lvl_Sector03_Core":
                if not setup(world):return
                check(abs(health.get_health()-old_health)<.01,"third sector health reset")
                check(abs(energy.get_energy()-old_energy)<2,"third sector energy reset")
                check(old_time<=mission.get_elapsed_seconds()<old_time+3,"third sector timer reset")
                check(energy.get_ally_count()==0 and mission.get_completed_count()==0,"new sector actor state")
                check(not doors["CoreExitGate"].is_unlocked(),"premature final gate")
                state=17
            else:
                check(abs(mission.get_elapsed_seconds()-old_time)<.01,"second fade changed time")
                check(abs(energy.get_energy()-old_energy)<.01 and health.get_health()==old_health,"second fade changed resources")
                if time.monotonic()-start>6:raise RuntimeError("second automatic travel failed")
        elif state==17 and energy.try_capture(targets["CoreTerminal"]):
            state=18
        elif state==18 and doors["GuardBayNorth"].get_editor_property("open") and doors["GuardBaySouth"].get_editor_property("open"):
            check(not doors["CoreExitGate"].is_unlocked(),"core alone opens final gate")
            for label in ("CoreGuard01","CoreGuard02","CoreGuard03"):
                for i in range(4):check(targets[label].apply_weakening(),"final guard")
            state=19
        elif state==19 and doors["CoreExitGate"].get_editor_property("open"):
            pawn.set_actor_location(unreal.Vector(1430,0,105),False,True)
            state=20
        elif state==20 and mission.is_complete():
            check(mission.get_completed_count()==4 and not pawn.is_defeated(),"final outcome")
            check(not pc.is_transitioning() and unreal.GameplayStatics.is_game_paused(world),"final pause")
            total=mission.get_elapsed_seconds()
            check(total>old_time,"final timer omitted third sector")
            unreal.log(f"DEFECT_CAMPAIGN_TOTAL: {total}")
            pc.restart_trial();state=12
        elif state==12 and name=="Lvl_Sector01":
            if not setup(world):return
            check(health.get_health()==100 and energy.get_energy()==100,"restart did not reset resources")
            check(mission.get_completed_count()==0 and mission.get_elapsed_seconds()<3,"restart did not reset mission/time")
            finish(True,"automatic Sector01 -> Sector02 -> Sector03, two resource/time transfers, core finale and restart")
    except Exception as ex:finish(False,repr(ex))
handle=unreal.register_slate_post_tick_callback(tick)
