"""Real PIE scenario: a hostile lab robot, cover, allegiance, defeat, and replay."""
import time
import unreal
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if not levels.load_level("/Game/Defect/Maps/Lvl_CaptureLab"):
    raise RuntimeError("Could not load lab")
robot_cls=unreal.load_class(None,"/Script/DEFECT.DefectRobot")
objective_cls=unreal.load_class(None,"/Script/DEFECT.DefectLabObjective")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
levels.editor_request_begin_play()
state=0
hard_deadline=time.monotonic()+65
def check(ok,message):
    if not ok: raise RuntimeError(message)
def finish(ok,message):
    global state
    (unreal.log if ok else unreal.log_error)(("DEFECT_THREAT_PIE_VERIFIED: " if ok else "DEFECT_THREAT_PIE_FAILED: ")+message)
    levels.editor_request_end_play()
    state=99
def place(actor,x,y,z):
    actor.set_actor_location(unreal.Vector(x,y,z),False,True)
def robots(world):
    return {r.get_actor_label():r for r in unreal.GameplayStatics.get_all_actors_of_class(world,robot_cls)}
def distance(a,b):
    p=a.get_actor_location();q=b.get_actor_location()
    return ((p.x-q.x)**2+(p.y-q.y)**2)**0.5
def tick(dt):
    global state, start, health, pawn, pc, enemy, initial_distance, old_health, old_pawn, mission
    try:
        if state==99:
            if not levels.is_in_play_in_editor():
                unreal.unregister_slate_post_tick_callback(handle)
                unreal.EditorPythonScripting.set_keep_python_script_alive(False)
            return
        if time.monotonic()>hard_deadline: raise RuntimeError("Timed out at stage "+str(state))
        world=editor.get_game_world()
        if not world: return
        if state==0:
            pawn=unreal.GameplayStatics.get_player_pawn(world,0)
            pc=unreal.GameplayStatics.get_player_controller(world,0)
            if not pawn or not pc: return
            check(hasattr(pawn,"is_defeated"),"DEFECT_THREAT_RED: health/defeat is missing")
            health=pawn.get_editor_property("health")
            targets=robots(world)
            enemy=targets["CaptureRobot_D"]
            check(enemy.is_hostile() and not targets["CaptureTarget_A"].is_hostile(),"one designated hostile")
            check(health.get_health()==100 and not health.apply_damage(-10),"initial health and invalid damage")
            place(enemy,-30,350,100)
            place(pawn,400,350,105)
            initial_distance=distance(enemy,pawn)
            state=1;start=time.monotonic()
        elif state==1 and time.monotonic()-start>0.55:
            check(distance(enemy,pawn)<initial_distance-30,"hostile did not approach")
            check(health.get_health()==100,"damage dealt from too far away")
            state=2; start=time.monotonic()
        elif state==2:
            if health.get_health()<100:
                check(health.get_health()==85,"first hit must deal 15, not stacked")
                old_health=health.get_health()
                state=3;start=time.monotonic()
            elif time.monotonic()-start>5: raise RuntimeError("hostile did not damage")
        elif state==3 and time.monotonic()-start>0.35:
            check(health.get_health()==old_health,"damage repeated too quickly")
            # Closed actual field is a solid obstacle between two nearby actors.
            place(enemy,1490,0,100)
            place(pawn,1610,0,105)
            state=4;start=time.monotonic()
        elif state==4 and time.monotonic()-start>1.8:
            check(health.get_health()==old_health,"damage passed through closed field")
            place(enemy,200,350,100)
            place(pawn,330,350,105)
            check(enemy.apply_weakening() and enemy.apply_weakening(),"weakening")
            check(pawn.get_editor_property("implant_energy").try_capture(enemy),"capture with standard energy")
            check(not enemy.is_hostile(),"captured robot remains hostile")
            state=5;start=time.monotonic()
        elif state==5 and time.monotonic()-start>1.5:
            check(health.get_health()==old_health,"captured ally caused damage")
            old_pawn=pawn
            pc.toggle_trial_pause();pc.restart_trial()
            state=6;start=time.monotonic()
        elif state==6 and time.monotonic()-start>1:
            pawn=unreal.GameplayStatics.get_player_pawn(world,0)
            if not pawn or pawn==old_pawn:return
            pc=unreal.GameplayStatics.get_player_controller(world,0)
            health=pawn.get_editor_property("health")
            enemy=robots(world)["CaptureRobot_D"]
            check(health.get_health()==100 and enemy.is_hostile(),"restart resets health and allegiance")
            check(health.apply_damage(85),"prepare low health")
            place(enemy,200,350,100);place(pawn,330,350,105)
            state=7;start=time.monotonic()
        elif state==7:
            if pawn.is_defeated():
                check(health.get_health()==0,"health must clamp to zero")
                check(not health.apply_damage(10),"further damage must be rejected")
                check(unreal.GameplayStatics.is_game_paused(world),"defeat must pause gameplay")
                check(pc.can_leave_trial(),"defeat must allow replay and exit")
                pc.toggle_trial_pause()
                check(unreal.GameplayStatics.is_game_paused(world),"defeat must not resume")
                mission=unreal.GameplayStatics.get_all_actors_of_class(world,objective_cls)[0]
                check(not mission.is_complete(),"defeat must not count as victory")
                unreal.SystemLibrary.execute_console_command(world,"Shot")
                old_pawn=pawn;state=8;start=time.monotonic()
            elif time.monotonic()-start>5: raise RuntimeError("lethal hit did not defeat player")
        elif state==8 and time.monotonic()-start>0.75:
            pc.restart_trial();state=9;start=time.monotonic()
        elif state==9 and time.monotonic()-start>1:
            pawn=unreal.GameplayStatics.get_player_pawn(world,0)
            if not pawn or pawn==old_pawn:return
            health=pawn.get_editor_property("health")
            check(health.get_health()==100 and not pawn.is_defeated(),"replay resets defeat")
            check(not unreal.GameplayStatics.is_game_paused(world),"replay unpauses")
            finish(True,"approach, damage cooldown, wall protection, capture removes threat, lethal hit, defeat and restart")
    except Exception as exc:finish(False,repr(exc))
handle=unreal.register_slate_post_tick_callback(tick)
