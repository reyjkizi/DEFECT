"""PIE verify the power sector: either branch order, real pickup and actual gate/field passage."""
import os,time,unreal
MAP="/Game/Defect/Maps/Lvl_Sector02_Power"
order=["A","B"] if os.environ.get("DEFECT_POWER_ORDER","A_FIRST")=="A_FIRST" else ["B","A"]
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if not unreal.EditorAssetLibrary.does_asset_exist(MAP):raise RuntimeError("DEFECT_POWER_RED: power sector missing")
if not levels.load_level(MAP):raise RuntimeError("Could not load power sector")
target_cls=unreal.load_class(None,"/Script/DEFECT.DefectTarget")
grid_cls=unreal.load_class(None,"/Script/DEFECT.DefectPowerGrid")
cell_cls=unreal.load_class(None,"/Script/DEFECT.DefectEnergyCell")
door_cls=unreal.load_class(None,"/Script/DEFECT.DefectDoor")
mission_cls=unreal.load_class(None,"/Script/DEFECT.DefectLabObjective")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
levels.editor_request_begin_play()
state=0;index=0;deadline=time.monotonic()+90
last="waiting"
def check(ok,message):
    if not ok:raise RuntimeError(message)
def sweep(actor,x,y,z=105):
    actor.set_actor_location(unreal.Vector(x,y,z),True,False)
    p=actor.get_actor_location()
    check(abs(p.x-x)<5 and abs(p.y-y)<5,f"sweep blocked at {p} toward ({x},{y})")
def finish(ok,message):
    global state
    (unreal.log if ok else unreal.log_error)(("DEFECT_POWER_PIE_VERIFIED: " if ok else "DEFECT_POWER_PIE_FAILED: ")+"/".join(order)+" | "+message)
    levels.editor_request_end_play()
    state=99
def route(world,a,b):
    p=unreal.NavigationSystemV1.find_path_to_location_synchronously(world,unreal.Vector(*a),unreal.Vector(*b))
    return p and p.is_valid() and not p.is_partial()
def begin_branch():
    global state,start
    if order[index]=="A":
        sweep(pawn,0,0);sweep(pawn,0,-500);sweep(pawn,300,-500);sweep(pawn,300,-800)
        state=4;start=time.monotonic()
    else:
        sweep(pawn,0,0);sweep(pawn,0,450);sweep(pawn,-400,450);sweep(pawn,-400,800)
        pawn.set_actor_location(unreal.Vector(0,800,105),True,False)
        check(pawn.get_actor_location().x<-200,"body entered scout channel")
        sweep(pawn,-400,800);sweep(pawn,-480,800)
        state=5;start=time.monotonic()
def next_branch():
    global index,state,start
    check(grid.get_powered_count()==index+1,"power count not matching completed branch")
    check(mission.get_completed_count()==index+2,"objective count")
    if index==0:check(not gate.is_unlocked(),"one node opened power gate prematurely")
    if order[index]=="A":
        sweep(pawn,300,-500);sweep(pawn,0,-500);sweep(pawn,0,0)
    else:
        sweep(pawn,-480,450);sweep(pawn,0,450);sweep(pawn,0,0)
    index+=1
    if index<2:begin_branch()
    else:state=6;start=time.monotonic()
def tick(dt):
    global state,index,start,last,pawn,pc,energy,grid,cell,gate,mission,targets,node_a,node_b,scout,field
    try:
        if state==99:
            if not levels.is_in_play_in_editor():
                unreal.unregister_slate_post_tick_callback(handle)
                unreal.EditorPythonScripting.set_keep_python_script_alive(False)
            return
        if time.monotonic()>deadline:raise RuntimeError(f"timeout {state} {last}")
        world=editor.get_game_world()
        if not world:return
        if state==0:
            pawn=unreal.GameplayStatics.get_player_pawn(world,0)
            pc=unreal.GameplayStatics.get_player_controller(world,0)
            if not pawn or not pc:return
            if not route(world,(-1100,0,40),(0,-600,40)):return
            check(route(world,(-1100,0,40),(0,600,40)),"second branch unreachable")
            check(not route(world,(500,0,40),(800,0,40)),"closed power gate has nav bypass")
            targets={a.get_actor_label():a for a in unreal.GameplayStatics.get_all_actors_of_class(world,target_cls)}
            grid=unreal.GameplayStatics.get_all_actors_of_class(world,grid_cls)[0]
            cell=unreal.GameplayStatics.get_all_actors_of_class(world,cell_cls)[0]
            gate=unreal.GameplayStatics.get_all_actors_of_class(world,door_cls)[0]
            mission=unreal.GameplayStatics.get_all_actors_of_class(world,mission_cls)[0]
            energy=pawn.get_editor_property("implant_energy")
            node_a=targets["PowerNodeA"];node_b=targets["PowerNodeB"];scout=targets["PowerScout"];field=targets["PowerFieldSwitch"]
            check(grid.get_powered_count()==0 and mission.get_completed_count()==0,"initial objectives")
            sweep(pawn,300,0)
            state=1;start=time.monotonic()
        elif state==1 and time.monotonic()-start>.6:
            check(not cell.is_collected() and energy.get_energy()==100,"full energy consumed cell")
            sweep(pawn,-320,0)
            robot=targets["PowerRecruit"]
            check(robot.apply_weakening() and robot.apply_weakening() and energy.try_capture(robot),"recruit")
            robot.set_holding_position(True)
            check(energy.get_energy()==60,"standard capture cost")
            sweep(pawn,300,0)
            state=2;start=time.monotonic()
        elif state==2 and time.monotonic()-start>.6:
            check(cell.is_collected() and energy.get_energy()==100,"actual cell did not restore 40")
            check(mission.get_completed_count()==1,"neutralization goal")
            begin_branch()
        elif state==4:
            if energy.try_capture(node_a):
                check(node_a.get_editor_property("is_captured"),"A not activated")
                next_branch()
            elif time.monotonic()-start>12:raise RuntimeError("A node capture energy")
        elif state==5:
            if energy.try_capture(scout):
                sweep(scout,-280,650,42);sweep(scout,-280,800,42);sweep(scout,0,800,42)
                scout.set_actor_rotation(unreal.Rotator(0,0,0),True)
                check(scout.try_activate_panel() and node_b.get_editor_property("is_captured"),"B scout activation")
                next_branch()
            elif time.monotonic()-start>12:raise RuntimeError("scout energy")
        elif state==6:
            if gate.get_editor_property("open"):
                check(grid.get_powered_count()==2 and grid.is_powered(),"grid not fully powered")
                check(cell.is_collected(),"cell reset without restart")
                sweep(pawn,800,0);sweep(pawn,900,0)
                pawn.set_actor_location(unreal.Vector(1200,0,105),True,False)
                check(pawn.get_actor_location().x<1050,"closed field did not block")
                sweep(pawn,900,0)
                state=7;start=time.monotonic()
            elif time.monotonic()-start>5:raise RuntimeError("two nodes did not open gate")
        elif state==7:
            if energy.try_capture(field):
                sweep(pawn,1370,0)
                state=8;start=time.monotonic()
            elif time.monotonic()-start>12:raise RuntimeError("field energy")
        elif state==8 and time.monotonic()-start>.7:
            check(mission.is_complete() and mission.get_completed_count()==4,"mission not complete")
            check(not pawn.is_defeated() and cell.is_collected(),"successful state")
            check(unreal.GameplayStatics.is_game_paused(world) and not pc.is_transitioning(),"standalone Sector02 must not travel to core")
            finish(True,"real energy cell, two independent nodes, closed gate, field, evacuation")
    except Exception as exc:finish(False,repr(exc))
handle=unreal.register_slate_post_tick_callback(tick)
