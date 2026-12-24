"""Capture four stable, real PIE views of Sector01 for visual blockout QA."""
import time
import unreal
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if not levels.load_level("/Game/Defect/Maps/Lvl_Sector01"):raise RuntimeError("Cannot load sector")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
levels.editor_request_begin_play()
views=[
    ((-1450,0,105),(-900,0,185),"entry"),
    ((-810,0,105),(720,100,175),"security"),
    ((1025,-50,105),(1590,-400,160),"maintenance"),
    ((3380,700,105),(3850,700,155),"power"),
    ((-500,-760,105),(-500,-1050,120),"supply"),
    ((4580,700,105),(5500,700,175),"checkpoint"),
    ((5350,700,105),(5800,700,175),"transfer_gate"),
]
index=0
phase=0
deadline=time.monotonic()+50
def stop():
    global phase
    levels.editor_request_end_play();phase=3
def tick(dt):
    global index,phase,start
    try:
        if phase==3:
            if not levels.is_in_play_in_editor():
                unreal.unregister_slate_post_tick_callback(handle)
                unreal.EditorPythonScripting.set_keep_python_script_alive(False)
            return
        if time.monotonic()>deadline:raise RuntimeError("visual QA timed out")
        world=editor.get_game_world()
        if not world:return
        pawn=unreal.GameplayStatics.get_player_pawn(world,0)
        pc=unreal.GameplayStatics.get_player_controller(world,0)
        if not pawn or not pc:return
        if phase==0:
            pos,target,name=views[index]
            pawn.set_actor_location(unreal.Vector(*pos),False,True)
            pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(unreal.Vector(*pos),unreal.Vector(*target)))
            start=time.monotonic();phase=1
        elif phase==1 and time.monotonic()-start>1.3:
            unreal.log("DEFECT_SECTOR_PREVIEW: "+views[index][2])
            unreal.SystemLibrary.execute_console_command(world,"Shot")
            start=time.monotonic();phase=2
        elif phase==2 and time.monotonic()-start>.6:
            index+=1
            if index==len(views):stop()
            else:phase=0
    except Exception as exc:
        unreal.log_error("DEFECT_SECTOR_PREVIEW_FAILED: "+repr(exc));stop()
handle=unreal.register_slate_post_tick_callback(tick)
