"""Create Sector02 as a branching power restoration blockout; earlier maps are not modified."""
import unreal

MAP="/Game/Defect/Maps/Lvl_Sector02_Power"
MATS="/Game/Defect/Blockout/Sector01/"
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
assets=unreal.EditorAssetLibrary
if assets.does_asset_exist(MAP):
    if not levels.load_level(MAP) or actors.get_all_level_actors():
        raise RuntimeError("Sector02 already exists or nonempty; refusing to overwrite.")
else:
    if not levels.new_level(MAP):raise RuntimeError("Could not create new sector")
cube=unreal.load_asset("/Engine/BasicShapes/Cube.Cube")
floor_mat=unreal.load_asset(MATS+"MI_SectorFloor")
wall_mat=unreal.load_asset(MATS+"MI_SectorWall")
ceiling_mat=unreal.load_asset(MATS+"MI_SectorCeiling")
amber=unreal.load_asset(MATS+"MI_SecurityAmber")
teal=unreal.load_asset(MATS+"MI_MaintenanceTeal")
blue=unreal.load_asset(MATS+"MI_PowerBlue")
if not all([cube,floor_mat,wall_mat,ceiling_mat,amber,teal,blue]):raise RuntimeError("Missing shared blockout materials")
def cls(name):
    c=unreal.load_class(None,"/Script/DEFECT."+name)
    if not c:raise RuntimeError("Missing "+name)
    return c
def spawn(c,label,pos,rot=(0,0,0)):
    a=actors.spawn_actor_from_class(c,unreal.Vector(*pos),unreal.Rotator(*rot))
    if not a:raise RuntimeError("Spawn failed "+label)
    a.set_actor_label(label);return a
def block(label,pos,size,mat=wall_mat,movable=False):
    a=spawn(unreal.StaticMeshActor,label,pos);mesh=a.static_mesh_component
    mesh.set_static_mesh(cube);mesh.set_material(0,mat)
    mesh.set_editor_property("mobility",unreal.ComponentMobility.MOVABLE if movable else unreal.ComponentMobility.STATIC)
    mesh.set_collision_profile_name("BlockAllDynamic" if movable else "BlockAll")
    a.set_actor_scale3d(unreal.Vector(*(n/100 for n in size)))
    return a
def floor(name,x0,x1,y0,y1):
    x=(x0+x1)/2;y=(y0+y1)/2
    block(name+"_Floor",(x,y,-20),(x1-x0,y1-y0,40),floor_mat)
    ceiling=block(name+"_Ceiling",(x,y,330),(x1-x0,y1-y0,20),ceiling_mat)
    ceiling.static_mesh_component.set_editor_property("can_ever_affect_navigation",False)
def wall_x(label,x,y0,y1,mat=wall_mat):
    block(label,(x,(y0+y1)/2,160),(20,y1-y0,320),mat)
def wall_y(label,y,x0,x1,mat=wall_mat):
    block(label,((x0+x1)/2,y,160),(x1-x0,20,320),mat)
def sign(label,pos,text,color=(225,230,240),size=20,yaw=180):
    a=spawn(unreal.TextRenderActor,label,pos,(0,0,yaw))
    c=a.get_component_by_class(unreal.TextRenderComponent)
    c.set_text(text);c.set_world_size(size);c.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
    c.set_text_render_color(unreal.Color(r=color[0],g=color[1],b=color[2],a=255))
    return a
def light(label,pos,color,intensity=2200,radius=1000,mat=wall_mat):
    a=spawn(unreal.PointLight,label,pos)
    c=a.get_component_by_class(unreal.PointLightComponent)
    c.set_editor_property("mobility",unreal.ComponentMobility.MOVABLE)
    c.set_editor_property("intensity_units",unreal.LightUnits.LUMENS)
    c.set_editor_property("intensity",float(intensity))
    c.set_editor_property("attenuation_radius",float(radius))
    c.set_editor_property("light_color",unreal.Color(r=color[0],g=color[1],b=color[2],a=255))
    c.set_editor_property("cast_shadows",True)
    block(label+"_Fixture",(pos[0],pos[1],314),(100,32,12),mat)

# Entry, central distribution hub and clear branching openings.
floor("PowerEntry",-1250,-650,-180,180)
wall_x("EntryBack",-1260,-180,180)
wall_y("EntryLeft",-190,-1250,-650)
wall_y("EntryRight",190,-1250,-650)
spawn(unreal.PlayerStart,"PowerStart",(-1100,0,105))
sign("EntryTitle",(-680,0,260),"SECTOR 02 | POWER CIRCUIT",(220,235,255),18)
light("EntryLight",(-970,0,275),(190,220,255),1400,850,blue)

floor("DistributionHub",-650,650,-350,350)
wall_x("HubEntrySouth",-660,-350,-180)
wall_x("HubEntryNorth",-660,180,350)
wall_y("HubNorthWest",-360,-650,-140,amber)
wall_y("HubNorthEast",-360,140,650,amber)
wall_y("HubSouthWest",360,-650,-140,teal)
wall_y("HubSouthEast",360,140,650,teal)
wall_x("HubExitSouth",650,-350,-100,blue)
wall_x("HubExitNorth",650,100,350,blue)
gate=spawn(cls("DefectDoor"),"PowerGate",(650,0,150))
recruit=spawn(cls("DefectRobot"),"PowerRecruit",(-420,-130,100)); recruit.set_editor_property("hostile",True)
cell=spawn(cls("DefectEnergyCell"),"HubEnergyCell",(300,0,30))
sign("CellSign",(355,0,110),"ENERGY CELL +40",(90,255,180),14)
sign("NodeASign",(0,-315,250),"NODE A | SECURITY",(255,190,75),17,90)
sign("NodeBSign",(0,315,250),"NODE B | SERVICE",(80,245,230),17,-90)
sign("PowerGateSign",(588,0,270),"2 POWER NODES REQUIRED",(135,195,255),16)
light("HubLightA",(-380,0,275),(205,225,255),2200,1000,blue)
light("HubLightB",(320,0,275),(205,225,255),2200,1000,blue)

# North branch: guard and a regular power node behind cover.
floor("SecurityBranch",-550,550,-1150,-350)
wall_x("SecurityBranchWest",-560,-1150,-350)
wall_x("SecurityBranchEast",560,-1150,-350)
wall_y("SecurityBranchEnd",-1160,-550,550,amber)
block("BranchCoverA",(-140,-700,90),(180,180,180),amber)
block("BranchCoverB",(80,-1040,70),(160,120,140),amber)
guard=spawn(cls("DefectRobot"),"PowerGuard",(-300,-900,100))
guard.set_editor_property("hostile",True)
node_a=spawn(cls("DefectTarget"),"PowerNodeA",(350,-950,90))
sign("NodeALabel",(350,-990,185),"POWER NODE A / E",(255,185,75),17,90)
light("BranchALight",(0,-780,275),(255,205,140),2400,1200,amber)
light("BranchAEntry",(0,-440,275),(235,210,175),1200,650,amber)

# South branch: quiet service bay and scout-specific node.
floor("ServiceBranch",-550,550,350,1150)
wall_x("ServiceBranchWest",-560,350,1150)
wall_x("ServiceBranchEast",560,350,1150)
wall_y("ServiceBranchEnd",1160,-550,550,teal)
scout=spawn(cls("DefectScout"),"PowerScout",(-320,650,42))
block("PowerServiceRoof",(-20,800,205),(360,220,190),teal)
block("PowerServiceLeft",(-20,690,55),(360,20,110),teal)
block("PowerServiceRight",(-20,910,55),(360,20,110),teal)
block("PowerServiceBack",(170,800,55),(20,220,110),teal)
node_b=spawn(cls("DefectTarget"),"PowerNodeB",(149,800,75))
node_b.set_actor_scale3d(unreal.Vector(.2,.75,.7))
node_b.set_editor_property("scout_only",True)
block("ServiceStorage",(350,1010,75),(150,150,150),teal)
sign("ChannelSign",(-235,800,175),"NODE B | SCOUT",(80,245,230),17)
light("BranchBLight",(-300,770,275),(140,250,235),2250,1050,teal)
light("BranchBEnd",(350,900,275),(135,225,255),1900,950,teal)
light("PowerTunnelLight",(25,800,100),(100,220,255),180,300,teal)

# Exit: only available once the two linked nodes are powered.
floor("PowerExit",650,1450,-200,200)
wall_y("PowerExitSouth",-210,650,1450,blue)
wall_y("PowerExitNorth",210,650,1450,blue)
wall_x("PowerExitEnd",1460,-200,200,blue)
barrier=block("PowerField",(1050,0,150),(16,320,300),blue,True)
block("PowerFieldPost",(1050,-180,150),(100,40,300),wall_mat)
switch=spawn(cls("DefectTimedSwitch"),"PowerFieldSwitch",(1050,180,150))
switch.set_actor_scale3d(unreal.Vector(1,.4,3))
switch.set_editor_property("barrier",barrier)
sign("FieldSign",(990,0,270),"TEMPORARY FIELD",(255,190,75),18)
sign("EvacSign",(1420,0,235),"EVACUATION",(75,255,160),23)
light("FinalBlue",(850,0,275),(150,190,255),1600,950,blue)
light("FinalGreen",(1300,0,275),(130,255,200),1850,850,teal)

grid=spawn(cls("DefectPowerGrid"),"SectorPowerGrid",(650,0,300))
grid.set_editor_property("node_a",node_a)
grid.set_editor_property("node_b",node_b)
grid.set_editor_property("door",gate)
mission=spawn(cls("DefectLabObjective"),"PowerObjective",(1370,0,105))
mission.set_editor_property("power_grid",grid)
mission.set_editor_property("mission_name","POWER CIRCUIT")
for actor,prop,value in [(grid,"node_a",node_a),(grid,"node_b",node_b),(grid,"door",gate),(mission,"power_grid",grid),(switch,"barrier",barrier)]:
    if actor.get_editor_property(prop)!=value:raise RuntimeError("Missing link "+prop)
pp=spawn(unreal.PostProcessVolume,"PowerExposure",(0,0,150))
pp.set_editor_property("unbound",True)
settings=pp.get_editor_property("settings")
settings.set_editor_property("override_auto_exposure_bias",True)
settings.set_editor_property("auto_exposure_bias",-1.0)
pp.set_editor_property("settings",settings)
volume=spawn(unreal.NavMeshBoundsVolume,"PowerNavigation",(100,0,150))
_,e=volume.get_actor_bounds(False)
if min(e.x,e.y,e.z)<=1:raise RuntimeError("Invalid nav brush")
s=volume.get_actor_scale3d()
volume.set_actor_scale3d(unreal.Vector(s.x*1500/e.x,s.y*1300/e.y,s.z*350/e.z))
if not levels.save_current_level():raise RuntimeError("Could not save power sector")
unreal.log("DEFECT_POWER_GEOMETRY_SAVED")
