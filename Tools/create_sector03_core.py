"""Create final core chamber: one terminal releases guards, only neutralizing all opens the exit."""
import unreal
MAP="/Game/Defect/Maps/Lvl_Sector03_Core"
MATS="/Game/Defect/Blockout/Sector01/"
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
assets=unreal.EditorAssetLibrary
if assets.does_asset_exist(MAP):raise RuntimeError("Core map already exists; refusing to overwrite")
if not levels.new_level(MAP):raise RuntimeError("Could not create core sector")
cube=unreal.load_asset("/Engine/BasicShapes/Cube.Cube")
def mat(name):return unreal.load_asset(MATS+name)
floor_mat=mat("MI_SectorFloor");wall_mat=mat("MI_SectorWall");ceiling_mat=mat("MI_SectorCeiling")
amber=mat("MI_SecurityAmber");teal=mat("MI_MaintenanceTeal");blue=mat("MI_PowerBlue")
def cls(name):return unreal.load_class(None,"/Script/DEFECT."+name)
def spawn(c,label,pos,rot=(0,0,0)):
    a=actors.spawn_actor_from_class(c,unreal.Vector(*pos),unreal.Rotator(*rot))
    if not a:raise RuntimeError("Spawn failed "+label)
    a.set_actor_label(label);return a
def block(label,pos,size,material=wall_mat):
    a=spawn(unreal.StaticMeshActor,label,pos);mesh=a.static_mesh_component
    mesh.set_static_mesh(cube);mesh.set_material(0,material)
    mesh.set_editor_property("mobility",unreal.ComponentMobility.STATIC)
    mesh.set_collision_profile_name("BlockAll")
    a.set_actor_scale3d(unreal.Vector(*(n/100 for n in size)))
    return a
def floor(name,x0,x1,y0,y1):
    x=(x0+x1)/2;y=(y0+y1)/2
    block(name+"_Floor",(x,y,-20),(x1-x0,y1-y0,40),floor_mat)
    ceiling=block(name+"_Ceiling",(x,y,330),(x1-x0,y1-y0,20),ceiling_mat)
    ceiling.static_mesh_component.set_editor_property("can_ever_affect_navigation",False)
def wall_x(label,x,y0,y1,material=wall_mat):
    block(label,(x,(y0+y1)/2,160),(20,y1-y0,320),material)
def wall_y(label,y,x0,x1,material=wall_mat):
    block(label,((x0+x1)/2,y,160),(x1-x0,20,320),material)
def sign(label,pos,text,color=(225,230,240),size=20,yaw=180):
    a=spawn(unreal.TextRenderActor,label,pos,(0,0,yaw));c=a.get_component_by_class(unreal.TextRenderComponent)
    c.set_text(text);c.set_world_size(size);c.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
    c.set_text_render_color(unreal.Color(r=color[0],g=color[1],b=color[2],a=255));return a
def light(label,pos,color,intensity=2200,radius=1000,material=wall_mat):
    a=spawn(unreal.PointLight,label,pos);c=a.get_component_by_class(unreal.PointLightComponent)
    c.set_editor_property("mobility",unreal.ComponentMobility.MOVABLE)
    c.set_editor_property("intensity_units",unreal.LightUnits.LUMENS)
    c.set_editor_property("intensity",float(intensity))
    c.set_editor_property("attenuation_radius",float(radius))
    c.set_editor_property("light_color",unreal.Color(r=color[0],g=color[1],b=color[2],a=255))
    block(label+"_Fixture",(pos[0],pos[1],314),(100,32,12),material)

floor("Entry",-1150,-600,-180,180)
wall_x("EntryBack",-1160,-180,180);wall_y("EntryLeft",-190,-1150,-600);wall_y("EntryRight",190,-1150,-600)
spawn(unreal.PlayerStart,"CoreStart",(-1000,0,105))
sign("EntryTitle",(-630,0,260),"SECTOR 03 | CORE CHAMBER",(180,235,255),18)
light("EntryLight",(-950,0,275),(185,220,255),1600,850,blue)
spawn(cls("DefectEnergyCell"),"CoreSupply",(-820,105,30))
floor("Arena",-600,1000,-650,650)
wall_x("ArenaEntryN",-610,-650,-180);wall_x("ArenaEntryS",-610,180,650)
wall_x("ArenaExitN",1010,-650,-100);wall_x("ArenaExitS",1010,100,650)
terminal=spawn(cls("DefectTarget"),"CoreTerminal",(-350,0,90))
sign("CoreTerminalSign",(-340,0,200),"CORE CONTROL | E",(255,205,100),16)
block("CoreBase",(150,0,35),(260,260,70),amber)
block("CoreHousing",(150,0,170),(180,180,200),blue)
sign("CoreLabel",(45,0,255),"CORE",(150,225,255),26)
block("CoverNorth",(450,-200,70),(140,140,140),amber)
block("CoverSouth",(450,200,70),(140,140,140),amber)
for y,side in [(-650,"North"),(650,"South")]:
    wall_y("Arena"+side+"West",y,-600,-150)
    wall_y("Arena"+side+"East",y,50,1000)
    door=spawn(cls("DefectDoor"),"GuardBay"+side,(-50,y,150),(0,0,90))
    door.set_editor_property("terminal",terminal)
    outer=y+(-350 if y<0 else 350)
    floor("Bay"+side,-450,450,min(y,outer),max(y,outer))
    wall_x("Bay"+side+"West",-460,min(y,outer),max(y,outer))
    wall_x("Bay"+side+"East",460,min(y,outer),max(y,outer))
    wall_y("Bay"+side+"Back",outer,-450,450,amber)
    sign("Bay"+side+"Sign",(-50,y+(15 if y<0 else -15),265),"SECURITY BAY",(255,120,80),16,90 if y<0 else -90)
    light("Bay"+side+"Light",(-50,y+(-210 if y<0 else 210),275),(255,120,85),1800,700,amber)
for name,x,y in [("CoreGuard01",-240,-850),("CoreGuard02",160,-850),("CoreGuard03",-50,850)]:
    a=spawn(cls("DefectRobot"),name,(x,y,100));a.set_editor_property("hostile",True)
light("ArenaWest",(-350,-300,275),(180,220,255),2200,1100,blue)
light("ArenaEast",(450,300,275),(180,220,255),2200,1100,blue)
light("CoreGlow",(150,0,283),(80,180,255),1200,750,blue)
exit_gate=spawn(cls("DefectDoor"),"CoreExitGate",(1010,0,150))
sign("ExitGateSign",(960,0,263),"EVACUATION | CLEAR SECURITY",(120,255,180),15)
floor("Exit",1000,1550,-200,200)
wall_y("ExitLeft",-210,1000,1550);wall_y("ExitRight",210,1000,1550);wall_x("ExitEnd",1560,-200,200)
sign("EvacSign",(1500,0,237),"EVACUATION",(75,255,160),23)
light("ExitLight",(1320,0,275),(130,255,200),1800,850,teal)
mission=spawn(cls("DefectLabObjective"),"CoreObjective",(1430,0,105))
mission.set_editor_property("core_terminal",terminal)
mission.set_editor_property("final_gate",exit_gate)
mission.set_editor_property("mission_name","CORE CHAMBER")
pp=spawn(unreal.PostProcessVolume,"CoreExposure",(0,0,150))
pp.set_editor_property("unbound",True)
settings=pp.get_editor_property("settings")
settings.set_editor_property("override_auto_exposure_bias",True);settings.set_editor_property("auto_exposure_bias",-1.0)
pp.set_editor_property("settings",settings)
volume=spawn(unreal.NavMeshBoundsVolume,"CoreNavigation",(150,0,150))
_,e=volume.get_actor_bounds(False)
s=volume.get_actor_scale3d();volume.set_actor_scale3d(unreal.Vector(s.x*1600/e.x,s.y*1150/e.y,s.z*350/e.z))
if not levels.save_current_level():raise RuntimeError("Could not save core map")
unreal.log("DEFECT_CORE_GEOMETRY_SAVED")
