"""Real Sector01 PIE: a robot duel diverts danger, slot frees, then a supported ally wins."""
import time,unreal
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if not levels.load_level("/Game/Defect/Maps/Lvl_Sector01"):raise RuntimeError("Load sector failed")
robot_cls=unreal.load_class(None,"/Script/DEFECT.DefectRobot")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
levels.editor_request_begin_play()
state=0;deadline=time.monotonic()+50
def check(ok,msg):
    if not ok:raise RuntimeError(msg)
def finish(ok,msg):
    global state
    (unreal.log if ok else unreal.log_error)(("DEFECT_ALLY_COMBAT_PIE_VERIFIED: " if ok else "DEFECT_ALLY_COMBAT_PIE_FAILED: ")+msg)
    levels.editor_request_end_play();state=99
def place(a,x,y,z=100):
    a.set_actor_location(unreal.Vector(x,y,z),False,True)
def actors(world):
    return {r.get_actor_label():r for r in unreal.GameplayStatics.get_all_actors_of_class(world,robot_cls)}
def setup(world,support=False):
    global pawn,pc,energy,health,ally,enemy
    pawn=unreal.GameplayStatics.get_player_pawn(world,0)
    pc=unreal.GameplayStatics.get_player_controller(world,0)
    if not pawn or not pc:return False
    units=actors(world)
    ally=units["SectorRecruit"];enemy=units["SectorGuard"]
    energy=pawn.get_editor_property("implant_energy");health=pawn.get_editor_property("health")
    place(ally,-650,-350);place(enemy,-530,-350);place(pawn,-850,-350,105)
    check(ally.apply_weakening() and ally.apply_weakening() and energy.try_capture(ally),"capture defender")
    if support:check(enemy.apply_weakening() and enemy.apply_weakening(),"player weakens hostile")
    return True
def tick(dt):
    global state,start,old_pawn,pawn,pc,energy,health,ally,enemy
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
            if not setup(world):return
            state=1;start=time.monotonic()
        elif state==1 and time.monotonic()-start>.35:
            check(ally.is_engaging_enemy(),"ally did not engage")
            check(ally.get_editor_property("integrity")==25 and enemy.get_editor_property("integrity")==70,"real duel damage")
            check(health.get_health()==100,"hostile did not divert from player")
            unreal.SystemLibrary.execute_console_command(world,"Shot")
            state=2;start=time.monotonic()
        elif state==2:
            if "SectorRecruit" not in actors(world):
                check(energy.get_ally_count()==0,"destroyed ally slot not released")
                check(health.get_health()==100,"player was hit during robot duel")
                check(0<enemy.get_editor_property("integrity")<=40,"opponent not left weakened")
                check(energy.try_capture(enemy),"replace ally with weakened opponent")
                check(energy.get_ally_count()==1 and not enemy.is_hostile(),"replacement ally")
                old_pawn=pawn;pc.toggle_trial_pause();pc.restart_trial()
                state=3;start=time.monotonic()
            elif time.monotonic()-start>6:raise RuntimeError("ally not destroyed by hostile")
        elif state==3 and time.monotonic()-start>.6:
            current=unreal.GameplayStatics.get_player_pawn(world,0)
            if not current or current==old_pawn:return
            if not setup(world,True):return
            state=4;start=time.monotonic()
        elif state==4:
            if "SectorGuard" not in actors(world):
                check("SectorRecruit" in actors(world) and energy.get_ally_count()==1,"supported ally did not survive")
                check(health.get_health()==100,"player hurt despite supported ally")
                check(ally.get_editor_property("integrity")>0,"ally integrity")
                state=5;start=time.monotonic()
            elif time.monotonic()-start>5:raise RuntimeError("supported ally did not finish")
        elif state==5 and time.monotonic()-start>.4:
            check(not ally.is_engaging_enemy(),"ally did not return to following")
            finish(True,"real enemy switches to ally, duel kills ally, slot released, weakened enemy captured, supported ally wins and returns")
    except Exception as ex:finish(False,repr(ex))
handle=unreal.register_slate_post_tick_callback(tick)