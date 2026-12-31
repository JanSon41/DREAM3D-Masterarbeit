"""Generate absolute paths appropriate to this machine. Does not launch DREAM3D."""
import sys
from pathlib import Path
if len(sys.argv)!=2:raise SystemExit('python examples.py NEW_FOLDER')
sys.argv.insert(1,'unused')
from test import pipeline,out,json
for name,opts in [('cubic',{}),('isotropic',{'mode':1}),('two',{'two':True}),('plates',{'two':True,'plates':True}),('empirical',{'mode':2,'angle':out/'deg_Phase_1.txt'})]:
 p=pipeline(name,**opts)
 p['PipelineBuilder']['Number_Filters']=len(p)-1
 with (out/(name+'.json')).open('x') as stream:json.dump(p,stream,indent=2)
