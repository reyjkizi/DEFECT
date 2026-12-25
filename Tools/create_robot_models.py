"""Run with Blender --background --python Tools/create_robot_models.py.
Sculta GLBs: Saved/RobotArt; editable sources + joined UE FBX: ArtSource/Robots.
"""
import bpy, bmesh, math, json
from pathlib import Path
from mathutils import Vector
ROOT=Path(__file__).resolve().parents[1]
SOURCE=ROOT/"ArtSource"/"Robots"
TEMP=ROOT/"Saved"/"RobotArt"
COLORS={
    "M_DefectMetal":(0.095,0.125,0.15,1),
    "M_DefectArmor":(0.72,0.42,0.075,1),
    "M_DefectRubber":(0.035,0.04,0.045,1),
    "M_DefectIndicator":(0.85,0.02,0.025,1),
}
def check(ok,msg):
    if not ok:raise RuntimeError(msg)
def camera_at(scene,pos,center,scale):
    bpy.ops.object.camera_add(location=pos)
    cam=bpy.context.object;cam.rotation_euler=(Vector(center)-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.type='ORTHO';cam.data.ortho_scale=scale
    scene.camera=cam;return cam
def light(pos,center,power,size):
    bpy.ops.object.light_add(type='AREA',location=pos)
    a=bpy.context.object;a.rotation_euler=(Vector(center)-a.location).to_track_quat('-Z','Y').to_euler()
    a.data.energy=power;a.data.shape='DISK';a.data.size=size
def prepare_materials(name):
    for m in bpy.data.materials:
        if m.name not in COLORS:continue
        c=COLORS[m.name]
        if m.name=="M_DefectIndicator" and name=="scout":c=(0.015,0.35,0.90,1)
        m.diffuse_color=c;m.use_nodes=True
        bs=next(n for n in m.node_tree.nodes if n.type=='BSDF_PRINCIPLED')
        bs.inputs["Base Color"].default_value=c
        bs.inputs["Metallic"].default_value={"M_DefectMetal":0.72,"M_DefectArmor":0.28,"M_DefectRubber":0.1,"M_DefectIndicator":0.05}[m.name]
        bs.inputs["Roughness"].default_value={"M_DefectMetal":0.42,"M_DefectArmor":0.56,"M_DefectRubber":0.8,"M_DefectIndicator":0.32}[m.name]
        if m.name=="M_DefectIndicator":
            bs.inputs["Emission Color"].default_value=c
            bs.inputs["Emission Strength"].default_value=1.8
def make(name,asset,budget,offset,scale):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene;scene.unit_settings.system="METRIC";scene.unit_settings.scale_length=1
    bpy.ops.import_scene.gltf(filepath=str(TEMP/(name+".glb")))
    parts=[o for o in scene.objects if o.type=="MESH"]
    check(len(parts)>15,"Sculta assembly missing parts")
    prepare_materials(name)
    # Keep all mechanical objects independently editable, with transforms in meters.
    for o in parts:
        w=o.matrix_world.copy();o.parent=None;o.matrix_world=w;o.location.z+=offset; o.data=o.data.copy()
        bpy.context.view_layer.objects.active=o
        bpy.ops.object.select_all(action='DESELECT');o.select_set(True)
        bpy.ops.object.transform_apply(location=False,rotation=True,scale=True)
        bm=bmesh.new();bm.from_mesh(o.data);bmesh.ops.remove_doubles(bm,verts=list(bm.verts),dist=1e-6)
        bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
        bad=sum(not e.is_manifold for e in bm.edges)
        check(bad==0,f"{name}:{o.name} nonmanifold {bad}")
        bmesh.ops.triangulate(bm,faces=list(bm.faces));bm.to_mesh(o.data);bm.free();o.data.update()
        check(o.data.validate(verbose=False)==False,f"{o.name} invalid mesh")
    verts=[o.matrix_world@v.co for o in parts for v in o.data.vertices]
    mn=[min(v[i] for v in verts) for i in range(3)];mx=[max(v[i] for v in verts) for i in range(3)]
    dims=[mx[i]-mn[i] for i in range(3)]
    tri=sum(len(o.data.polygons) for o in parts)
    check(tri<=budget,f"{name} {tri} > {budget}")
    check(0.75<dims[0]<1.01 and 0.63<dims[1]<0.85 and (1.6<dims[2]<1.85 if name=="guard" else 0.60<dims[2]<0.78),f"{name} wrong axes/scale {dims}")
    # Preview lights and camera live in a separate collection. Source file contains all parts.
    center=(0,0,(mn[2]+mx[2])/2)
    cam=camera_at(scene,(3.4,-4.3,2.7),center,scale)
    light((2.8,-2.5,3.8),center,530,3);light((-2.4,-1.2,2.0),center,350,2.4);light((0,3.0,3.5),center,600,2.5)
    scene.world=bpy.data.worlds.new("PreviewWorld");scene.world.use_nodes=True
    scene.world.node_tree.nodes["Background"].inputs[0].default_value=(0.07,0.085,0.12,1)
    scene.world.node_tree.nodes["Background"].inputs[1].default_value=0.65
    scene.render.engine="BLENDER_EEVEE";scene.render.resolution_x=760;scene.render.resolution_y=760;scene.render.resolution_percentage=100
    scene.render.image_settings.file_format='PNG';scene.render.filepath=str(TEMP/(name+"-blender.png"))
    bpy.ops.wm.save_as_mainfile(filepath=str(SOURCE/(name+".blend")))
    bpy.ops.render.render(write_still=True)
    # Export duplicate joined geometry; originals remain intact in the .blend.
    bpy.ops.object.select_all(action='DESELECT')
    copies=[]
    for o in parts:
        dup=o.copy();dup.data=o.data.copy();scene.collection.objects.link(dup);copies.append(dup);dup.select_set(True)
    bpy.context.view_layer.objects.active=copies[0];bpy.ops.object.join()
    mesh=bpy.context.object;mesh.name=asset;mesh.data.name=asset
    scene.cursor.location=(0,0,0);bpy.ops.object.origin_set(type='ORIGIN_CURSOR')
    # Deduplicate slots by their exact names (Sculta GLB already uses shared materials).
    slots=list(mesh.data.materials);check(len(slots)==4,f"{name} material slots {len(slots)}")
    check(set(m.name for m in slots)==set(COLORS),f"unexpected materials {[m.name for m in slots]}")
    bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(island_margin=0.03);bpy.ops.object.mode_set(mode='OBJECT')
    check(len(mesh.data.uv_layers)>0,"UV map missing")
    bpy.ops.export_scene.fbx(filepath=str(SOURCE/(asset+".fbx")),use_selection=True,object_types={'MESH'},apply_unit_scale=True,
                             axis_forward='-Y',axis_up='Z',add_leaf_bones=False,bake_anim=False,mesh_smooth_type='FACE')
    # Fresh import checks independent scale and mesh stats.
    bpy.ops.object.select_all(action='DESELECT')
    before=set(scene.objects);bpy.ops.import_scene.fbx(filepath=str(SOURCE/(asset+".fbx")))
    imported=[o for o in scene.objects if o not in before and o.type=="MESH"]
    check(len(imported)==1,"FBX not one mesh")
    imp=imported[0];iv=[imp.matrix_world@v.co for v in imp.data.vertices]
    idims=[max(v[i] for v in iv)-min(v[i] for v in iv) for i in range(3)]
    check(all(abs(a-b)<0.005 for a,b in zip(dims,idims)),f"FBX reimport bounds {idims} vs {dims}")
    imp.data.calc_loop_triangles();check(len(imp.data.loop_triangles)==tri,"FBX triangle change")
    check(len(imp.data.materials)==4 and len(imp.data.uv_layers)>0,"FBX materials/UV lost")
    out={"name":asset,"parts":len(parts),"triangles":tri,"materials":len(slots),"dimensions_m":dims,"reimport_dimensions_m":idims}
    print("DEFECT_ROBOT_BLENDER_VERIFIED "+json.dumps(out))
    return out
results=[make("guard","SM_Guard",3000,-0.15,2.35),make("scout","SM_Scout",2000,-0.085,1.20)]
(TEMP/"robot_stats.json").write_text(json.dumps(results,indent=2),encoding="utf-8")
