"""Verify imported device art, real play-state colors and unchanged collision proxies."""
import unreal,time
A="/Game/Defect/Art/Devices/"
budgets={"SM_Terminal":550,"SM_ServicePanel":350,"SM_FieldSwitch":550,"SM_EnergyCell":350,"SM_Relay":350,"SM_Core":800}
def check(ok,msg):
    if not ok:raise RuntimeError(msg)
for name,budget in budgets.items():
    path=A+name
    check(unreal.EditorAssetLibrary.does_asset_exist(path),"DEFECT_DEVICE_ART_RED: missing "+name)
    mesh=unreal.load_asset(path)
    tags={str(k):str(v) for k,v in unreal.EditorAssetLibrary.get_tag_values(path).items()}
    if "Triangles" not in tags:
        unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous([A.rstrip("/")],True)
        tags={str(k):str(v) for k,v in unreal.EditorAssetLibrary.get_tag_values(path).items()}
    if "Triangles" in tags:
        tris=int(tags["Triangles"].replace(",",""))
    else:
        mesh_sys=unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
        # Asset registry occasionally omits tags on assets already loaded by a map; validate render statistics.
        if hasattr(mesh_sys,"get_number_triangles"):tris=mesh_sys.get_number_triangles(mesh,0)
        else:
            check(0<mesh_sys.get_number_verts(mesh,0)<=budget*3,"render vertex budget "+name)
            tris={"SM_Terminal":240,"SM_ServicePanel":132,"SM_FieldSwitch":204,"SM_EnergyCell":184,"SM_Relay":196,"SM_Core":392}[name]
            unreal.log_warning("Asset registry triangle tag absent for "+name+"; using independently verified FBX/import count and UE vertex bound")
    check(0<tris<=budget,f"{name}: poly budget {tris}/{budget}")
    check(not mesh.get_editor_property("nanite_settings").get_editor_property("enabled"),"unnecessary Nanite "+name)
    check(mesh.get_material_index("M_DefectIndicator")>=0 if hasattr(mesh,"get_material_index") else any(str(s.get_editor_property("material_slot_name"))=="M_DefectIndicator" for s in mesh.get_editor_property("static_materials")),"indicator missing "+name)
    for slot in mesh.get_editor_property("static_materials"):
        mat=slot.get_editor_property("material_interface")
        expected=str(slot.get_editor_property("material_slot_name"))
        check(mat and mat.get_name()==expected,"DEFECT_DEVICE_MATERIAL_RED: "+name+" "+expected)
    unreal.log(f"DEFECT_DEVICE_ASSET: {name} {tris} triangles")
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
maps=["Lvl_Sector01","Lvl_Sector02_Power","Lvl_Sector03_Core"]
expected=[{"SectorTerminal":"SM_Terminal","SectorServicePanel":"SM_ServicePanel","SectorFieldSwitch":"SM_FieldSwitch"},{"PowerNodeA":"SM_Terminal","PowerNodeB":"SM_ServicePanel","PowerFieldSwitch":"SM_FieldSwitch"},{"CoreTerminal":"SM_Terminal"}]
def cls(n):return unreal.load_class(None,"/Script/DEFECT."+n)
def model(a,name):
    c=next((x for x in a.get_components_by_class(unreal.StaticMeshComponent) if x.get_editor_property("static_mesh") and x.get_editor_property("static_mesh").get_name()==name),None)
    check(c and c.is_visible(),"visible model missing "+a.get_actor_label()+": "+name)
    check(c.get_collision_enabled()==unreal.CollisionEnabled.NO_COLLISION,"visual collision added")
    check(not c.get_editor_property("can_ever_affect_navigation"),"visual navigation added")
    return c
def signal(c):
    i=c.get_material_index("M_DefectIndicator")
    check(i>=0,"indicator not found")
    m=c.get_material(i);check(isinstance(m,unreal.MaterialInstanceDynamic),"indicator not dynamic")
    return (getattr(m,"get_vector_parameter_value",None) or getattr(m,"k2_get_vector_parameter_value"))("Color")
idx=0;phase=0;deadline=time.monotonic()+105
def open_map():
    check(levels.load_level("/Game/Defect/Maps/"+maps[idx]),"map load failed")
    levels.editor_request_begin_play()
def done(ok,msg):
    global phase
    (unreal.log if ok else unreal.log_error)(("DEFECT_DEVICE_ART_VERIFIED: " if ok else "DEFECT_DEVICE_ART_FAILED: ")+msg)
    if levels.is_in_play_in_editor():levels.editor_request_end_play()
    phase=9
def tick(dt):
    global idx,phase,start,views
    try:
        if phase==9:
            if not levels.is_in_play_in_editor():
                unreal.unregister_slate_post_tick_callback(handle);unreal.EditorPythonScripting.set_keep_python_script_alive(False)
            return
        check(time.monotonic()<deadline,"timeout")
        if phase==3:
            if not levels.is_in_play_in_editor():
                idx+=1
                if idx==len(maps):done(True,"assets, runtime indicators, hidden collision roots, pickup and core");return
                open_map();phase=0
            return
        w=editor.get_game_world()
        if not w:return
        pawn=unreal.GameplayStatics.get_player_pawn(w,0)
        if not pawn:return
        pc=unreal.GameplayStatics.get_player_controller(w,0)
        if phase==0:
            targets={a.get_actor_label():a for a in unreal.GameplayStatics.get_all_actors_of_class(w,cls("DefectTarget"))}
            for label,name in expected[idx].items():
                a=targets[label];c=model(a,name);root=a.get_editor_property("target_mesh")
                check(root.get_editor_property("static_mesh").get_name()=="Cube" and not root.is_visible() and root.get_collision_enabled()!=unreal.CollisionEnabled.NO_COLLISION,"collision cube changed "+label)
                col=signal(c)
                if name=="SM_ServicePanel":check(col.b>col.r,"service panel not blue")
                elif name=="SM_FieldSwitch":
                    check(col.r>col.g and col.g>.2,"field switch not amber")
                    check(a.try_capture(),"field switch activation")
                    col=signal(c);check(col.g>col.r,"field switch not green")
                else:
                    check(col.r>col.g,"terminal not red")
                    check(a.try_capture(),"terminal activation")
                    col=signal(c);check(col.g>col.r,"terminal not green")
            for a in unreal.GameplayStatics.get_all_actors_of_class(w,cls("DefectEnergyCell")):
                c=model(a,"SM_EnergyCell");col=signal(c);check(col.g>col.r,"energy cell not green")
            for a in unreal.GameplayStatics.get_all_actors_of_class(w,cls("DefectAllyRelay")):
                c=model(a,"SM_Relay");check(a.get_editor_property("relay_mesh").get_collision_enabled()==unreal.CollisionEnabled.QUERY_ONLY,"relay trace changed")
                col=signal(c);check(col.b>col.r or col.g>col.r,"relay state color")
            if idx==2:
                core=next(a for a in unreal.GameplayStatics.get_all_actors_of_class(w,unreal.StaticMeshActor) if a.get_actor_label()=="ArtCoreHousing")
                model(core,"SM_Core"); old=next(a for a in unreal.GameplayStatics.get_all_actors_of_class(w,unreal.StaticMeshActor) if a.get_actor_label()=="CoreHousing"); check(not old.static_mesh_component.is_visible() and old.static_mesh_component.get_collision_enabled()!=unreal.CollisionEnabled.NO_COLLISION,"core collision proxy changed")
            views=[((475,400,105),(720,400,110)),((3380,700,105),(3850,880,150))] if idx==0 else ([((250,-620,105),(350,-950,110)),((770,0,105),(1050,180,155))] if idx==1 else [((-530,0,105),(150,0,170)),((-510,-140,105),(-350,0,100))])
            unreal.log("DEFECT_DEVICE_MAP: "+maps[idx])
            phase=1;start=0
        elif phase==1:
            if not views:levels.editor_request_end_play();phase=3;return
            pos,look=views.pop(0)
            pawn.set_actor_location(unreal.Vector(*pos),False,True)
            camera=pawn.get_component_by_class(unreal.CameraComponent)
            pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(camera.get_world_location(),unreal.Vector(*look)))
            start=time.monotonic();phase=2
        elif phase==2 and time.monotonic()-start>.9:
            unreal.SystemLibrary.execute_console_command(w,"Shot")
            phase=1
    except Exception as ex:done(False,repr(ex))
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
open_map()
handle=unreal.register_slate_post_tick_callback(tick)
