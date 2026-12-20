"""Reimport just the anglerfish and its six clips."""
from pathlib import Path
import runpy

runpy.run_path(str(Path(__file__).with_name("import_perch.py")),init_globals={"species_key":"Angler"})
