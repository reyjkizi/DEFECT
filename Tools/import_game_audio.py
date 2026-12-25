"""Import original 24 kHz mono sound effects and confirm persisted wave assets."""
import unreal
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];DEST="/Game/Defect/Audio"
assets=unreal.EditorAssetLibrary;tools=unreal.AssetToolsHelpers.get_asset_tools()
for path in sorted((ROOT/"ArtSource"/"Audio").glob("SFX_*.wav")):
    target=DEST+"/"+path.stem
    if not assets.does_asset_exist(target):
        task=unreal.AssetImportTask()
        task.set_editor_property("filename",str(path));task.set_editor_property("destination_path",DEST)
        task.set_editor_property("destination_name",path.stem);task.set_editor_property("automated",True);task.set_editor_property("save",True)
        tools.import_asset_tasks([task])
    sound=unreal.load_asset(target)
    assert isinstance(sound,unreal.SoundWave),target
    assert 0.08<float(sound.get_editor_property("duration"))<2,target
    assets.save_loaded_asset(sound,False)
    unreal.log("DEFECT_AUDIO_IMPORTED: "+path.stem+" "+str(sound.get_editor_property("duration")))
# Record actual text-render captions and inspect the default font for localized world signage.
font=unreal.load_asset("/Engine/EngineFonts/RobotoDistanceField")
if font:
    opt=font.get_editor_property("import_options")
    unreal.log("DEFECT_FONT_DEFAULT: "+str(len(font.get_editor_property("characters")))+" range="+str(opt.get_editor_property("unicode_range"))+" chars="+str(opt.get_editor_property("chars"))[:180])
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem);actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for name in ["Lvl_Sector01","Lvl_Sector02_Power","Lvl_Sector03_Core","Lvl_CaptureLab"]:
    assert levels.load_level("/Game/Defect/Maps/"+name)
    captions={a.get_actor_label():str(a.get_component_by_class(unreal.TextRenderComponent).get_editor_property("text")) for a in actors.get_all_level_actors() if isinstance(a,unreal.TextRenderActor)}
    unreal.log("DEFECT_SIGN_INVENTORY: "+name+" "+repr(captions))
