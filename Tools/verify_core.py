"""Real PIE: core terminal, sealed guard bays, all-hostile guard objective and exit."""
import os,time,unreal
MAP="/Game/Defect/Maps/Lvl_Sector03_Core"
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if not unreal.EditorAssetLibrary.does_asset_exist(MAP):
    raise RuntimeError("DEFECT_CORE_RED: final sector missing")
if not levels.load_level(MAP):raise RuntimeError("Could not load core sector")
def cls(name):return unreal.load_class(None,"/Script/DEFECT."+name)
def check(ok,msg):
    if not ok:raise RuntimeError(msg)
def sweep(x,y):
    pawn.set_actor_location(unreal.Vector(x,y,105),True,False)
    p=pawn.get_actor_location()
    check(abs(p.x-x)<6 and abs(p.y-y)<6,f"blocked {p} toward {x},{y}")
def finish(ok,msg):
    global state
    (unreal.log if ok else unreal.log_error)(("DEFECT_CORE_PIE_VERIFIED: " if ok else "DEFECT_CORE_PIE_FAILED: ")+msg)
    levels.editor_request_end_play();state=99
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
levels.editor_request_begin_play()
state=0;deadline=time.monotonic()+90
mode=os.environ.get("DEFECT_CORE_ROUTE","destroy")
def tick(dt):
    global state,pawn,pc,energy,mission,guards,doors,terminal,start
    try:
        if state==99:
            if not levels.is_in_play_in_editor():
                unreal.unregister_slate_post_tick_callback(handle)
                unreal.EditorPythonScripting.set_keep_python_script_alive(False)
            return
        if time.monotonic()>deadline:raise RuntimeError(f"timeout {state}")
        world=editor.get_game_world()
        if not world:return
        if state==0:
            pawn=unreal.GameplayStatics.get_player_pawn(world,0);pc=unreal.GameplayStatics.get_player_controller(world,0)
            if not pawn or not pc:return
            mission=unreal.GameplayStatics.get_all_actors_of_class(world,cls("DefectLabObjective"))[0]
            guards=unreal.GameplayStatics.get_all_actors_of_class(world,cls("DefectRobot"))
            doors={a.get_actor_label():a for a in unreal.GameplayStatics.get_all_actors_of_class(world,cls("DefectDoor"))}
            terminal=next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world,cls("DefectTarget")) if a.get_actor_label()=="CoreTerminal")
            energy=pawn.get_editor_property("implant_energy")
            check(len(guards)==3 and all(r.is_hostile() for r in guards),"all three hostile")
            check(mission.get_completed_count()==0 and all(not d.is_unlocked() for d in doors.values()),"initial objective and closed doors")
            sweep(-550,0);sweep(-550,460);sweep(-50,460)
            pawn.set_actor_location(unreal.Vector(-50,780,105),True,False)
            check(pawn.get_actor_location().y<620,"closed bay physically passable")
            sweep(-50,460);sweep(-550,460)
            sweep(-550,0)
            cam=pawn.get_component_by_class(unreal.CameraComponent)
            pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(cam.get_world_location(),terminal.get_actor_location()))
            start=time.monotonic();state=1
        elif state==1 and time.monotonic()-start>.25:
            pawn.capture_input()
            check(terminal.get_editor_property("is_captured"),"actual E did not disable core")
            check(energy.get_energy()<61,"core spends energy")
            check(doors["GuardBayNorth"].is_unlocked() and doors["GuardBaySouth"].is_unlocked(),"guard bays not activated")
            check(not doors["CoreExitGate"].is_unlocked(),"exit opens before fight")
            state=2;start=time.monotonic()
        elif state==2 and all(doors[n].get_editor_property("open") for n in ("GuardBayNorth","GuardBaySouth")):
            check(mission.get_completed_count()==1,"core objective count")
            # Once the bay opens, a real hostile robot must leave it to pursue the player.
            sweep(-550,450);sweep(-50,450)
            start=time.monotonic();state=21
        elif state==21:
            south=next(r for r in guards if r.get_actor_label()=="CoreGuard03")
            if south.get_actor_location().y>=640:
                check(time.monotonic()-start<9,"south guard did not leave its open bay")
                return
            sweep(-550,450);sweep(-550,0);sweep(-750,0)
            if mode=="capture":
                r=guards[0]
                check(r.apply_weakening() and r.apply_weakening(),"guard weakening failed")
                state=22
            else:
                for _ in range(4):check(guards[0].apply_weakening(),"destroy first guard")
                state=3
        elif state==22 and energy.try_capture(guards[0]):
            guards[0].set_holding_position(True)
            state=3
        elif state==3 and mission.get_completed_count()==2:
            check(not doors["CoreExitGate"].is_unlocked(),"one guard opens exit")
            for r in guards[1:]:
                if r.is_hostile():
                    for _ in range(4):check(r.apply_weakening(),"destroy remaining guard")
            state=4
        elif state==4 and doors["CoreExitGate"].get_editor_property("open"):
            check(mission.get_completed_count()==3,"all guards resolve encounter")
            check(energy.get_ally_count()==(1 if mode=="capture" else 0),"ally count")
            sweep(-480,0);sweep(-480,350);sweep(800,350);sweep(800,0);sweep(1430,0)
            state=5
        elif state==5 and mission.is_complete():
            check(mission.get_completed_count()==4 and not pawn.is_defeated(),"final result")
            check(unreal.GameplayStatics.is_game_paused(world) and not pc.is_transitioning(),"standalone final pauses")
            pc.restart_trial();state=6
        elif state==6:
            p=unreal.GameplayStatics.get_player_pawn(world,0)
            m=unreal.GameplayStatics.get_all_actors_of_class(world,cls("DefectLabObjective"))[0]
            if p and m!=mission and m.get_completed_count()==0:
                finish(True,mode+" | actual E, sealed bays, guard pursuit, all guards, physical exit, restart")
    except Exception as ex:finish(False,repr(ex))
handle=unreal.register_slate_post_tick_callback(tick)
