"""Import verified Sculta/Blender FBXs, shared materials, and the noncolliding reactor visual."""
import unreal,json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/"ArtSource"/"Devices";DEST="/Game/Defect/Art/Devices"
assets=unreal.EditorAssetLibrary;tools=unreal.AssetToolsHelpers.get_asset_tools();edit=unreal.MaterialEditingLibrary
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem);actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
def check(ok,msg):
    if not ok:raise RuntimeError(msg)
mats={name:unreal.load_asset("/Game/Defect/Art/Robots/"+name) for name in ["M_DefectMetal","M_DefectArmor","M_DefectRubber","M_DefectIndicator"]}
check(all(mats.values()),"shared materials missing")
stats=json.loads((ROOT/"Saved"/"DeviceArt"/"stats.json").read_text())
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
unreal.SystemLibrary.execute_console_command(world,"Interchange.FeatureFlags.Import.FBX 0")
for name,info in stats.items():
    path=DEST+"/"+name
    if not assets.does_asset_exist(path):
        task=unreal.AssetImportTask()
        task.set_editor_property("filename",str(SRC/(name+".fbx")))
        task.set_editor_property("destination_path",DEST);task.set_editor_property("destination_name",name)
        task.set_editor_property("automated",True);task.set_editor_property("save",True)
        ui=unreal.FbxImportUI()
        ui.set_editor_property("import_mesh",True);ui.set_editor_property("import_as_skeletal",False)
        ui.set_editor_property("import_materials",False);ui.set_editor_property("import_textures",False)
        ui.set_editor_property("mesh_type_to_import",unreal.FBXImportType.FBXIT_STATIC_MESH)
        data=ui.get_editor_property("static_mesh_import_data")
        data.set_editor_property("combine_meshes",True);data.set_editor_property("auto_generate_collision",False)
        task.set_editor_property("options",ui);tools.import_asset_tasks([task])
    mesh=unreal.load_asset(path);check(isinstance(mesh,unreal.StaticMesh),"import "+name)
    slots=mesh.get_editor_property("static_materials");check(len(slots)==info["materials"],"material count "+name)
    for slot in slots:
        key=str(slot.get_editor_property("imported_material_slot_name"))
        if key not in mats:key=str(slot.get_editor_property("material_slot_name"))
        check(key in mats,"unknown material "+key)
        slot.set_editor_property("material_interface",mats[key]);slot.set_editor_property("material_slot_name",key)
    # Use the mesh material setter and force package save. Updating a copied
    # StaticMaterial struct alone can leave the imported default material on disk.
    mesh.set_editor_property("static_materials",slots)
    for i,slot in enumerate(slots):
        key=str(slot.get_editor_property("material_slot_name"))
        mesh.set_material(i,mats[key])
    check(assets.save_loaded_asset(mesh,False),"save "+name)
    tags={str(k):str(v) for k,v in assets.get_tag_values(path).items()}
    check(int(tags["Triangles"].replace(",",""))==info["triangles"],"UE triangle mismatch "+name)
    unreal.log(f"DEFECT_DEVICE_IMPORTED: {name}: {info}")
# A blue emissive instance for the reactor, not an additional player interaction.
glowpath=DEST+"/MI_CoreIndicator"
glow=unreal.load_asset(glowpath) if assets.does_asset_exist(glowpath) else tools.create_asset("MI_CoreIndicator",DEST,unreal.MaterialInstanceConstant,unreal.MaterialInstanceConstantFactoryNew())
edit.set_material_instance_parent(glow,mats["M_DefectIndicator"])
edit.set_material_instance_vector_parameter_value(glow,"Color",unreal.LinearColor(.035,.30,.68,1))
check(assets.save_loaded_asset(glow),"save core glow")
check(levels.load_level("/Game/Defect/Maps/Lvl_Sector03_Core"),"load core")
labels={a.get_actor_label():a for a in actors.get_all_level_actors()}
old=labels["CoreHousing"]
core=labels.get("ArtCoreHousing") or actors.spawn_actor_from_class(unreal.StaticMeshActor,old.get_actor_location(),old.get_actor_rotation())
core.set_actor_label("ArtCoreHousing")
comp=core.static_mesh_component;comp.set_static_mesh(unreal.load_asset(DEST+"/SM_Core"))
comp.set_editor_property("mobility",unreal.ComponentMobility.STATIC);comp.set_collision_profile_name("NoCollision")
comp.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION);comp.set_editor_property("generate_overlap_events",False);comp.set_editor_property("can_ever_affect_navigation",False)
slots=comp.get_editor_property("static_mesh").get_editor_property("static_materials")
i=next(i for i,s in enumerate(slots) if str(s.get_editor_property("material_slot_name"))=="M_DefectIndicator")
comp.set_material(i,glow)
old.static_mesh_component.set_visibility(False,False);old.static_mesh_component.set_hidden_in_game(True,False)
check(levels.save_current_level(),"save core map")
unreal.log("DEFECT_DEVICE_IMPORT_VERIFIED: six meshes and core decorative actor saved")
