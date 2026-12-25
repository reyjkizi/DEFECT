"""Complete Sector01 after destroying every ordinary robot, using actual E terminal and paid F on the sole relay."""
import time,unreal
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if not levels.load_level("/Game/Defect/Maps/Lvl_Sector01"):raise RuntimeError("Cannot load Sector01")
robot_cls=unreal.load_class(None,"/Script/DEFECT.DefectRobot")
target_cls=unreal.load_class(None,"/Script/DEFECT.DefectTarget")
relay_cls=unreal.load_class(None,"/Script/DEFECT.DefectAllyRelay")
mission_cls=unreal.load_class(None,"/Script/DEFECT.DefectLabObjective")
door_cls=unreal.load_class(None,"/Script/DEFECT.DefectDoor")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
levels.editor_request_begin_play()
state=0;deadline=time.monotonic()+85
def check(ok,msg):
    if not ok:raise RuntimeError(msg)
def finish(ok,msg):
    global state
    (unreal.log if ok else unreal.log_error)(("DEFECT_RELAY_OVERRIDE_PIE_VERIFIED: " if ok else "DEFECT_RELAY_OVERRIDE_PIE_FAILED: ")+msg)
    levels.editor_request_end_play();state=99
def sweep(a,x,y,z=105):
    a.set_actor_location(unreal.Vector(x,y,z),True,False)
    p=a.get_actor_location()
    check(abs(p.x-x)<5 and abs(p.y-y)<5,f"blocked at {p}, toward {x},{y}")
def aim(pawn,pc,relay):
    cam=pawn.get_component_by_class(unreal.CameraComponent)
    pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(cam.get_world_location(),relay.get_actor_location()))
def tick(dt):
    global state,start,pawn,pc,energy,mission,targets,relays,doors,first,second,scout,field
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
            pawn=unreal.GameplayStatics.get_player_pawn(world,0);pc=unreal.GameplayStatics.get_player_controller(world,0)
            if not pawn or not pc:return
            energy=pawn.get_editor_property("implant_energy")
            mission=unreal.GameplayStatics.get_all_actors_of_class(world,mission_cls)[0]
            robots=unreal.GameplayStatics.get_all_actors_of_class(world,robot_cls)
            check(len(robots)==6,"unexpected robot count")
            for robot in robots:
                for i in range(4):check(robot.apply_weakening(),"destroy robot")
            check(not unreal.GameplayStatics.get_all_actors_of_class(world,robot_cls),"robots survived")
            targets={a.get_actor_label():a for a in unreal.GameplayStatics.get_all_actors_of_class(world,target_cls)}
            relays={a.get_actor_label():a for a in unreal.GameplayStatics.get_all_actors_of_class(world,relay_cls)}
            doors={a.get_actor_label():a for a in unreal.GameplayStatics.get_all_actors_of_class(world,door_cls)}
            check(set(relays)=={"CheckpointRelay"},"duplicate first relay")
            first=targets["SectorTerminal"];second=relays["CheckpointRelay"]
            scout=targets["SectorScout"];field=targets["SectorFieldSwitch"]
            check(mission.get_completed_count()==1 and energy.get_ally_count()==0,"all robots gone")
            sweep(pawn,-400,0);sweep(pawn,-400,-300);sweep(pawn,550,-300)
            sweep(pawn,780,-300);sweep(pawn,780,250)
            aim(pawn,pc,first);state=1;start=time.monotonic()
        elif state==1 and time.monotonic()-start>.4:
            check(mission.get_objective_text()=="Capture the security terminal (E)","first terminal hint")
            before=energy.get_energy();pawn.capture_input()
            check(first.get_editor_property("is_captured") and doors["SecurityGate"].is_unlocked(),"first terminal E")
            check(abs(energy.get_energy()-(before-40))<.01,"terminal cost")
            pawn.capture_input()
            check(abs(energy.get_energy()-(before-40))<.01,"repeated terminal spent energy")
            state=2
        elif state==2 and doors["SecurityGate"].get_editor_property("open"):
            sweep(pawn,820,0);sweep(pawn,1050,0)
            sweep(pawn,1050,-400);state=3
        elif state==3 and energy.try_capture(scout):
            sweep(scout,1280,-200,42);sweep(scout,1280,-400,42);sweep(scout,1550,-400,42)
            scout.set_actor_rotation(unreal.Rotator(0,0,0),True)
            check(scout.try_activate_panel(),"scout panel")
            state=4
        elif state==4 and doors["MaintenanceGate"].get_editor_property("open"):
            sweep(pawn,1270,-150);sweep(pawn,1970,-150);sweep(pawn,1970,0);sweep(pawn,2220,0)
            sweep(pawn,3000,0);sweep(pawn,3000,700);sweep(pawn,3650,700)
            state=5
        elif state==5 and energy.try_capture(field):
            sweep(pawn,4380,700);sweep(pawn,4600,700);sweep(pawn,4600,420);sweep(pawn,5350,420);sweep(pawn,5350,700)
            aim(pawn,pc,second);state=6;start=time.monotonic()
        elif state==6 and time.monotonic()-start>.35:
            check(pawn.get_aimed_relay()==second,"aimed checkpoint relay")
            before=energy.get_energy();pawn.command_ally()
            check(not second.is_activated() and energy.get_energy()==before,"cooldown/low energy must reject override without spending")
            state=7
        elif state==7:
            before=energy.get_energy();pawn.command_ally()
            if second.is_activated():
                check(abs(energy.get_energy()-(before-40))<.01,"checkpoint override cost")
                check(doors["CheckpointGate"].is_unlocked(),"checkpoint gate")
                paid=energy.get_energy();pawn.command_ally()
                check(energy.get_energy()==paid,"repeat F cost")
                state=8
        elif state==8 and doors["CheckpointGate"].get_editor_property("open"):
            sweep(pawn,5700,700);sweep(pawn,6100,700);state=9;start=time.monotonic()
        elif state==9 and time.monotonic()-start>.65:
            check(mission.is_complete() and mission.get_completed_count()==4,"no-robot completion")
            check(energy.get_ally_count()==0 and not unreal.GameplayStatics.get_all_actors_of_class(world,robot_cls),"no robots restored")
            finish(True,"all six robots destroyed, first E terminal, aimed paid F checkpoint, cooldown/repeat checks, full mission")
    except Exception as ex:finish(False,repr(ex))
handle=unreal.register_slate_post_tick_callback(tick)
