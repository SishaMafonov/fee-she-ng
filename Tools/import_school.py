"""Import the additional fish and their animations into UE 4.27."""
from pathlib import Path
import runpy

for key in ("Crucian","Carp","Bream","Pike","Zander","Eel","Catfish","Beluga","Angler"):
    runpy.run_path(str(Path(__file__).with_name("import_perch.py")),init_globals={"species_key":key})
