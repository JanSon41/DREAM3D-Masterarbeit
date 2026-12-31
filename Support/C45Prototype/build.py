"""Run from a Linux build with compile_commands.json and shared OrientationLib."""
import os,json,shlex,subprocess
from pathlib import Path
build=Path(os.environ['BUILD']).resolve()
root=Path(__file__).resolve().parents[2]
c=next(i['command'] for i in json.load(open(build/'compile_commands.json')) if i['file'].endswith('/MatchCrystallography.cpp'))
cmd=shlex.split(c.split(' -o ')[0])+['-O2']
b=str(build/'Bin')
subprocess.run(cmd+['-I'+str(root/'Source/Plugins/SyntheticBuilding/SyntheticBuildingFilters'),str(Path(__file__).with_name('test.cpp')),'-L'+b,'-Wl,-rpath,'+b,'-lOrientationLib','-lSIMPLib','-lQt5Core','-lEbsdLib','-lH5Support','-o','two-cubic'],check=True)
