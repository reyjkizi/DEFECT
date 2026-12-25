"""Build low-poly device FBXs from Sculta GLBs; preserve editable parts."""
import bpy,bmesh,json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];TEMP=ROOT/"Saved"/"DeviceArt";SOURCE=ROOT/"ArtSource"/"Devices"
MODELS={"terminal":("SM_Terminal",550,(1,.8,1.8)),"panel":("SM_ServicePanel",350,(.21,.75,.7)),"switch":("SM_FieldSwitch",550,(1,.42,3)),"cell":("SM_EnergyCell",350,(.32,.32,.50)),"relay":("SM_Relay",350,(1.6,1.6,.14)),"core":("SM_Core",800,(1.8,1.8,2))}
stats={}
for key,(name,budget,size) in MODELS.items():
    bpy.ops.wm.read_factory_settings(use_empty=True);s=bpy.context.scene;s.unit_settings.system="METRIC";s.unit_settings.scale_length=1
    bpy.ops.import_scene.gltf(filepath=str(TEMP/(key+".glb")))
    parts=[o for o in s.objects if o.type=="MESH"];assert parts
    for o in parts:
        w=o.matrix_world.copy();o.parent=None;o.matrix_world=w;o.data=o.data.copy()
        bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
        bpy.ops.object.transform_apply(location=False,rotation=True,scale=True)
        bm=bmesh.new();bm.from_mesh(o.data);bmesh.ops.remove_doubles(bm,verts=list(bm.verts),dist=1e-6)
        bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces));assert all(e.is_manifold for e in bm.edges),o.name
        bmesh.ops.triangulate(bm,faces=list(bm.faces));bm.to_mesh(o.data);bm.free()
    tri=sum(len(o.data.polygons) for o in parts);assert 0<tri<=budget,(name,tri,budget)
    bpy.ops.wm.save_as_mainfile(filepath=str(SOURCE/(key+".blend")))
    bpy.ops.object.select_all(action='DESELECT')
    for o in parts:o.select_set(True)
    bpy.context.view_layer.objects.active=parts[0];bpy.ops.object.join()
    o=bpy.context.object;o.name=name;o.data.name=name;s.cursor.location=(0,0,0);bpy.ops.object.origin_set(type='ORIGIN_CURSOR')
    assert 2<=len(o.data.materials)<=4
    bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT');bpy.ops.uv.smart_project(island_margin=.025);bpy.ops.object.mode_set(mode='OBJECT')
    assert all(abs(d-e)<.05 for d,e in zip(o.dimensions,size)),(name,list(o.dimensions),size)
    bpy.ops.export_scene.fbx(filepath=str(SOURCE/(name+".fbx")),use_selection=True,object_types={'MESH'},apply_unit_scale=True,axis_forward='-Y',axis_up='Z',bake_anim=False,mesh_smooth_type='FACE')
    before=set(s.objects);bpy.ops.import_scene.fbx(filepath=str(SOURCE/(name+".fbx")))
    new=[m for m in s.objects if m not in before and m.type=="MESH"];assert len(new)==1
    m=new[0];m.data.calc_loop_triangles();assert len(m.data.loop_triangles)==tri
    stats[name]={"triangles":tri,"dimensions_m":[round(x,4) for x in m.dimensions],"materials":len(m.data.materials)}
    print("DEFECT_DEVICE_BLENDER_VERIFIED",name,stats[name],flush=True)
(TEMP/"stats.json").write_text(json.dumps(stats,indent=2),encoding="utf-8")
