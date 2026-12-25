"""Industrial art pass: texture-free modular shader, Sculta lamp, no gameplay layout changes."""
from pathlib import Path
import unreal
ROOT=Path(__file__).resolve().parents[1]
DEST="/Game/Defect/Art/Environment"
SOURCE=ROOT/"ArtSource"/"Environment"
assets=unreal.EditorAssetLibrary
tools=unreal.AssetToolsHelpers.get_asset_tools()
edit=unreal.MaterialEditingLibrary
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
MAPS=["Lvl_Sector01","Lvl_Sector02_Power","Lvl_Sector03_Core"]
def check(ok,msg):
    if not ok:raise RuntimeError(msg)
def get_material(name):
    path=DEST+"/"+name
    m=unreal.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(name,DEST,unreal.Material,unreal.MaterialFactoryNew())
    check(m is not None,name)
    edit.delete_all_material_expressions(m)
    return m
def exp(m,cls,x,y):
    return edit.create_material_expression(m,cls,x,y)
def color(m,name,value,x,y):
    n=exp(m,unreal.MaterialExpressionVectorParameter,x,y)
    n.set_editor_property("parameter_name",name);n.set_editor_property("default_value",unreal.LinearColor(*value))
    return n
def scalar(m,name,value,x,y):
    n=exp(m,unreal.MaterialExpressionScalarParameter,x,y)
    n.set_editor_property("parameter_name",name);n.set_editor_property("default_value",float(value));return n
def cst(m,value,x,y):
    n=exp(m,unreal.MaterialExpressionConstant,x,y);n.set_editor_property("r",float(value));return n
def prop(n,mprop):
    check(edit.connect_material_property(n,"",mprop),"material property "+str(mprop))
def save(m):
    edit.recompile_material(m)
    check(assets.save_loaded_asset(m),"save "+m.get_name())
    return m
# Graph uses standard UE math nodes. No custom HLSL or high-resolution textures.
_slot=0
def op(m,kind,inputs):
    global _slot
    x=-500+(_slot%8)*220;y=600+(_slot//8)*125;_slot+=1
    q=exp(m,kind,x,y)
    for name,source in inputs:check(edit.connect_material_expressions(source,"",q,name),"node input "+str(kind)+" "+name)
    return q
def binary(m,kind,a,b):
    return op(m,kind,[("A",a),("B",b)])
def add(m,a,b):return binary(m,unreal.MaterialExpressionAdd,a,b)
def sub(m,a,b):return binary(m,unreal.MaterialExpressionSubtract,a,b)
def mul(m,a,b):return binary(m,unreal.MaterialExpressionMultiply,a,b)
def div(m,a,b):return binary(m,unreal.MaterialExpressionDivide,a,b)
def mx(m,a,b):return binary(m,unreal.MaterialExpressionMax,a,b)
def unary(m,kind,a):return op(m,kind,[("",a)])
def sat(m,a):return unary(m,unreal.MaterialExpressionSaturate,a)
def ab(m,a):return unary(m,unreal.MaterialExpressionAbs,a)
def frac(m,a):return unary(m,unreal.MaterialExpressionFrac,a)
def floor_node(m,a):return unary(m,unreal.MaterialExpressionFloor,a)
def one_minus(m,a):return unary(m,unreal.MaterialExpressionOneMinus,a)
def mask(m,a,index):
    q=op(m,unreal.MaterialExpressionComponentMask,[("",a)])
    for i,name in enumerate(("r","g","b","a")):q.set_editor_property(name,i==index)
    return q
def lerp(m,a,b,t):
    return op(m,unreal.MaterialExpressionLinearInterpolate,[("A",a),("B",b),("Alpha",t)])
def const(m,v):return cst(m,v,-900,900+int(v*3)%350)
def v3(m,x,y,z):
    return binary(m,unreal.MaterialExpressionAppendVector,binary(m,unreal.MaterialExpressionAppendVector,x,y),z)
def seams(m,p,n,dx,dy):
    tiled=div(m,p,v3(m,dx,dx,dy))
    edge=ab(m,sub(m,frac(m,tiled),const(m,.5)))
    narrow=sat(m,mul(m,sub(m,edge,const(m,.485)),const(m,75)))
    weighted=mul(m,narrow,one_minus(m,ab(m,n)))
    return mx(m,mx(m,mask(m,weighted,0),mask(m,weighted,1)),mask(m,weighted,2)),tiled
def band(m,z,start,end):
    return sub(m,sat(m,div(m,sub(m,z,const(m,start)),const(m,2))),sat(m,div(m,sub(m,z,const(m,end)),const(m,2))))
panel=get_material("M_IndustrialPanel")
p=exp(panel,unreal.MaterialExpressionWorldPosition,-800,-240)
n=exp(panel,unreal.MaterialExpressionPixelNormalWS,-800,-130)
base=color(panel,"Color",(.19,.23,.27,1),-800,0)
accent=color(panel,"Accent",(.26,.33,.38,1),-800,140)
sx=scalar(panel,"PanelWidth",180,-800,290);sy=scalar(panel,"PanelHeight",115,-800,420)
stripe=scalar(panel,"Stripe",1,-800,550)
grid,tile=seams(panel,p,n,sx,sy)
weights=v3(panel,const(panel,.31),const(panel,.57),const(panel,.79))
variation=frac(panel,binary(panel,unreal.MaterialExpressionDotProduct,floor_node(panel,tile),weights))
base_tint=mul(panel,base,add(panel,const(panel,.93),mul(panel,const(panel,.12),variation)))
surface=lerp(panel,base_tint,mul(panel,base_tint,const(panel,.36)),grid)
z=mask(panel,p,2);vertical=one_minus(panel,ab(panel,mask(panel,n,2)))
lower=mul(panel,vertical,one_minus(panel,sat(panel,div(panel,sub(panel,z,const(panel,48)),const(panel,6)))))
surface=mul(panel,surface,one_minus(panel,mul(panel,lower,const(panel,.42))))
strip=mul(panel,mul(panel,mx(panel,band(panel,z,50,62),band(panel,z,273,282)),vertical),stripe)
surface=lerp(panel,surface,accent,strip)
prop(surface,unreal.MaterialProperty.MP_BASE_COLOR)
prop(scalar(panel,"Metal",0.22,-300,200),unreal.MaterialProperty.MP_METALLIC)
prop(scalar(panel,"Rough",0.66,-300,320),unreal.MaterialProperty.MP_ROUGHNESS)
save(panel)

def inst(name,base,accent,dx,dy,stripe,metal=0.22,rough=.66):
    path=DEST+"/"+name
    m=unreal.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(name,DEST,unreal.MaterialInstanceConstant,unreal.MaterialInstanceConstantFactoryNew())
    edit.set_material_instance_parent(m,panel)
    for key,val in [("Color",base),("Accent",accent)]:
        edit.set_material_instance_vector_parameter_value(m,key,unreal.LinearColor(*val,1))
        actual=edit.get_material_instance_vector_parameter_value(m,key)
        check(max(abs(a-b) for a,b in zip((actual.r,actual.g,actual.b),val))<.001,"vector param "+key+" "+str(actual))
    for key,val in [("PanelWidth",dx),("PanelHeight",dy),("Stripe",stripe),("Metal",metal),("Rough",rough)]:
        edit.set_material_instance_scalar_parameter_value(m,key,float(val))
        actual=edit.get_material_instance_scalar_parameter_value(m,key)
        check(abs(actual-val)<.001,"scalar param "+key+" "+str(actual))
    check(assets.save_loaded_asset(m),"material instance "+name);return m
wall=inst("MI_IndustrialWall",(.16,.20,.23),(.27,.35,.40),180,115,1)
floor=inst("MI_IndustrialFloor",(.12,.145,.17),(.15,.19,.22),120,120,0,.20,.72)
ceiling=inst("MI_IndustrialCeiling",(.12,.15,.19),(.16,.20,.24),150,150,0,.2,.72)
security=inst("MI_IndustrialSecurity",(.20,.19,.16),(.72,.40,.07),160,110,1,.18,.69)
maintenance=inst("MI_IndustrialMaintenance",(.13,.20,.21),(.04,.52,.46),160,112,1)
power=inst("MI_IndustrialPower",(.13,.18,.25),(.10,.34,.75),160,110,1)
door=inst("MI_IndustrialDoor",(.09,.18,.23),(.58,.33,.06),100,95,1,.48,.52)
# The energy barrier is visually distinct from structural walls, but retains the collision mesh.
field=get_material("M_IndustrialField")
fp=exp(field,unreal.MaterialExpressionWorldPosition,-670,-100)
fn=exp(field,unreal.MaterialExpressionPixelNormalWS,-670,50)
fg,_=seams(field,fp,fn,const(field,34),const(field,34))
dark=color(field,"FieldDark",(.018,.045,.12,1),-800,160)
bright=color(field,"FieldGlow",(.025,.42,.78,1),-800,300)
fc=lerp(field,dark,bright,fg)
prop(fc,unreal.MaterialProperty.MP_BASE_COLOR)
prop(mul(field,fc,const(field,1.25)),unreal.MaterialProperty.MP_EMISSIVE_COLOR)
prop(cst(field,.65,-320,180),unreal.MaterialProperty.MP_ROUGHNESS);save(field)

glow=get_material("M_IndustrialLampGlow")
gc=color(glow,"Color",(.70,.86,1,1),-500,-100)
prop(gc,unreal.MaterialProperty.MP_BASE_COLOR)
gm=exp(glow,unreal.MaterialExpressionMultiply,-180,-40);gm.set_editor_property("const_b",2.0)
check(edit.connect_material_expressions(gc,"",gm,"A"),"lamp glow")
prop(gm,unreal.MaterialProperty.MP_EMISSIVE_COLOR);save(glow)
# Import lamp: two materials, one low-poly mesh.
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
unreal.SystemLibrary.execute_console_command(world,"Interchange.FeatureFlags.Import.FBX 0")
lamp_path=DEST+"/SM_IndustrialLamp"
if not assets.does_asset_exist(lamp_path):
    task=unreal.AssetImportTask()
    task.set_editor_property("filename",str(SOURCE/"SM_IndustrialLamp.fbx"))
    task.set_editor_property("destination_path",DEST);task.set_editor_property("destination_name","SM_IndustrialLamp")
    task.set_editor_property("automated",True);task.set_editor_property("save",True)
    ui=unreal.FbxImportUI()
    ui.set_editor_property("import_mesh",True);ui.set_editor_property("import_as_skeletal",False)
    ui.set_editor_property("import_materials",False);ui.set_editor_property("import_textures",False)
    ui.set_editor_property("mesh_type_to_import",unreal.FBXImportType.FBXIT_STATIC_MESH)
    data=ui.get_editor_property("static_mesh_import_data")
    data.set_editor_property("combine_meshes",True);data.set_editor_property("auto_generate_collision",False)
    task.set_editor_property("options",ui);tools.import_asset_tasks([task])
lamp=unreal.load_asset(lamp_path);check(lamp is not None,"import lamp")
slots=lamp.get_editor_property("static_materials")
check(len(slots)==2,"lamp slots")
lm={"M_DefectMetal":unreal.load_asset("/Game/Defect/Art/Robots/M_DefectMetal"),"M_IndustrialLampGlow":glow}
for slot in slots:
    key=str(slot.get_editor_property("imported_material_slot_name"))
    if key not in lm:key=str(slot.get_editor_property("material_slot_name"))
    check(key in lm,"lamp slot "+key)
    slot.set_editor_property("material_interface",lm[key]);slot.set_editor_property("material_slot_name",key)
lamp.set_editor_property("static_materials",slots);check(assets.save_loaded_asset(lamp),"lamp save")
old_to_new={"MI_SectorFloor":floor,"MI_SectorWall":wall,"MI_SectorCeiling":ceiling,
 "MI_SecurityAmber":security,"MI_MaintenanceTeal":maintenance,"MI_PowerBlue":power}
for name in MAPS:
    check(levels.load_level("/Game/Defect/Maps/"+name),"load "+name)
    original=actors.get_all_level_actors()
    labels={a.get_actor_label():a for a in original}
    count=0;lamp_count=0
    for a in original:
        label=a.get_actor_label()
        if label.startswith("ArtLamp_"):continue
        if isinstance(a,unreal.StaticMeshActor):
            mesh=a.static_mesh_component
            if "fixture" in label.lower():
                new_label="ArtLamp_"+label
                if new_label not in labels:
                    la=actors.spawn_actor_from_class(unreal.StaticMeshActor,a.get_actor_location(),a.get_actor_rotation())
                    check(la is not None,"spawn "+label);la.set_actor_label(new_label)
                    lmcomp=la.static_mesh_component;lmcomp.set_static_mesh(lamp)
                    lmcomp.set_editor_property("mobility",unreal.ComponentMobility.STATIC)
                    lmcomp.set_collision_profile_name("NoCollision")
                    lmcomp.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
                    lmcomp.set_editor_property("generate_overlap_events",False)
                    lmcomp.set_editor_property("can_ever_affect_navigation",False)
                    lmcomp.set_editor_property("cast_shadow",False)
                # Geometry and original fixture collision remain in place, only hidden.
                mesh.set_visibility(False,False);mesh.set_hidden_in_game(True,False)
                lamp_count+=1
            elif label in ("SectorField","PowerField"):
                mesh.set_material(0,field);count+=1
            else:
                m=mesh.get_material(0)
                if m and m.get_name() in old_to_new:
                    mesh.set_material(0,old_to_new[m.get_name()]);count+=1
        elif a.get_class().get_name()=="DefectDoor":
            a.get_editor_property("door_mesh").set_material(0,door);count+=1
        elif isinstance(a,unreal.PointLight):
            # Existing lamps stay at their existing positions and intensities; reduce extreme hue saturation.
            c=a.get_component_by_class(unreal.PointLightComponent)
            old=c.get_editor_property("light_color")
            cold=unreal.Color(r=225,g=235,b=255,a=255)
            if old.r>old.b+35: target=unreal.Color(r=252,g=218,b=175,a=255)
            elif old.g>old.r+35 and old.g>old.b-40:target=unreal.Color(r=166,g=237,b=225,a=255)
            elif old.b>old.r+25:target=unreal.Color(r=180,g=211,b=255,a=255)
            else:target=cold
            # Isolated source colors mark rooms, rather than making entire rooms pure orange/cyan.
            c.set_editor_property("light_color",target)
    if name=="Lvl_Sector01" and "FieldSign" in labels and "IntroField" in labels:
        # The instructional sign already says what the grid does; hide the duplicate label.
        labels["FieldSign"].get_component_by_class(unreal.TextRenderComponent).set_visibility(False,False)
    check(lamp_count>=3,"too few fixtures "+name)
    check(levels.save_current_level(),"save "+name)
    unreal.log(f"DEFECT_ENV_ART_SAVED: {name} | {count} material changes | {lamp_count} custom lamps")
