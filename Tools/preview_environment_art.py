"""Real gameplay screenshots of all campaign maps after commercial-style environment art pass."""
import time,unreal
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
MAPS=[
("Lvl_Sector01",[((-1370,0,105),(-900,0,180),"entry"),((-810,0,105),(720,100,160),"security"),((1025,-50,105),(1590,-400,160),"maintenance"),((3380,700,105),(3850,700,155),"field")]),
("Lvl_Sector02_Power",[((-630,0,105),(500,0,150),"power_hub"),((300,-500,105),(350,-950,140),"security_branch"),((-480,560,105),(0,800,140),"service_branch")]),
("Lvl_Sector03_Core",[((-530,0,105),(500,0,160),"core"),((-480,400,105),(1000,0,175),"core_side")])]
map_index=0;view_index=0;phase=0;deadline=time.monotonic()+90
def open_map():
    if not levels.load_level("/Game/Defect/Maps/"+MAPS[map_index][0]):raise RuntimeError("load failed")
    levels.editor_request_begin_play()
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
open_map()
def tick(dt):
    global map_index,view_index,phase,start
    try:
        if phase==7:
            if not levels.is_in_play_in_editor():
                unreal.unregister_slate_post_tick_callback(handle);unreal.EditorPythonScripting.set_keep_python_script_alive(False)
            return
        if time.monotonic()>deadline:raise RuntimeError("preview timeout")
        if phase==4:
            if not levels.is_in_play_in_editor():
                map_index+=1;view_index=0
                if map_index==len(MAPS):
                    unreal.log("DEFECT_ENV_PREVIEW_VERIFIED: nine real views from three maps")
                    phase=7;return
                open_map();phase=0
            return
        world=editor.get_game_world()
        if not world:return
        pawn=unreal.GameplayStatics.get_player_pawn(world,0);pc=unreal.GameplayStatics.get_player_controller(world,0)
        if not pawn or not pc:return
        if phase==0:
            pos,target,label=MAPS[map_index][1][view_index]
            pawn.set_actor_location(unreal.Vector(*pos),False,True)
            camera=pawn.get_component_by_class(unreal.CameraComponent)
            pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(camera.get_world_location(),unreal.Vector(*target)))
            start=time.monotonic();phase=1
        elif phase==1 and time.monotonic()-start>1.0:
            unreal.log("DEFECT_ENV_PREVIEW: "+MAPS[map_index][1][view_index][2])
            unreal.SystemLibrary.execute_console_command(world,"Shot")
            start=time.monotonic();phase=2
        elif phase==2 and time.monotonic()-start>.55:
            view_index+=1
            if view_index==len(MAPS[map_index][1]):
                levels.editor_request_end_play();phase=4
            else:phase=0
    except Exception as ex:
        unreal.log_error("DEFECT_ENV_PREVIEW_FAILED: "+repr(ex));levels.editor_request_end_play();phase=7
handle=unreal.register_slate_post_tick_callback(tick)
