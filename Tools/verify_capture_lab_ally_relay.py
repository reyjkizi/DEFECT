"""Real lab: ally order, hold, recall, and alternate gate unlock without terminal."""
import time
import unreal
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if not levels.load_level("/Game/Defect/Maps/Lvl_CaptureLab"):
    raise RuntimeError("Could not load lab")
relay_cls=unreal.load_class(None,"/Script/DEFECT.DefectAllyRelay")
if not relay_cls:raise RuntimeError("DEFECT_ALLY_RELAY_RED: relay class missing")
robot_cls=unreal.load_class(None,"/Script/DEFECT.DefectRobot")
target_cls=unreal.load_class(None,"/Script/DEFECT.DefectTarget")
door_cls=unreal.load_class(None,"/Script/DEFECT.DefectDoor")
mission_cls=unreal.load_class(None,"/Script/DEFECT.DefectLabObjective")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
levels.editor_request_begin_play()
state=0
deadline=time.monotonic()+65
def check(ok,message):
    if not ok:raise RuntimeError(message)
def finish(ok,message):
    global state
    (unreal.log if ok else unreal.log_error)(("DEFECT_ALLY_RELAY_PIE_VERIFIED: " if ok else "DEFECT_ALLY_RELAY_PIE_FAILED: ")+message)
    levels.editor_request_end_play()
    state=99
def place(actor,x,y,z):
    actor.set_actor_location(unreal.Vector(x,y,z),False,True)
def distance(a,b):
    return ((a.x-b.x)**2+(a.y-b.y)**2)**0.5
def tick(dt):
    global state,start,pawn,pc,relay,robot,terminal,door,mission,hold_pos,energy,cam,scout,panel,field,service_gate
    try:
        if state==99:
            if not levels.is_in_play_in_editor():
                unreal.unregister_slate_post_tick_callback(handle)
                unreal.EditorPythonScripting.set_keep_python_script_alive(False)
            return
        if time.monotonic()>deadline:raise RuntimeError("timed out at stage "+str(state))
        world=editor.get_game_world()
        if not world:return
        if state==0:
            pawn=unreal.GameplayStatics.get_player_pawn(world,0)
            pc=unreal.GameplayStatics.get_player_controller(world,0)
            if not pawn or not pc:return
            relay=unreal.GameplayStatics.get_all_actors_of_class(world,relay_cls)[0]
            targets={a.get_actor_label():a for a in unreal.GameplayStatics.get_all_actors_of_class(world,target_cls)}
            doors={a.get_actor_label():a for a in unreal.GameplayStatics.get_all_actors_of_class(world,door_cls)}
            mission=unreal.GameplayStatics.get_all_actors_of_class(world,mission_cls)[0]
            robot=targets["CaptureTarget_A"];terminal=targets["CaptureTarget_B"];door=doors["LabDoor"]
            scout=targets["CaptureScout"];panel=targets["ServicePanel"];field=targets["InterferenceSwitch"];service_gate=doors["ServiceGate"]
            energy=pawn.get_editor_property("implant_energy")
            check(not relay.assign_robot(robot),"uncaptured robot must not be assignable")
            check(not robot.set_holding_position(True),"uncaptured robot must not take orders")
            p=relay.get_actor_location();place(pawn,p.x,p.y,105)
            start=time.monotonic();state=1
        elif state==1 and time.monotonic()-start>.65:
            check(not relay.is_activated() and not door.is_unlocked(),"player alone must not activate relay")
            place(pawn,-400,-155,105);place(robot,-230,-155,100)
            check(robot.apply_weakening() and robot.apply_weakening(),"weaken")
            check(energy.try_capture(robot),"capture ally")
            check(robot.set_holding_position(True),"hold command")
            hold_pos=robot.get_actor_location()
            place(pawn,300,-235,105)
            state=2;start=time.monotonic()
        elif state==2 and time.monotonic()-start>.75:
            check(robot.is_holding_position() and distance(hold_pos,robot.get_actor_location())<3,"ally did not hold")
            cam=pawn.get_component_by_class(unreal.CameraComponent)
            pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(cam.get_world_location(),robot.get_actor_location()))
            state=21;start=time.monotonic()
        elif state==21 and time.monotonic()-start>.35:
            pawn.command_ally()
            check(not robot.is_holding_position(),"aimed F on holding ally did not resume follow")
            state=3;start=time.monotonic()
        elif state==3 and time.monotonic()-start>1.1:
            check(distance(hold_pos,robot.get_actor_location())>20,"recalled robot did not move")
            check(robot.set_holding_position(True),"hold again")
            cam=pawn.get_component_by_class(unreal.CameraComponent)
            p=relay.get_actor_location()
            pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(cam.get_world_location(),unreal.Vector(p.x,p.y,p.z+5)))
            state=4;start=time.monotonic()
        elif state==4 and time.monotonic()-start>.35:
            check(pawn.get_aimed_relay()==relay,"player is not aiming at actual relay")
            before=energy.get_energy()
            pawn.command_ally()
            check(energy.get_energy()==before,"order must be free")
            check(relay.has_assignment() and robot.get_assigned_relay()==relay,"aimed command did not assign ally")
            check(not relay.is_activated() and not door.is_unlocked(),"gate opens before arrival")
            pawn.recall_allies()
            check(robot.get_assigned_relay() is None,"recall failed to cancel travel")
            state=5;start=time.monotonic()
        elif state==5 and time.monotonic()-start>.3:
            check(not relay.has_assignment() and not relay.is_activated(),"cancelled relay remained assigned")
            # Re-aim after camera updates, then dispatch the real player command.
            p=relay.get_actor_location()
            pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(cam.get_world_location(),unreal.Vector(p.x,p.y,p.z+5)))
            state=6;start=time.monotonic()
        elif state==6 and time.monotonic()-start>.35:
            check(pawn.get_aimed_relay()==relay,"aim after recall")
            pawn.command_ally()
            check(robot.get_assigned_relay()==relay,"second assignment failed")
            state=7; start=time.monotonic()
        elif state==7:
            if relay.is_activated():
                check(robot.is_holding_position(),"robot must hold at relay")
                check(distance(relay.get_actor_location(),robot.get_actor_location())<=55,"relay activated before arrival")
                check(door.is_unlocked() and not terminal.get_editor_property("is_captured"),"alternate gate must open without terminal")
                check(mission.get_completed_count()==2,"gate and ally count as two goals")
                pawn.recall_allies()
                check(not robot.is_holding_position() and not relay.has_assignment(),"recall at completed relay")
                state=8;start=time.monotonic()
            elif time.monotonic()-start>12:raise RuntimeError("assigned ally could not reach actual relay")
        elif state==8 and time.monotonic()-start>1.25:
            check(door.get_editor_property("open") and relay.is_activated(),"gate must remain open after recall")
            check(not terminal.get_editor_property("is_captured"),"terminal should stay unchanged")
            # The rest of the ordinary route must remain completable without touching the terminal.
            place(scout,20,-420,42)
            scout.set_actor_rotation(unreal.Rotator(0,0,0),True)
            check(scout.try_capture() and scout.try_activate_panel(),"scout panel")
            check(mission.get_completed_count()==3,"service panel objective")
            place(pawn,600,0,105)
            pawn.set_actor_location(unreal.Vector(820,0,105),True,False)
            check(pawn.get_actor_location().x>815,"alternate gate did not allow actual crossing")
            place(pawn,1180,0,105)
            state=9;start=time.monotonic()
        elif state==9 and time.monotonic()-start>1.2:
            check(service_gate.get_editor_property("open"),"service gate did not open")
            pawn.set_actor_location(unreal.Vector(1410,0,105),True,False)
            check(pawn.get_actor_location().x>1400,"could not cross service gate")
            check(field.try_capture(),"field activation")
            pawn.set_actor_location(unreal.Vector(1640,0,105),True,False)
            check(pawn.get_actor_location().x>1635,"could not cross temporary field")
            state=10;start=time.monotonic()
        elif state==10 and time.monotonic()-start>.65:
            check(mission.is_complete() and mission.get_completed_count()==4,"alternative route did not complete mission")
            check(not terminal.get_editor_property("is_captured"),"terminal captured on alternative route")
            finish(True,"hold and aimed F, recall, cancellation, free actual aimed assignment, alternate gate, complete mission without terminal")
    except Exception as exc:
        finish(False,repr(exc))
handle=unreal.register_slate_post_tick_callback(tick)
