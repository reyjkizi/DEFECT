"""Check campaign allegiance, real attack, capture removes danger, and restart."""
import os,time,unreal
mode=os.environ.get("DEFECT_HOSTILE_SECTOR","01")
map_name="Lvl_Sector01" if mode=="01" else "Lvl_Sector02_Power"
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if not levels.load_level("/Game/Defect/Maps/"+map_name):raise RuntimeError("Load sector failed")
robot_cls=unreal.load_class(None,"/Script/DEFECT.DefectRobot")
scout_cls=unreal.load_class(None,"/Script/DEFECT.DefectScout")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
levels.editor_request_begin_play()
state=0;deadline=time.monotonic()+40
def check(ok,msg):
    if not ok:raise RuntimeError(msg)
def finish(ok,msg):
    global state
    (unreal.log if ok else unreal.log_error)(("DEFECT_HOSTILE_PIE_VERIFIED: " if ok else "DEFECT_HOSTILE_PIE_FAILED: ")+mode+" | "+msg)
    levels.editor_request_end_play();state=99
def tick(dt):
    global state,start,pawn,pc,health,enemy,old_hp,old_pawn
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
            pawn=unreal.GameplayStatics.get_player_pawn(world,0)
            pc=unreal.GameplayStatics.get_player_controller(world,0)
            if not pawn or not pc:return
            robots={r.get_actor_label():r for r in unreal.GameplayStatics.get_all_actors_of_class(world,robot_cls)}
            expected=6 if mode=="01" else 2
            check(len(robots)==expected and all(r.is_hostile() for r in robots.values()),
                  "all ordinary robots must start hostile; neutral="+str([k for k,r in robots.items() if not r.is_hostile()]))
            check(len(unreal.GameplayStatics.get_all_actors_of_class(world,scout_cls))==1,"scout remains available")
            enemy=robots["SectorRecruit" if mode=="01" else "PowerRecruit"]
            health=pawn.get_editor_property("health")
            check(health.get_health()==100,"initial health")
            pos=enemy.get_actor_location()
            pawn.set_actor_location(unreal.Vector(pos.x-220,pos.y,105),False,True)
            state=1;start=time.monotonic()
        elif state==1:
            if health.get_health()<100:
                check(health.get_health()==85,"first hostile strike must deal 15")
                old_hp=health.get_health()
                check(enemy.apply_weakening() and enemy.apply_weakening(),"weaken")
                check(pawn.get_editor_property("implant_energy").try_capture(enemy),"capture")
                check(not enemy.is_hostile(),"captured robot still hostile")
                enemy.set_holding_position(True)
                state=2;start=time.monotonic()
            elif time.monotonic()-start>5:raise RuntimeError("recruit did not attack")
        elif state==2 and time.monotonic()-start>1.55:
            check(health.get_health()==old_hp,"captured ally still attacks")
            old_pawn=pawn;pc.toggle_trial_pause();pc.restart_trial()
            state=3;start=time.monotonic()
        elif state==3 and time.monotonic()-start>.65:
            pawn=unreal.GameplayStatics.get_player_pawn(world,0)
            if not pawn or pawn==old_pawn:return
            robots=unreal.GameplayStatics.get_all_actors_of_class(world,robot_cls)
            check(robots and all(r.is_hostile() for r in robots),"restart must restore hostility")
            check(pawn.get_editor_property("health").get_health()==100,"restart health")
            finish(True,"all ordinary robots hostile, attack deals damage, captured ally stops, restart resets")
    except Exception as ex:finish(False,repr(ex))
handle=unreal.register_slate_post_tick_callback(tick)