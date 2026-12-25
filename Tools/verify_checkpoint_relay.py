"""Checkpoint relay is the sole gate control; E works with an ally stranded behind closed field."""
import time,unreal
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if not levels.load_level("/Game/Defect/Maps/Lvl_Sector01"):raise RuntimeError("Cannot load sector")
robot_cls=unreal.load_class(None,"/Script/DEFECT.DefectRobot")
target_cls=unreal.load_class(None,"/Script/DEFECT.DefectTarget")
relay_cls=unreal.load_class(None,"/Script/DEFECT.DefectAllyRelay")
door_cls=unreal.load_class(None,"/Script/DEFECT.DefectDoor")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
levels.editor_request_begin_play()
state=0;deadline=time.monotonic()+35
def check(ok,msg):
    if not ok:raise RuntimeError(msg)
def finish(ok,msg):
    global state
    (unreal.log if ok else unreal.log_error)(("DEFECT_CHECKPOINT_RELAY_VERIFIED: " if ok else "DEFECT_CHECKPOINT_RELAY_FAILED: ")+msg)
    levels.editor_request_end_play();state=99
def place(actor,x,y,z=105):
    actor.set_actor_location(unreal.Vector(x,y,z),False,True)
def tick(dt):
    global state,start,pawn,pc,energy,ally,first,second,doors
    try:
        if state==99:
            if not levels.is_in_play_in_editor():
                unreal.unregister_slate_post_tick_callback(handle)
                unreal.EditorPythonScripting.set_keep_python_script_alive(False)
            return
        if time.monotonic()>deadline:raise RuntimeError("timeout "+str(state))
        world=editor.get_game_world()
        if not world:return
        if state==0:
            pawn=unreal.GameplayStatics.get_player_pawn(world,0);pc=unreal.GameplayStatics.get_player_controller(world,0)
            if not pawn or not pc:return
            energy=pawn.get_editor_property("implant_energy")
            targets={r.get_actor_label():r for r in unreal.GameplayStatics.get_all_actors_of_class(world,target_cls)}
            check("CheckpointTerminal" not in targets,"checkpoint terminal duplicates the plate")
            relays={r.get_actor_label():r for r in unreal.GameplayStatics.get_all_actors_of_class(world,relay_cls)}
            doors={r.get_actor_label():r for r in unreal.GameplayStatics.get_all_actors_of_class(world,door_cls)}
            first=relays["SectorRelay"];second=relays["CheckpointRelay"]
            check(targets["SectorTerminal"].try_capture(),"first gate terminal")
            check(doors["SecurityGate"].is_unlocked() and not first.is_activated(),"first terminal alternative")
            m=first.get_component_by_class(unreal.StaticMeshComponent).get_material(0)
            c=m.get_vector_parameter_value("Color")
            check(c.g>.75 and c.b<.30,"plate must turn green when terminal opens common gate")
            robots={r.get_actor_label():r for r in unreal.GameplayStatics.get_all_actors_of_class(world,robot_cls)}
            ally=robots["SectorRecruit"]
            for name,robot in robots.items():
                if name!="SectorRecruit":
                    for i in range(4):check(robot.apply_weakening(),"remove other threat")
            check(ally.apply_weakening() and ally.apply_weakening() and energy.try_capture(ally),"capture ally")
            place(ally,3650,700,100);ally.set_holding_position(True)
            place(pawn,5350,700,105)
            cam=pawn.get_component_by_class(unreal.CameraComponent)
            pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(cam.get_world_location(),second.get_actor_location()))
            state=1;start=time.monotonic()
        elif state==1 and time.monotonic()-start>.4:
            check(pawn.get_aimed_relay()==second,"actual aim on checkpoint plate")
            before=energy.get_energy();pawn.command_ally()
            check(second.has_assignment() and energy.get_energy()==before,"F sends ally free")
            state=2;start=time.monotonic()
        elif state==2 and time.monotonic()-start>2.1:
            check(not doors["CheckpointGate"].is_unlocked() and second.has_assignment(),"ally crossed closed field")
            check(ally.get_actor_location().x<3850,"ally is blocked by field")
            check(hasattr(pawn,"capture_input"),"E interaction is unavailable")
            before=energy.get_energy();pawn.capture_input()
            check(second.is_activated() and doors["CheckpointGate"].is_unlocked(),"E manual relay override failed")
            check(abs(energy.get_energy()-(before-40))<.01,"E override cost")
            check(energy.get_ally_count()==1 and ally.get_assigned_relay() is None and not ally.is_holding_position(),"ally order not cancelled")
            pawn.capture_input()
            check(abs(energy.get_energy()-(before-40))<.01,"repeated override charged")
            unreal.SystemLibrary.execute_console_command(world,"Shot")
            state=3;start=time.monotonic()
        elif state==3 and doors["CheckpointGate"].get_editor_property("open"):
            finish(True,"first terminal opens green plate, no duplicate checkpoint terminal, stranded live ally, manual E cost and cancellation")
    except Exception as ex:finish(False,repr(ex))
handle=unreal.register_slate_post_tick_callback(tick)
