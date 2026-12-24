"""Expand Sector01 with optional supply room, readable tutorials and a final transfer checkpoint."""
import unreal
MAP="/Game/Defect/Maps/Lvl_Sector01"
MATS="/Game/Defect/Blockout/Sector01"
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if not levels.load_level(MAP):raise RuntimeError("Cannot load Sector01")
labels={a.get_actor_label():a for a in actors.get_all_level_actors()}
if "CheckpointGate" in labels or "SupplyCell" in labels:raise RuntimeError("Expansion is already present")
if not {"Security_South","PowerEnd","ExitSign","SectorObjective","SectorNavigation"}.issubset(labels):
    raise RuntimeError("Unexpected original geometry")
cube=unreal.load_asset("/Engine/BasicShapes/Cube.Cube")
floor_mat=unreal.load_asset(MATS+"/MI_SectorFloor")
wall_mat=unreal.load_asset(MATS+"/MI_SectorWall")
ceiling_mat=unreal.load_asset(MATS+"/MI_SectorCeiling")
security_mat=unreal.load_asset(MATS+"/MI_SecurityAmber")
tech_mat=unreal.load_asset(MATS+"/MI_MaintenanceTeal")
power_mat=unreal.load_asset(MATS+"/MI_PowerBlue")
assert all((cube,floor_mat,wall_mat,ceiling_mat,security_mat,tech_mat,power_mat))
def cls(name):
    c=unreal.load_class(None,"/Script/DEFECT."+name)
    if not c:raise RuntimeError("Missing class "+name)
    return c
def spawn(c,label,pos,rot=(0,0,0)):
    a=actors.spawn_actor_from_class(c,unreal.Vector(*pos),unreal.Rotator(*rot))
    if not a:raise RuntimeError("Spawn failed: "+label)
    a.set_actor_label(label);return a
def move(a,pos,size=None):
    a.set_actor_location(unreal.Vector(*pos),False,True)
    if size:a.set_actor_scale3d(unreal.Vector(*(n/100 for n in size)))
def block(label,pos,size,mat=wall_mat):
    a=spawn(unreal.StaticMeshActor,label,pos);mesh=a.static_mesh_component
    mesh.set_static_mesh(cube);mesh.set_material(0,mat)
    mesh.set_editor_property("mobility",unreal.ComponentMobility.STATIC)
    mesh.set_collision_profile_name("BlockAll")
    a.set_actor_scale3d(unreal.Vector(*(n/100 for n in size)))
    return a
def shell(name,x0,x1,y0,y1):
    x=(x0+x1)/2;y=(y0+y1)/2
    block(name+"_Floor",(x,y,-20),(x1-x0,y1-y0,40),floor_mat)
    a=block(name+"_Ceiling",(x,y,330),(x1-x0,y1-y0,20),ceiling_mat)
    a.static_mesh_component.set_editor_property("can_ever_affect_navigation",False)
def xwall(label,x,y0,y1,mat=wall_mat):
    return block(label,(x,(y0+y1)/2,160),(20,y1-y0,320),mat)
def ywall(label,y,x0,x1,mat=wall_mat):
    return block(label,((x0+x1)/2,y,160),(x1-x0,20,320),mat)
def sign(label,pos,caption,color=(220,225,235),size=19,yaw=180):
    a=spawn(unreal.TextRenderActor,label,pos,(0,0,yaw))
    c=a.get_component_by_class(unreal.TextRenderComponent)
    c.set_text(caption);c.set_world_size(size)
    c.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
    c.set_text_render_color(unreal.Color(r=color[0],g=color[1],b=color[2],a=255))
    return a
def light(label,pos,color,lumens,radius):
    a=spawn(unreal.PointLight,label,pos);c=a.get_component_by_class(unreal.PointLightComponent)
    c.set_editor_property("mobility",unreal.ComponentMobility.MOVABLE)
    c.set_editor_property("intensity_units",unreal.LightUnits.LUMENS)
    c.set_editor_property("intensity",float(lumens));c.set_editor_property("attenuation_radius",float(radius))
    c.set_editor_property("light_color",unreal.Color(r=color[0],g=color[1],b=color[2],a=255))
    c.set_editor_property("cast_shadows",True)
    return a

# Teach close to the action, rather than stopping the player with a modal.
sign("IntroMovement",(-930,0,210),"WASD / MOUSE  |  SPACE",(210,230,255),13)
sign("IntroImplant",(-930,0,177),"LMB x2 WEAKEN  |  E CAPTURE",(115,240,222),13)
sign("IntroAlly",(-815,-310,235),"F HOLD / FOLLOW  |  G RECALL",(90,235,245),14)
sign("IntroScout",(1045,-205,225),"E CONTROL SCOUT  |  Q RETURN",(90,240,225),13)
sign("IntroField",(3640,700,232),"E DISRUPT - 6 SECONDS",(255,190,85),14)
# Optional supply branch. Replace only the known generated south wall with a split opening.
move(labels["Security_South"],(-790,-610,160),(220,20,320))
ywall("SupplyJoinEast",-610,-320,900,security_mat)
shell("Supply",-780,-220,-1200,-600)
xwall("SupplyWest",-790,-1200,-600,tech_mat)
xwall("SupplyEast",-210,-1200,-600,tech_mat)
ywall("SupplyBack",-1210,-780,-220,tech_mat)
block("SupplyCrate",(-690,-1080,65),(100,120,130),wall_mat)
block("SupplyCrateB",(-300,-930,55),(100,110,110),wall_mat)
sign("SupplyEntrySign",(-500,-595,245),"SUPPLIES / OPTIONAL",(100,255,175),18,90)
sign("SupplyCellSign",(-500,-1140,185),"ENERGY CELL +40",(100,255,175),20,90)
spawn(cls("DefectEnergyCell"),"SupplyCell",(-500,-1050,40))
light("SupplyLight",(-500,-920,275),(138,255,185),1650,850)
block("SupplyFixture",(-500,-920,314),(100,32,12),tech_mat)
# Keep the south relay approach clear even when the player stands near the relay.
move(labels["SectorReserve"],(-100,420,100))
# Expand beyond the old exit: a guarded checkpoint, two approaches around a central obstruction.
move(labels["PowerEnd"],(4510,375,160),(20,250,320))
xwall("CheckpointJoinNorth",4510,900,1150,power_mat)
shell("Checkpoint",4500,5800,250,1150)
ywall("CheckpointSouth",240,4500,5800,security_mat)
ywall("CheckpointNorth",1160,4500,5800,security_mat)
xwall("CheckpointGateSouth",5800,250,600,security_mat)
xwall("CheckpointGateNorth",5800,800,1150,security_mat)
block("CheckpointCover",(5000,700,100),(220,300,200),security_mat)
block("CheckpointCoverB",(5500,1090,65),(160,110,130),wall_mat)
guard=spawn(cls("DefectRobot"),"CheckpointGuard",(5260,995,100))
guard.set_editor_property("hostile",True)
spawn(cls("DefectRobot"),"CheckpointRecruit",(5100,325,100)).set_editor_property("hostile",True)
terminal=spawn(cls("DefectTarget"),"CheckpointTerminal",(5530,970,90))
gate=spawn(cls("DefectDoor"),"CheckpointGate",(5800,700,150));gate.set_editor_property("terminal",terminal)
relay=spawn(cls("DefectAllyRelay"),"CheckpointRelay",(5530,430,6));relay.set_editor_property("door",gate)
sign("CheckpointEntry",(4560,700,265),"TRANSFER CHECKPOINT",(255,190,80),20)
sign("CheckpointTerminalSign",(5620,970,180),"TERMINAL / E",(255,190,80),15)
sign("CheckpointRelaySign",(5620,430,155),"ALLY RELAY / F",(90,235,245),15)
sign("CheckpointGateSign",(5740,700,270),"TRANSFER GATE",(220,255,210),18)
light("CheckpointLightA",(4770,700,275),(255,205,145),1800,1000)
light("CheckpointLightB",(5520,700,275),(255,225,175),2400,1100)
block("CheckpointFixtureA",(4770,700,314),(100,32,12),security_mat)
block("CheckpointFixtureB",(5520,700,314),(100,32,12),security_mat)
# Safe buffer beyond the gate; objective is now behind it.
shell("Transfer",5800,6250,550,850)
ywall("TransferSouth",540,5800,6250,power_mat)
ywall("TransferNorth",860,5800,6250,power_mat)
xwall("TransferBack",6260,550,850,power_mat)
move(labels["ExitSign"],(6210,700,240))
labels["ExitSign"].get_component_by_class(unreal.TextRenderComponent).set_text("EVACUATION")
light("TransferLight",(6060,700,275),(130,255,200),1600,750)
block("TransferFixture",(6060,700,314),(100,32,12),tech_mat)
mission=labels["SectorObjective"]
move(mission,(6100,700,105));mission.set_editor_property("final_gate",gate)
if mission.get_editor_property("final_gate")!=gate or gate.get_editor_property("terminal")!=terminal or relay.get_editor_property("door")!=gate:
    raise RuntimeError("Checkpoint linkage failed")
nav=labels["SectorNavigation"]
_,extent=nav.get_actor_bounds(False)
scale=nav.get_actor_scale3d()
move(nav,(2300,0,150))
nav.set_actor_scale3d(unreal.Vector(scale.x*4000/extent.x,scale.y*1350/extent.y,scale.z*350/extent.z))
if not levels.save_current_level():raise RuntimeError("Save failed")
unreal.log("DEFECT_EXPANSION_GEOMETRY_SAVED: tutorials, supply room, checkpoint, final gate and new exit.")