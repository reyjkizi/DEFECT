"""Build the separate, reproducible Sector01 graybox. Existing CaptureLab is never edited."""
import time
import unreal

MAP="/Game/Defect/Maps/Lvl_Sector01"
MATS="/Game/Defect/Blockout/Sector01"
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
assets=unreal.EditorAssetLibrary
if assets.does_asset_exist(MAP):
    if not levels.load_level(MAP) or actors.get_all_level_actors():
        raise RuntimeError("Sector already exists or is not empty; refusing to overwrite.")
else:
    if not levels.new_level(MAP):raise RuntimeError("Could not create Sector01")
cube=unreal.load_asset("/Engine/BasicShapes/Cube.Cube")
base=unreal.load_asset("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")
if not cube or not base:raise RuntimeError("Basic shapes missing")
assets.make_directory(MATS)
asset_tools=unreal.AssetToolsHelpers.get_asset_tools()
def material(name,color):
    path=MATS+"/"+name
    m=unreal.load_asset(path) if assets.does_asset_exist(path) else asset_tools.create_asset(
        name,MATS,unreal.MaterialInstanceConstant,unreal.MaterialInstanceConstantFactoryNew())
    if not m:raise RuntimeError("material creation failed: "+name)
    unreal.MaterialEditingLibrary.set_material_instance_parent(m,base)
    ok=unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(m,"Color",unreal.LinearColor(*color,1.0))
    actual=unreal.MaterialEditingLibrary.get_material_instance_vector_parameter_value(m,"Color")
    unreal.log(f"DEFECT_SECTOR_MATERIAL {name}: setter={ok}, value={actual}")
    if max(abs(actual.r-color[0]),abs(actual.g-color[1]),abs(actual.b-color[2]))>0.01:
        raise RuntimeError("Color parameter not applied: "+name)
    if not assets.save_loaded_asset(m,False):raise RuntimeError("material save failed: "+name)
    return m
floor_mat=material("MI_SectorFloor",(0.22,0.25,0.30))
wall_mat=material("MI_SectorWall",(0.28,0.33,0.38))
ceiling_mat=material("MI_SectorCeiling",(0.15,0.18,0.22))
security_mat=material("MI_SecurityAmber",(0.53,0.25,0.06))
tech_mat=material("MI_MaintenanceTeal",(0.05,0.33,0.36))
power_mat=material("MI_PowerBlue",(0.10,0.21,0.46))
def cls(name):
    c=unreal.load_class(None,"/Script/DEFECT."+name)
    if not c:raise RuntimeError("Missing class "+name)
    return c
def spawn(c,label,pos,rot=(0,0,0)):
    a=actors.spawn_actor_from_class(c,unreal.Vector(*pos),unreal.Rotator(*rot))
    if not a:raise RuntimeError("Could not spawn "+label)
    a.set_actor_label(label)
    return a
def block(label,pos,size,mat=wall_mat,movable=False):
    a=spawn(unreal.StaticMeshActor,label,pos)
    mesh=a.static_mesh_component
    mesh.set_static_mesh(cube)
    mesh.set_material(0,mat)
    mesh.set_editor_property("mobility",unreal.ComponentMobility.MOVABLE if movable else unreal.ComponentMobility.STATIC)
    mesh.set_collision_profile_name("BlockAllDynamic" if movable else "BlockAll")
    a.set_actor_scale3d(unreal.Vector(*(n/100 for n in size)))
    return a
def shell_floor(name,x0,x1,y0,y1):
    x=(x0+x1)/2;y=(y0+y1)/2
    block(name+"_Floor",(x,y,-20),(x1-x0,y1-y0,40),floor_mat)
    ceiling=block(name+"_Ceiling",(x,y,330),(x1-x0,y1-y0,20),ceiling_mat)
    ceiling.static_mesh_component.set_editor_property("can_ever_affect_navigation",False)
def xwall(label,x,y0,y1,mat=wall_mat):
    block(label,(x,(y0+y1)/2,160),(20,y1-y0,320),mat)
def ywall(label,y,x0,x1,mat=wall_mat):
    block(label,((x0+x1)/2,y,160),(x1-x0,20,320),mat)
def sign(label,pos,text,color=(220,225,235),size=20,yaw=180):
    a=spawn(unreal.TextRenderActor,label,pos,(0,0,yaw))
    c=a.get_component_by_class(unreal.TextRenderComponent)
    c.set_text(text);c.set_world_size(size)
    c.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
    c.set_text_render_color(unreal.Color(r=color[0],g=color[1],b=color[2],a=255))
    return a
def light(label,pos,color,intensity=2000,radius=1150):
    a=spawn(unreal.PointLight,label,pos)
    c=a.get_component_by_class(unreal.PointLightComponent)
    c.set_editor_property("mobility",unreal.ComponentMobility.MOVABLE)
    c.set_editor_property("intensity_units",unreal.LightUnits.LUMENS)
    c.set_editor_property("intensity",float(intensity))
    c.set_editor_property("attenuation_radius",float(radius))
    c.set_editor_property("light_color",unreal.Color(r=color[0],g=color[1],b=color[2],a=255))
    c.set_editor_property("cast_shadows",True)
    return a
def fixture(label,pos,mat):
    block(label,pos,(100,32,12),mat)

# 1. Safe entry. Every hall has a continuous floor and ceiling.
shell_floor("Entry",-1550,-900,-180,180)
xwall("Entry_Back",-1560,-180,180)
ywall("Entry_Left",-190,-1550,-900)
ywall("Entry_Right",190,-1550,-900)
spawn(unreal.PlayerStart,"SectorStart",(-1450,0,105))
sign("EntrySign",(-925,0,260),"SECTOR 01 | QUARANTINE",(220,230,255),18)
light("EntryLight",(-1240,0,275),(195,220,255),1200,800)
fixture("EntryFixture",(-1240,0,314),power_mat)

# 2. Security hall: cover and two spatially separate gate controls.
shell_floor("Security",-900,900,-600,600)
xwall("Security_EntrySouth",-910,-600,-180)
xwall("Security_EntryNorth",-910,180,600)
ywall("Security_South",-610,-900,900)
ywall("Security_North",610,-900,900)
xwall("Security_GateSouth",900,-600,-100,security_mat)
xwall("Security_GateNorth",900,100,600,security_mat)
block("Security_CoverA",(-150,-70,80),(220,160,160),security_mat)
block("Security_CoverB",(240,180,80),(180,160,160),security_mat)
block("Security_CoverC",(500,-30,100),(200,160,200),security_mat)
block("Security_Column",(-430,350,160),(100,100,320),wall_mat)
robot=spawn(cls("DefectRobot"),"SectorRecruit",(-650,-130,100)); robot.set_editor_property("hostile",True)
guard=spawn(cls("DefectRobot"),"SectorGuard",(260,380,100))
guard.set_editor_property("hostile",True)
spawn(cls("DefectRobot"),"SectorReserve",(350,-450,100)).set_editor_property("hostile",True)
terminal=spawn(cls("DefectTarget"),"SectorTerminal",(720,400,90))
gate=spawn(cls("DefectDoor"),"SecurityGate",(900,0,150))
gate.set_editor_property("terminal",terminal)
relay=spawn(cls("DefectAllyRelay"),"SectorRelay",(700,-350,6))
relay.set_editor_property("door",gate)
sign("GateSign",(838,0,265),"SECURITY GATE",(255,190,80),18)
sign("TerminalSign",(785,400,180),"TERMINAL / E",(255,180,90),17)
sign("RelaySign",(760,-350,155),"F ALLY / E OVERRIDE",(80,235,255),18)
sign("CoverSign",(-180,-150,195),"STAY OUT OF SIGHT",(255,195,100),14)
light("SecurityLightA",(-600,0,275),(255,219,171),2600,1200)
light("SecurityLightB",(350,0,275),(255,207,140),2600,1200)
fixture("SecurityFixtureA",(-600,0,314),security_mat)
fixture("SecurityFixtureB",(350,0,314),security_mat)

# 3. Maintenance hall and scout-only low service passage.
shell_floor("Maintenance",900,2100,-550,550)
ywall("Maintenance_South",-560,900,2100)
ywall("Maintenance_North",560,900,2100)
xwall("Maintenance_JoinSouth",910,-600,-550,tech_mat)
xwall("Maintenance_JoinNorth",910,550,600,tech_mat)
xwall("Maintenance_GateSouth",2100,-550,-100,tech_mat)
xwall("Maintenance_GateNorth",2100,100,550,tech_mat)
block("Maintenance_Workbench",(1510,230,65),(230,145,130),tech_mat)
block("Maintenance_Storage",(1860,380,90),(150,160,180),tech_mat)
scout=spawn(cls("DefectScout"),"SectorScout",(1130,-200,42))
maintenance_guard=spawn(cls("DefectRobot"),"MaintenanceGuard",(1750,330,100))
maintenance_guard.set_editor_property("hostile",True)
block("ServiceRoof",(1550,-400,205),(360,220,190),tech_mat)
block("ServiceLeft",(1550,-510,55),(360,20,110),tech_mat)
block("ServiceRight",(1550,-290,55),(360,20,110),tech_mat)
block("ServiceBack",(1740,-400,55),(20,220,110),tech_mat)
panel=spawn(cls("DefectTarget"),"SectorServicePanel",(1709,-400,75))
panel.set_actor_scale3d(unreal.Vector(.2,.75,.7))
panel.set_editor_property("scout_only",True)
service_gate=spawn(cls("DefectDoor"),"MaintenanceGate",(2100,0,150))
service_gate.set_editor_property("terminal",panel)
sign("MaintenanceSign",(1000,0,265),"MAINTENANCE",(90,240,225),20)
sign("ServiceAccessSign",(1325,-400,175),"SCOUT ACCESS",(95,245,230),18)
sign("ServiceGateSign",(2038,0,265),"SERVICE GATE",(90,240,225),18)
light("MaintenanceLightA",(1190,-90,275),(150,255,240),2400,1100)
light("MaintenanceLightB",(1870,60,275),(135,230,255),2400,1100)
light("TunnelLight",(1600,-400,100),(100,220,255),180,300)
fixture("MaintenanceFixtureA",(1190,-90,314),tech_mat)
fixture("MaintenanceFixtureB",(1870,60,314),tech_mat)

# 4. A real bent path to the power field. No diagonal bypass between rooms.
shell_floor("Connector",2100,2800,-200,200)
ywall("ConnectorSouth",-210,2100,2800)
ywall("ConnectorNorth",210,2100,2800)
xwall("ConnectorJoinSouth",2110,-550,-200)
xwall("ConnectorJoinNorth",2110,200,550)
shell_floor("Turn",2800,3200,-200,900)
xwall("TurnWest",2790,200,900)
xwall("TurnEast",3210,-200,500,power_mat)
ywall("TurnSouth",-210,2800,3200)
ywall("TurnNorth",910,2800,3200)
shell_floor("Power",3200,4500,500,900)
ywall("PowerSouth",490,3200,4500,power_mat)
ywall("PowerNorth",910,3200,4500,power_mat)
xwall("PowerEnd",4510,500,900,power_mat)
sign("TurnSign",(3185,0,205),"POWER / TURN RIGHT",(145,205,255),19)
light("ConnectorLight",(2460,0,275),(180,205,255),1400,950)
light("TurnLight",(3000,390,275),(150,195,255),1600,1000)
fixture("ConnectorFixture",(2460,0,314),power_mat)
fixture("TurnFixture",(3000,390,314),power_mat)
field=block("SectorField",(3850,700,150),(16,320,300),power_mat,True)
block("SectorFieldPost",(3850,520,150),(100,40,300),wall_mat)
switch=spawn(cls("DefectTimedSwitch"),"SectorFieldSwitch",(3850,880,150))
switch.set_actor_scale3d(unreal.Vector(1,.4,3))
switch.set_editor_property("barrier",field)
sign("FieldSign",(3790,700,272),"TEMPORARY FIELD",(255,180,60),18)
sign("ExitSign",(4460,700,240),"EVACUATION",(70,255,160),27)
light("PowerLight",(3500,700,275),(145,180,255),1800,950)
light("ExitLight",(4250,700,275),(130,255,200),2000,950)
fixture("PowerFixture",(3500,700,314),power_mat)
fixture("ExitFixture",(4250,700,314),tech_mat)

# Indoor blockout: readable signs and neutral exposure across different color zones.
pp=spawn(unreal.PostProcessVolume,"SectorExposure",(1500,0,150))
pp.set_editor_property("unbound",True)
settings=pp.get_editor_property("settings")
settings.set_editor_property("override_auto_exposure_bias",True)
settings.set_editor_property("auto_exposure_bias",-1.0)
pp.set_editor_property("settings",settings)

mission=spawn(cls("DefectLabObjective"),"SectorObjective",(4380,700,105))
mission.set_editor_property("first_gate",gate)
mission.set_editor_property("service_panel",panel)
check_links=[(gate,"terminal",terminal),(relay,"door",gate),(service_gate,"terminal",panel),
             (switch,"barrier",field),(mission,"first_gate",gate),(mission,"service_panel",panel)]
if any(actor.get_editor_property(prop)!=value for actor,prop,value in check_links):
    raise RuntimeError("Required gameplay link missing")
# One volume spanning all floor surfaces; ceilings do not contribute walkable rooftop geometry.
volume=spawn(unreal.NavMeshBoundsVolume,"SectorNavigation",(1500,150,150))
_,extent=volume.get_actor_bounds(False)
if min(extent.x,extent.y,extent.z)<=1:raise RuntimeError("Invalid navigation brush")
scale=volume.get_actor_scale3d()
volume.set_actor_scale3d(unreal.Vector(scale.x*3150/extent.x,scale.y*1100/extent.y,scale.z*350/extent.z))
if not levels.save_current_level():raise RuntimeError("Could not save newly created sector geometry")
unreal.log("DEFECT_SECTOR_GEOMETRY_SAVED: run rebuild_sector01_navigation.py to validate navigation.")
