"""Blender background entry point. Optionally pass a subset after --."""
import runpy
import sys
from pathlib import Path

tools = Path(__file__).resolve().parent
sys.path.insert(0,str(tools))
from fish_species import species

keys = sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else list(species)
for key in keys:
    assert key in species, key
    runpy.run_path(str(tools/"perch.py"),init_globals={"species_key":key})
