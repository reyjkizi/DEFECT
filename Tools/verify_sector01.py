"""Verify the actual first sector in PIE using the standard game systems and swept passages."""
import os
import time
import unreal

MAP="/Game/Defect/Maps/Lvl_Sector01"
MODE=os.environ.get("DEFECT_SECTOR_ROUTE","relay")
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if not unreal.EditorAssetLibrary.does_asset_exist(MAP):
    raise RuntimeError("DEFECT_SECTOR_RED: new sector level is missing")
if not levels.load_level(MAP):raise RuntimeError("Could not load sector")
target_cls=unreal.load_class(None,"/Script/DEFECT.DefectTarget")
door_cls=unreal.load_class(None,"/Script/DEFECT.DefectDoor")
relay_cls=unreal.load_class(None,"/Script/DEFECT.DefectAllyRelay")
mission_cls=unreal.load_class(None,"/Script/DEFECT.DefectLabObjective")
cell_cls=unreal.load_class(None,"/Script/DEFECT.DefectEnergyCell")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
levels.editor_request_begin_play()
state=0
deadline=time.monotonic()+125
last="waiting for PIE"
def check(ok,message):
    if not ok:raise RuntimeError(message)
def finish(ok,message):
    global state
    (unreal.log if ok else unreal.log_error)(("DEFECT_SECTOR_PIE_VERIFIED: " if ok else "DEFECT_SECTOR_PIE_FAILED: ")+MODE+" | "+message)
    levels.editor_request_end_play()
    state=99
def neutralize(world,label):
    # An ally may already have weakened or destroyed this opponent.
    for _ in range(4):
        unit=next((a for a in unreal.GameplayStatics.get_all_actors_of_class(world,target_cls) if a.get_actor_label()==label),None)
        if unit is None:return
        check(unit.apply_weakening(),"failed to neutralize "+label)
    check(not any(a.get_actor_label()==label for a in unreal.GameplayStatics.get_all_actors_of_class(world,target_cls)),"opponent survived: "+label)
def route(world,a,b):
    p=unreal.NavigationSystemV1.find_path_to_location_synchronously(world,unreal.Vector(*a),unreal.Vector(*b))
    return p and p.is_valid() and not p.is_partial()
def sweep(actor,x,y,z=105):
    actor.set_actor_location(unreal.Vector(x,y,z),True,False)
    p=actor.get_actor_location()
    check(abs(p.x-x)<5 and abs(p.y-y)<5,f"sweep blocked at {p} toward ({x},{y})")
def aim_at(pawn,pc,target,offset=0):
    cam=pawn.get_component_by_class(unreal.CameraComponent)
    p=target.get_actor_location()
    pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(cam.get_world_location(),unreal.Vector(p.x,p.y,p.z+offset)))
def tick(dt):
    global state,start,pawn,pc,targets,doors,relay,mission,energy,robot,scout,terminal,field,service_panel,last,last_report,cell,checkpoint_relay,checkpoint_robot
    try:
        if state==99:
            if not levels.is_in_play_in_editor():
                unreal.unregister_slate_post_tick_callback(handle)
                unreal.EditorPythonScripting.set_keep_python_script_alive(False)
            return
        if time.monotonic()>deadline:raise RuntimeError(f"timeout stage={state}: {last}")
        world=editor.get_game_world()
        if not world:return
        if state!=0 and pawn.is_defeated():raise RuntimeError(f"player defeated at stage {state}")
        if state==0:
            pawn=unreal.GameplayStatics.get_player_pawn(world,0)
            pc=unreal.GameplayStatics.get_player_controller(world,0)
            if not pawn or not pc:return
            if not route(world,(-1450,0,40),(550,-300,40)):return
            check(not route(world,(820,0,40),(1050,0,40)),"closed first gate navmesh bypass")
            targets={a.get_actor_label():a for a in unreal.GameplayStatics.get_all_actors_of_class(world,target_cls)}
            doors={a.get_actor_label():a for a in unreal.GameplayStatics.get_all_actors_of_class(world,door_cls)}
            relays={a.get_actor_label():a for a in unreal.GameplayStatics.get_all_actors_of_class(world,relay_cls)}
            check("CheckpointGate" in doors and "CheckpointRelay" in relays and "CheckpointGuard" in targets,"DEFECT_EXPANSION_RED: checkpoint missing")
            relay=relays["SectorRelay"];checkpoint_relay=relays["CheckpointRelay"]
            checkpoint_robot=targets["CheckpointRecruit"]
            check("CheckpointTerminal" not in targets,"duplicate checkpoint terminal")
            cell=next((a for a in unreal.GameplayStatics.get_all_actors_of_class(world,cell_cls) if a.get_actor_label()=="SupplyCell"),None)
            check(cell is not None and not cell.is_collected(),"optional cell missing")
            check(targets["CheckpointGuard"].is_hostile(),"checkpoint guard not hostile")
            mission=unreal.GameplayStatics.get_all_actors_of_class(world,mission_cls)[0]
            energy=pawn.get_editor_property("implant_energy")
            robot=targets["SectorRecruit"];scout=targets["SectorScout"];terminal=targets["SectorTerminal"]
            field=targets["SectorFieldSwitch"];service_panel=targets["SectorServicePanel"]
            check(mission.get_completed_count()==0,"initial objective count")
            check(targets["SectorGuard"].is_hostile() and targets["MaintenanceGuard"].is_hostile(),"guard configuration")
            unreal.SystemLibrary.execute_console_command(world,"Shot")
            sweep(pawn,-400,0)
            check(robot.apply_weakening() and robot.apply_weakening() and energy.try_capture(robot),"could not recruit")
            if MODE=="relay":
                sweep(pawn,-500,-350);sweep(pawn,-500,-1050)
                state=20;start=time.monotonic()
            else:
                sweep(pawn,-400,-300);sweep(pawn,550,-300)
                state=1;start=time.monotonic()
        elif state==20 and time.monotonic()-start>.5:
            check(cell.is_collected() and energy.get_energy()>95,"optional energy cell did not restore")
            sweep(pawn,-500,-350);sweep(pawn,-400,-300);sweep(pawn,550,-300)
            state=1;start=time.monotonic()
        elif state==1 and time.monotonic()-start>.55:
            # With all robots hostile, neutralize the remaining security threats before stopping to interact.
            for name in ("SectorGuard","SectorReserve"):
                neutralize(world,name)
            if MODE=="relay":
                aim_at(pawn,pc,relay,5)
                state=2;start=time.monotonic()
            else:
                sweep(pawn,780,-300);sweep(pawn,780,250)
                aim_at(pawn,pc,terminal)
                state=3;start=time.monotonic()
        elif state==2 and time.monotonic()-start>.4:
            check(pawn.get_aimed_relay()==relay,"real sector relay not aimed")
            before=energy.get_energy()
            pawn.command_ally()
            check(relay.has_assignment() and energy.get_energy()==before,"free assignment failed")
            state=4;start=time.monotonic();last_report=start
        elif state==3:
            if energy.try_capture(terminal):
                state=4;start=time.monotonic();last_report=start
            elif time.monotonic()-start>10:raise RuntimeError("terminal capture failed")
        elif state==4:
            last=f"first gate {doors['SecurityGate'].get_editor_property('open')} relay {relay.is_activated()} assigned={relay.has_assignment()} robot={robot.get_actor_location()} player={pawn.get_actor_location()}"
            if time.monotonic()-last_report>2:
                unreal.log("DEFECT_SECTOR_ROUTE_STATUS: "+last);last_report=time.monotonic()
                if last_report-start<3.5:unreal.SystemLibrary.execute_console_command(world,"Shot")
            if time.monotonic()-start>20:raise RuntimeError("gate did not open: "+last)
            if doors["SecurityGate"].get_editor_property("open"):
                check(mission.get_completed_count()==2,"first gate objective")
                if MODE=="relay":
                    check(relay.is_activated() and not terminal.get_editor_property("is_captured"),"alternate route captured terminal")
                    pawn.recall_allies()
                    sweep(pawn,550,-210);sweep(pawn,820,-210)
                else:
                    check(terminal.get_editor_property("is_captured") and not relay.is_activated(),"ordinary route failed")
                sweep(pawn,820,0);sweep(pawn,1050,0)
                neutralize(world,"MaintenanceGuard")
                sweep(pawn,1050,-400);sweep(pawn,1270,-400)
                pawn.set_actor_location(unreal.Vector(1520,-400,105),True,False)
                check(pawn.get_actor_location().x<1370,"body entered low channel")
                sweep(pawn,1270,-400);sweep(pawn,1050,-400)
                state=5;start=time.monotonic()
        elif state==5:
            if energy.try_capture(scout):
                sweep(scout,1280,-200,42);sweep(scout,1280,-400,42);sweep(scout,1550,-400,42)
                scout.set_actor_rotation(unreal.Rotator(0,0,0),True)
                check(scout.try_activate_panel(),"real service activation failed")
                check(mission.get_completed_count()==3,"panel objective")
                state=6;start=time.monotonic()
            elif time.monotonic()-start>12:raise RuntimeError("scout energy did not recover")
        elif state==6 and doors["MaintenanceGate"].get_editor_property("open"):
            sweep(pawn,1270,-150);sweep(pawn,1970,-150);sweep(pawn,1970,0);sweep(pawn,2220,0)
            sweep(pawn,3000,0)
            pawn.set_actor_location(unreal.Vector(3500,0,105),True,False)
            check(pawn.get_actor_location().x<3200,"could skip the corner wall")
            sweep(pawn,3000,0);sweep(pawn,3000,700);sweep(pawn,3650,700)
            pawn.set_actor_location(unreal.Vector(4100,700,105),True,False)
            check(pawn.get_actor_location().x<3850,"closed field did not block")
            sweep(pawn,3650,700)
            aim_at(pawn,pc,field)
            unreal.SystemLibrary.execute_console_command(world,"Shot")
            state=7;start=time.monotonic()
        elif state==7:
            if energy.try_capture(field):
                sweep(pawn,4380,700)
                state=21;start=time.monotonic()
            elif time.monotonic()-start>12:raise RuntimeError("field energy did not recover")
        elif state==21 and time.monotonic()-start>.3:
            check(not mission.is_complete(),"old exit still completes mission")
            neutralize(world,"CheckpointGuard")
            if MODE=="relay":
                neutralize(world,"CheckpointRecruit")
                state=27
            else:
                check(checkpoint_robot.apply_weakening() and checkpoint_robot.apply_weakening(),"checkpoint recruit weakening")
                state=26
        elif state==26:
            # Wait at the safe side of the checkpoint, not beside an attacking robot.
            if energy.try_capture(checkpoint_robot):
                state=27
        elif state==27:
            sweep(pawn,4600,700);sweep(pawn,4600,420);sweep(pawn,5350,420);sweep(pawn,5350,700)
            pawn.set_actor_location(unreal.Vector(6100,700,105),True,False)
            check(pawn.get_actor_location().x<5800,"checkpoint door not blocking")
            pawn.set_actor_location(unreal.Vector(6100,700,105),False,True)
            state=25;start=time.monotonic()
        elif state==25 and time.monotonic()-start>.35:
            check(not mission.is_complete(),"closed final gate allowed completion")
            pawn.set_actor_location(unreal.Vector(5350,700,105),False,True)
            aim_at(pawn,pc,checkpoint_relay,5)
            state=22;start=time.monotonic()
        elif state==22 and time.monotonic()-start>.35:
            if MODE=="relay":
                check(pawn.get_aimed_relay()==checkpoint_relay,"checkpoint manual aim")
                before=energy.get_energy();pawn.capture_input()
                if checkpoint_relay.is_activated():
                    check(abs(energy.get_energy()-(before-40))<.01,"checkpoint manual cost")
                    state=24;start=time.monotonic()
            else:
                check(not checkpoint_robot.is_hostile(),"checkpoint robot was not captured")
                aim_at(pawn,pc,checkpoint_relay,5)
                state=23;start=time.monotonic()
        elif state==23 and time.monotonic()-start>.35:
            check(pawn.get_aimed_relay()==checkpoint_relay,"checkpoint relay not aimed")
            before=energy.get_energy()
            pawn.command_ally()
            check(checkpoint_relay.has_assignment() and energy.get_energy()==before,"checkpoint ally assignment")
            state=24;start=time.monotonic()
        elif state==24:
            if doors["CheckpointGate"].get_editor_property("open"):
                check(checkpoint_relay.is_activated(),"checkpoint must be opened by its relay")
                sweep(pawn,5700,700);sweep(pawn,6100,700)
                state=8;start=time.monotonic()
            elif time.monotonic()-start>18:raise RuntimeError("checkpoint gate did not open")
        elif state==8 and time.monotonic()-start>.65:
            check(mission.is_complete() and mission.get_completed_count()==4 and not pawn.is_defeated(),"evacuation not complete")
            check(cell.is_collected()==(MODE=="relay"),"optional cell required or not collected")
            check(terminal.get_editor_property("is_captured")==(MODE=="terminal"),"wrong choice recorded")
            unreal.SystemLibrary.execute_console_command(world,"Shot")
            state=9;start=time.monotonic()
        elif state==9 and time.monotonic()-start>.5:
            finish(True,"original routes, optional cell, new checkpoint alternatives, full mission")
    except Exception as exc:finish(False,repr(exc))
handle=unreal.register_slate_post_tick_callback(tick)
