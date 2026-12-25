"""Blender headless assembly/export of the reusable ceiling fixture Sculta model."""
import bpy,bmesh,json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];TEMP=ROOT/"Saved"/"EnvironmentArt";SOURCE=ROOT/"ArtSource"/"Environment"
bpy.ops.wm.read_factory_settings(use_empty=True);s=bpy.context.scene;s.unit_settings.system="METRIC";s.unit_settings.scale_length=1
bpy.ops.import_scene.gltf(filepath=str(TEMP/"lamp.glb"))
parts=[o for o in s.objects if o.type=="MESH"]
for o in parts:
    w=o.matrix_world.copy();o.parent=None;o.matrix_world=w;o.data=o.data.copy()
    bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
    bpy.ops.object.transform_apply(location=False,rotation=True,scale=True)
    bm=bmesh.new();bm.from_mesh(o.data);bmesh.ops.remove_doubles(bm,verts=list(bm.verts),dist=1e-6)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    assert all(e.is_manifold for e in bm.edges),o.name
    bmesh.ops.triangulate(bm,faces=list(bm.faces));bm.to_mesh(o.data);bm.free()
tri=sum(len(o.data.polygons) for o in parts);assert tri<=250,tri
bpy.ops.wm.save_as_mainfile(filepath=str(SOURCE/"lamp.blend"))
bpy.ops.object.select_all(action='DESELECT');copies=[]
for o in parts:
    d=o.copy();d.data=o.data.copy();s.collection.objects.link(d);d.select_set(True);copies.append(d)
bpy.context.view_layer.objects.active=copies[0];bpy.ops.object.join()
o=bpy.context.object;o.name="SM_IndustrialLamp";o.data.name=o.name
s.cursor.location=(0,0,0);bpy.ops.object.origin_set(type='ORIGIN_CURSOR')
assert len(o.data.materials)==2,[m.name for m in o.data.materials]
bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT');bpy.ops.uv.smart_project(island_margin=0.03);bpy.ops.object.mode_set(mode='OBJECT')
assert .99<o.dimensions.x<1.01 and .31<o.dimensions.y<.33 and .11<o.dimensions.z<.13,list(o.dimensions)
bpy.ops.export_scene.fbx(filepath=str(SOURCE/"SM_IndustrialLamp.fbx"),use_selection=True,object_types={'MESH'},apply_unit_scale=True,axis_forward='-Y',axis_up='Z',bake_anim=False,mesh_smooth_type='FACE')
before=set(s.objects);bpy.ops.import_scene.fbx(filepath=str(SOURCE/"SM_IndustrialLamp.fbx"))
new=[m for m in s.objects if m not in before and m.type=="MESH"];assert len(new)==1
m=new[0];m.data.calc_loop_triangles();assert len(m.data.loop_triangles)==tri and len(m.data.materials)==2
print("DEFECT_LAMP_BLENDER_VERIFIED",json.dumps({"triangles":tri,"dimensions_m":list(m.dimensions),"materials":2}))
