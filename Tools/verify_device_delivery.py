"""Confirm original environment layout and then real device-art state in PIE."""
from pathlib import Path
import runpy,os
tools=Path(__file__).resolve().parent
os.environ["DEFECT_ENV_ART"]="verify"
runpy.run_path(str(tools/"verify_environment_art.py"),run_name="__main__")
runpy.run_path(str(tools/"verify_interactive_art.py"),run_name="__main__")
