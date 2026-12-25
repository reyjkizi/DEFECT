"""Import the two checked Blender FBXs and assign four shared, texture-free UE materials."""
from pathlib import Path
import unreal
ROOT=Path(__file__).resolve().parents[1]
SOURCE=ROOT/"ArtSource"/"Robots"
DEST="/Game/Defect/Art/Robots"
assets=unreal.EditorAssetLibrary
tools=unreal.AssetToolsHelpers.get_asset_tools()
edit=unreal.MaterialEditingLibrary
def check(ok,msg):
    if not ok:raise RuntimeError(msg)
def constant(m,r,x,y):
    n=edit.create_material_expression(m,unreal.MaterialExpressionConstant,x,y)
    n.set_editor_property("r",r);return n
def material(name,color,metal,rough,glow=False):
    path=DEST+"/"+name
    if assets.does_asset_exist(path):return unreal.load_asset(path)
    m=tools.create_asset(name,DEST,unreal.Material,unreal.MaterialFactoryNew())
    check(m is not None,"material creation "+name)
    c=edit.create_material_expression(m,unreal.MaterialExpressionVectorParameter,-440,-150)
    c.set_editor_property("parameter_name","Color")
    c.set_editor_property("default_value",unreal.LinearColor(*color))
    check(edit.connect_material_property(c,"",unreal.MaterialProperty.MP_BASE_COLOR),"base color")
    check(edit.connect_material_property(constant(m,metal,-440,50),"",unreal.MaterialProperty.MP_METALLIC),"metal")
    check(edit.connect_material_property(constant(m,rough,-440,170),"",unreal.MaterialProperty.MP_ROUGHNESS),"rough")
    if glow:
        n=edit.create_material_expression(m,unreal.MaterialExpressionMultiply,-180,-150)
        n.set_editor_property("const_b",3.0)
        check(edit.connect_material_expressions(c,"",n,"A"),"emissive parameter")
        check(edit.connect_material_property(n,"",unreal.MaterialProperty.MP_EMISSIVE_COLOR),"emissive")
    edit.recompile_material(m);assets.save_loaded_asset(m);return m
materials={}
for name,color,metal,rough,glow in [
    ("M_DefectMetal",(0.095,0.125,0.15,1),0.72,0.42,False),
    ("M_DefectArmor",(0.72,0.42,0.075,1),0.28,0.56,False),
    ("M_DefectRubber",(0.035,0.04,0.045,1),0.10,0.8,False),
    ("M_DefectIndicator",(0.85,0.02,0.025,1),0.05,0.32,True)]:
    materials[name]=material(name,color,metal,rough,glow)
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
unreal.SystemLibrary.execute_console_command(world,"Interchange.FeatureFlags.Import.FBX 0")
for name in ("SM_Guard","SM_Scout"):
    path=DEST+"/"+name
    if assets.does_asset_exist(path):
        mesh=unreal.load_asset(path)
    else:
        task=unreal.AssetImportTask()
        task.set_editor_property("filename",str(SOURCE/(name+".fbx")))
        task.set_editor_property("destination_path",DEST)
        task.set_editor_property("destination_name",name)
        task.set_editor_property("automated",True)
        task.set_editor_property("save",True)
        ui=unreal.FbxImportUI()
        ui.set_editor_property("import_mesh",True)
        ui.set_editor_property("import_as_skeletal",False)
        ui.set_editor_property("import_materials",False)
        ui.set_editor_property("import_textures",False)
        ui.set_editor_property("mesh_type_to_import",unreal.FBXImportType.FBXIT_STATIC_MESH)
        data=ui.get_editor_property("static_mesh_import_data")
        data.set_editor_property("combine_meshes",True)
        data.set_editor_property("auto_generate_collision",False)
        task.set_editor_property("options",ui)
        tools.import_asset_tasks([task])
        mesh=unreal.load_asset(path)
    check(isinstance(mesh,unreal.StaticMesh),"FBX import failed "+name)
    slots=mesh.get_editor_property("static_materials")
    check(len(slots)==4,f"{name} has {len(slots)} materials")
    for i,slot in enumerate(slots):
        imported=str(slot.get_editor_property("imported_material_slot_name"))
        label=str(slot.get_editor_property("material_slot_name"))
        key=imported if imported in materials else label
        check(key in materials,f"Unknown {name} material {imported} {label}")
        slot.set_editor_property("material_interface",materials[key])
        slot.set_editor_property("material_slot_name",key)
    mesh.set_editor_property("static_materials",slots)
    check(assets.save_loaded_asset(mesh),"save "+name)
    box=mesh.get_bounding_box(); d=box.max-box.min
    unreal.log(f"DEFECT_ROBOT_IMPORT_SAVED: {name} | {d} | 4 materials")
