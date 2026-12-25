"""Run the complete campaign with gameplay audio dispatch logging enabled."""
from pathlib import Path
import unreal,runpy
w=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
unreal.SystemLibrary.execute_console_command(w,"Log LogDEFECT Verbose")
runpy.run_path(str(Path(__file__).resolve().parent/"verify_campaign.py"),run_name="__main__")
