from pathlib import Path
import csv
root=Path(__file__).resolve().parent
a=list(csv.DictReader((root/'frac1024.csv').open()))
assert len(a)==165
(root.parent.parent/'Source/Plugins/SyntheticBuilding/SyntheticBuildingFilters/FZVolumes.inc').write_text(''.join(f"{r['f']}, // {r['i']} {r['j']} {r['k']}\n" for r in a))
