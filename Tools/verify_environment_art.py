"""Capture pre-art layout or verify art without changing collision/movement geometry."""
import unreal,os,json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]; BASE=ROOT/"Saved"/"EnvironmentArt"/"layout_baseline.json"
MAPS=["Lvl_Sector01","Lvl_Sector02_Power","Lvl_Sector03_Core"]
ASSET="/Game/Defect/Art/Environment/"
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
def check(ok,msg):
    if not ok:raise RuntimeError(msg)
def vec(v):return [round(v.x,3),round(v.y,3),round(v.z,3)]
def rot(v):return [round(v.roll,3),round(v.pitch,3),round(v.yaw,3)]
def snapshot():
    result={}
    for a in actors.get_all_level_actors():
        label=a.get_actor_label()
        kind=a.get_class().get_name()
        if label.startswith("ArtLamp_") or label=="ArtCoreHousing":continue
        if not (kind.startswith("Defect") or "DEFECT" in kind or kind in ("StaticMeshActor","PlayerStart","PointLight","TextRenderActor","NavMeshBoundsVolume","PostProcessVolume")):continue
        mesh=[]
        for c in a.get_components_by_class(unreal.StaticMeshComponent):
            sm=c.get_editor_property("static_mesh")
            mesh.append([c.get_name(),sm.get_path_name() if sm else None,str(c.get_collision_enabled()),str(c.get_collision_profile_name()),vec(c.get_editor_property("relative_location")),vec(c.get_editor_property("relative_scale3d"))])
        result[label]=[kind,vec(a.get_actor_location()),rot(a.get_actor_rotation()),vec(a.get_actor_scale3d()),mesh]
    return result
mode=os.environ.get("DEFECT_ENV_ART","verify")
data={}
for name in MAPS:
    check(levels.load_level("/Game/Defect/Maps/"+name),"load "+name)
    data[name]=snapshot()
    if mode!="baseline":
        fixtures=[a for a in actors.get_all_level_actors() if a.get_actor_label().startswith("ArtLamp_")]
        expected=sum("fixture" in a.get_actor_label().lower() and isinstance(a,unreal.StaticMeshActor) and not a.get_actor_label().startswith("ArtLamp_") for a in actors.get_all_level_actors())
        check(len(fixtures)==expected and expected>=3,"missing/duplicate custom fixtures "+name)
        if name=="Lvl_Sector01":
            signs={a.get_actor_label():a for a in actors.get_all_level_actors()}
            check(not signs["FieldSign"].get_component_by_class(unreal.TextRenderComponent).is_visible(),"duplicate field sign still visible")
            check(signs["IntroField"].get_component_by_class(unreal.TextRenderComponent).is_visible(),"field instruction hidden")
        for a in fixtures:
            mesh=a.static_mesh_component
            check(mesh.get_editor_property("static_mesh").get_name()=="SM_IndustrialLamp","wrong fixture model")
            check(mesh.get_collision_enabled()==unreal.CollisionEnabled.NO_COLLISION,"decorative fixture collision")
            check(not mesh.get_editor_property("can_ever_affect_navigation"),"decorative fixture affects nav")
        mats=set()
        for a in actors.get_all_level_actors():
            if isinstance(a,unreal.StaticMeshActor):
                m=a.static_mesh_component.get_material(0)
                if m:mats.add(m.get_name())
        check("MI_IndustrialFloor" in mats and "MI_IndustrialWall" in mats,"surface materials absent "+name)
        unreal.log(f"DEFECT_ENV_MAP_VERIFIED: {name}, {len(data[name])} original actors, {len(fixtures)} noncolliding fixtures")
if mode=="baseline":
    BASE.parent.mkdir(parents=True,exist_ok=True);BASE.write_text(json.dumps(data,indent=2,sort_keys=True),encoding="utf-8")
    unreal.log("DEFECT_ENV_BASELINE: "+str({k:len(v) for k,v in data.items()}))
    if not unreal.EditorAssetLibrary.does_asset_exist(ASSET+"SM_IndustrialLamp"):
        unreal.log_error("DEFECT_ENV_RED: industrial art asset absent in baseline")
else:
    check(unreal.EditorAssetLibrary.does_asset_exist(ASSET+"SM_IndustrialLamp"),"DEFECT_ENV_RED: industrial art assets missing")
    mesh=unreal.load_asset(ASSET+"SM_IndustrialLamp")
    tags={str(k):str(v) for k,v in unreal.EditorAssetLibrary.get_tag_values(ASSET+"SM_IndustrialLamp").items()}
    check(int(tags["Triangles"])==132,"fixture poly budget")
    check(len(mesh.get_editor_property("static_materials"))==2 and not mesh.get_editor_property("nanite_settings").get_editor_property("enabled"),"fixture materials/Nanite")
    if BASE.exists():
        before=json.loads(BASE.read_text(encoding="utf-8"))
        for k in MAPS:
            check(before[k]==data[k],f"Changed original layout/collision in {k}: {sorted(set(before[k])^set(data[k]))}")
        unreal.log("DEFECT_ENV_ART_VERIFIED: independent art, original transforms and mesh collision unchanged")
    else:
        unreal.log_warning("DEFECT_ENV_ART_VERIFIED: asset/collision constraints passed; original layout comparison unavailable without baseline")
