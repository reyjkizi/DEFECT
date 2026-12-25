"""Verify layout/materials, then capture the finished campaign in one editor process."""
from pathlib import Path
import runpy,os
tools=Path(__file__).resolve().parent
os.environ["DEFECT_ENV_ART"]="verify"
runpy.run_path(str(tools/"verify_environment_art.py"),run_name="__main__")
runpy.run_path(str(tools/"preview_environment_art.py"),run_name="__main__")
