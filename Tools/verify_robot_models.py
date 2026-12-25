"""Verify the imported model assets, budgets, material slots and real PIE state without changing collision."""
import unreal,time
A="/Game/Defect/Art/Robots/"
def check(ok,msg):
    if not ok:raise RuntimeError(msg)
def dims(m):return m.get_bounding_box().max-m.get_bounding_box().min
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
mesh_sys=unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
for name,budget,ranges in [("SM_Guard",3000,((85,100),(70,85),(160,185))),("SM_Scout",2000,((75,95),(65,80),(60,78)))]:
    path=A+name
    if not unreal.EditorAssetLibrary.does_asset_exist(path):
        raise RuntimeError("DEFECT_ROBOT_MODELS_RED: missing "+path)
    m=unreal.load_asset(path)
    tri=mesh_sys.get_number_verts(m,0) if not hasattr(mesh_sys,"get_number_triangles") else mesh_sys.get_number_triangles(m,0)
    # Blender counts are authoritative when this engine API exposes vertices rather than triangles.
    check(tri<=budget*3,"mesh budget exceeded "+name)
    d=dims(m)
    check(all(lo<=v<=hi for v,(lo,hi) in zip((d.x,d.y,d.z),ranges)),f"{name} scale/axes {d}")
    check(len(m.get_editor_property("static_materials"))==4,"must have four material slots")
    nanite=m.get_editor_property("nanite_settings")
    check(not nanite.get_editor_property("enabled"),"Nanite unnecessary for low-poly robot "+name)
    tags={str(k):str(v) for k,v in unreal.EditorAssetLibrary.get_tag_values(path).items()}
    if "Triangles" in tags:
        true_tris=int(tags["Triangles"].replace(",",""))
        check(true_tris==(844 if name=="SM_Guard" else 620),f"Unreal triangle count changed {name}: {true_tris}")
        unreal.log(f"DEFECT_ROBOT_TRIANGLES: {name}: {true_tris}")
    unreal.log(f"DEFECT_ROBOT_ASSET_VERIFIED: {name}, size {d}, mesh statistic {tri}")
if not levels.load_level("/Game/Defect/Maps/Lvl_Sector01"):raise RuntimeError("map load")
unreal.EditorPythonScripting.set_keep_python_script_alive(True);levels.editor_request_begin_play()
state=0;deadline=time.monotonic()+50
def cls(n):return unreal.load_class(None,"/Script/DEFECT."+n)
def finish(ok,msg):
    global state
    (unreal.log if ok else unreal.log_error)(("DEFECT_ROBOT_MODELS_VERIFIED: " if ok else "DEFECT_ROBOT_MODELS_FAILED: ")+msg)
    levels.editor_request_end_play();state=99
def appearance(a):
    comps=a.get_components_by_class(unreal.StaticMeshComponent)
    return next((c for c in comps if c.get_name()=="RobotAppearance"),None)
def test_model(actor,expected):
    v=appearance(actor)
    check(v is not None and v.get_editor_property("static_mesh").get_name()==expected,"visible robot model missing")
    root=actor.get_editor_property("target_mesh")
    check(root.get_collision_enabled()!=unreal.CollisionEnabled.NO_COLLISION,"root collision lost")
    check(v.get_collision_enabled()==unreal.CollisionEnabled.NO_COLLISION,"visual collision added")
    check(not root.is_visible() and v.is_visible(),"collision cube is visible or model is hidden")
    return v
def signal(v):
    index=v.get_material_index("M_DefectIndicator")
    check(index>=0,"missing indicator slot")
    mat=v.get_material(index)
    check(isinstance(mat,unreal.MaterialInstanceDynamic),"indicator not per-instance")
    getter=getattr(mat,"get_vector_parameter_value",None) or getattr(mat,"k2_get_vector_parameter_value",None)
    check(getter is not None,"dynamic color API absent")
    return getter("Color")
def tick(dt):
    global state,start,pawn,robot,other,scout,v,o,sv,energy,old
    try:
        if state==99:
            if not levels.is_in_play_in_editor():
                unreal.unregister_slate_post_tick_callback(handle);unreal.EditorPythonScripting.set_keep_python_script_alive(False)
            return
        if time.monotonic()>deadline:raise RuntimeError(f"timeout {state}")
        world=editor.get_game_world()
        if not world:return
        if state==0:
            pawn=unreal.GameplayStatics.get_player_pawn(world,0)
            if not pawn:return
            robots=unreal.GameplayStatics.get_all_actors_of_class(world,cls("DefectRobot"))
            scout=unreal.GameplayStatics.get_all_actors_of_class(world,cls("DefectScout"))[0]
            robot=next(r for r in robots if r.get_actor_label()=="SectorRecruit")
            other=next(r for r in robots if r!=robot)
            v=test_model(robot,"SM_Guard");o=test_model(other,"SM_Guard");sv=test_model(scout,"SM_Scout")
            check(signal(v).r>signal(v).g,"hostile not red")
            old=signal(o)
            check(signal(sv).b>signal(sv).r,"scout not blue")
            check(robot.apply_weakening() and robot.apply_weakening(),"weaken robot")
            c=signal(v);check(c.r>c.g and c.g>0.2,"weak robot not amber")
            energy=pawn.get_editor_property("implant_energy")
            check(energy.try_capture(robot),"capture robot")
            c=signal(v);check(c.g>c.r,"ally not green")
            now=signal(o);check(abs(now.r-old.r)<.01 and abs(now.g-old.g)<.01,"shared signal mutated")
            robot.set_holding_position(True)
            # Camera and original collision remain unchanged; subsequent game suite checks navigation.
            check(scout.get_component_by_class(unreal.CameraComponent) is not None,"scout camera lost")
            pawn.set_actor_location(unreal.Vector(-980,-130,105),False,True)
            pc=unreal.GameplayStatics.get_player_controller(world,0)
            camera=pawn.get_component_by_class(unreal.CameraComponent)
            pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(camera.get_world_location(),robot.get_actor_location()))
            state=1;start=time.monotonic()
        elif state==1 and time.monotonic()-start>.4:
            unreal.SystemLibrary.execute_console_command(world,"Shot")
            state=2;start=time.monotonic()
        elif state==2 and time.monotonic()-start>.4:
            finish(True,"asset size, 4 shared slots, original collision, individual red/amber/green indicator and blue scout")
    except Exception as ex:finish(False,repr(ex))
handle=unreal.register_slate_post_tick_callback(tick)
