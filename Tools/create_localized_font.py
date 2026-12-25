"""Register UE's bundled open Roboto font privately, then invoke the editor-only font tool."""
import unreal,ctypes
from pathlib import Path
ttf=Path(unreal.Paths.engine_content_dir()).resolve()/"Slate"/"Fonts"/"Roboto-Bold.ttf"
assert ttf.exists(),ttf
ctypes.windll.gdi32.AddFontResourceExW(str(ttf),0x10,0)
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
unreal.SystemLibrary.execute_console_command(world,"DEFECT.CreateSignFont")
font=unreal.load_asset("/Game/Defect/UI/F_DefectSigns")
assert font is not None,"localized font asset missing"
unreal.log("DEFECT_FONT_ASSET: "+str(len(font.get_editor_property("characters")))+" glyph slots")
