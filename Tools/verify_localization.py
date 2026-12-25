"""Verify both languages, runtime signs, paused language switch, restart persistence and real HUD renders."""
import unreal,time
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
maps=["Lvl_Sector01","Lvl_Sector02_Power","Lvl_Sector03_Core","Lvl_CaptureLab"]
idx=0;phase=0;deadline=time.monotonic()+120
original={}
original_language=None
original_sound=None
def check(ok,msg):
    if not ok:raise RuntimeError(msg)
def cls(name):return unreal.load_class(None,"/Script/DEFECT."+name)
def open_map():
    check(levels.load_level("/Game/Defect/Maps/"+maps[idx]),"load "+maps[idx])
    original.clear()
    for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
        if isinstance(a,unreal.TextRenderActor):
            c=a.get_component_by_class(unreal.TextRenderComponent)
            original[a.get_actor_label()]=str(c.get_editor_property("text"))
    unreal.log("DEFECT_LANG_SIGNS: "+maps[idx]+" "+repr(original))
    levels.editor_request_begin_play()
def texts(w):
    return {a.get_actor_label():str(a.get_component_by_class(unreal.TextRenderComponent).get_editor_property("text")) for a in unreal.GameplayStatics.get_all_actors_of_class(w,unreal.TextRenderActor)}
def finish(ok,msg):
    global phase
    (unreal.log if ok else unreal.log_error)(("DEFECT_LANG_VERIFIED: " if ok else "DEFECT_LANG_FAILED: ")+msg)
    if levels.is_in_play_in_editor():levels.editor_request_end_play()
    phase=9
def tick(dt):
    global idx,phase,start,initial,original_language,original_sound
    try:
        if phase==9:
            if not levels.is_in_play_in_editor():
                unreal.unregister_slate_post_tick_callback(handle);unreal.EditorPythonScripting.set_keep_python_script_alive(False)
            return
        check(time.monotonic()<deadline,"timeout")
        if phase==5:
            if not levels.is_in_play_in_editor():
                idx+=1
                if idx==len(maps):finish(True,"English/Russian, all world signs, mission text and menu switch");return
                open_map();phase=0
            return
        w=editor.get_game_world()
        if not w:return
        pc=unreal.GameplayStatics.get_player_controller(w,0)
        pawn=unreal.GameplayStatics.get_player_pawn(w,0)
        if not pc or not pawn:return
        if phase==0:
            check(hasattr(pc,"set_russian_language"),"DEFECT_LANG_RED: runtime language switch missing")
            initial=pc.is_russian_language()
            if idx==0:
                original_language=initial
                original_sound=pc.is_sound_muted()
            session=unreal.GameplayStatics.get_game_instance(w)
            check(session.get_loaded_sound_count()==12,"12 game sound cues must load")
            pc.set_russian_language(False)
            check(texts(w)==original,"English signs changed "+maps[idx])
            mission=unreal.GameplayStatics.get_actor_of_class(w,cls("DefectLabObjective"))
            if mission:check(mission.get_objective_text()==mission.get_objective_text(False) and mission.get_objective_text(False)!=mission.get_objective_text(True),"objective untranslated")
            pc.toggle_trial_pause();check(unreal.GameplayStatics.is_game_paused(w),"pause failed")
            phase=1;start=time.monotonic()
        elif phase==1 and time.monotonic()-start>.6:
            unreal.SystemLibrary.execute_console_command(w,"Shot")
            phase=10;start=time.monotonic()
        elif phase==10 and time.monotonic()-start>.30:
            pc.toggle_language()
            mute=pc.is_sound_muted();pc.toggle_sound()
            check(pc.is_sound_muted()!=mute,"mute switch did not toggle")
            pc.toggle_sound();check(pc.is_sound_muted()==mute,"mute restore")
            check(pc.is_russian_language(),"language did not toggle")
            check(all(any("\u0400"<=ch<="\u04ff" for ch in value) for value in texts(w).values()),"untranslated world sign "+repr(texts(w)))
            check(unreal.GameplayStatics.is_game_paused(w),"language unpaused game")
            phase=2;start=time.monotonic()
        elif phase==2 and time.monotonic()-start>.6:
            unreal.SystemLibrary.execute_console_command(w,"Shot")
            phase=11;start=time.monotonic()
        elif phase==11 and time.monotonic()-start>.30:
            pc.toggle_trial_pause()
            phase=3;start=time.monotonic()
        elif phase==3 and time.monotonic()-start>.6:
            unreal.SystemLibrary.execute_console_command(w,"Shot")
            pc.set_russian_language(False);check(texts(w)==original,"English round-trip broken")
            if idx==0:
                pc.set_russian_language(True);pc.toggle_trial_pause();pc.restart_trial()
                phase=6;start=time.monotonic()
            else:
                pc.set_russian_language(initial)
                levels.editor_request_end_play();phase=5
        elif phase==6 and time.monotonic()-start>2.0:
            check(pc.is_russian_language(),"language reset after restart")
            check(pc.is_sound_muted()==original_sound,"sound reset after restart")
            check(all(any("\u0400"<=ch<="\u04ff" for ch in value) for value in texts(w).values()),"restarted signs untranslated")
            pc.set_russian_language(original_language)
            levels.editor_request_end_play();phase=5
    except Exception as ex:finish(False,repr(ex))
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
open_map()
handle=unreal.register_slate_post_tick_callback(tick)
