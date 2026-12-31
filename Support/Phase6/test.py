"""Public synthetic tests. Run with Python 3, PipelineRunner path and empty output folder."""
import json,sys,subprocess
from pathlib import Path
import numpy as np,h5py
from scipy.spatial.transform import Rotation as R
here=Path(__file__).resolve().parent
cu=here.parent/'CuResearch'
sys.path.insert(0,str(cu))
from reference import full,geometry
runner=Path(sys.argv[1]).resolve()
out=Path(sys.argv[2]).resolve()
out.mkdir(parents=True,exist_ok=True)
def load(p):return json.loads(p.read_text(encoding='utf-8-sig'))
def path(name,m='Grain Data',d='SyntheticVolumeDataContainer'):
 return {'Attribute Matrix Name':m,'Data Container Name':d,'Data Array Name':name}
def ensemble(n):return path(n,'CellEnsembleData','StatsGeneratorDataContainer')
def plate():
 t=dict(Filter_Name='InsertTransformationPhases',Filter_Uuid='{fd6da27d-0f2c-5c35-802f-7d6ce1ad0ca1}',Filter_Human_Label='Insert Transformation Phases',Filter_Enabled=True,
 ParentPhase=2,TransCrystalStruct=6,DefineHabitPlane=1,UseAllVariants=1,CoherentFrac=1.,PeninsulaFrac=0.,
 TransformationPhaseHabitPlane=dict(x=1,y=1,z=1),TransformationPhaseMisorientation=60.,TransformationPhaseThickness=.2,
 NumTransformationPhasesPerFeature=1,PlateSeed=101,StatsGenCellEnsembleAttributeMatrixPath=ensemble(''),
 CellFeatureAttributeMatrixName=path(''),FeatureParentIdsArrayName='ParentIds',NumFeaturesPerParentArrayPath=path('NumFeaturesPerParent'),
 NumFeaturesArrayPath=path('NumFeatures','CellEnsembleData'))
 for k in ('PhaseTypes','ShapeTypes','CrystalStructures'):t[k+'ArrayPath']=ensemble(k)
 for k in ('AvgQuats','Centroids','EquivalentDiameters','FeaturePhases','FeatureEulerAngles'):t[k+'ArrayPath']=path(k.removeprefix('Feature'))
 for k in ('FeatureIds','CellPhases','CellEulerAngles'):t[k+'ArrayPath']=path(k.removeprefix('Cell'),'CellData')
 return t
def execute(p,name):
 p['PipelineBuilder']['Number_Filters']=len(p)-1
 f=out/(name+'.json')
 f.write_text(json.dumps(p,indent=2))
 r=subprocess.run([str(runner),'-p',str(f)],cwd=out,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=420)
 log=r.stdout.decode(errors='replace')
 (out/(name+'.log')).write_text(log)
 if r.returncode or 'Pipeline Complete' not in log:raise RuntimeError(log[-1700:])
def pipeline(name,two=False,plates=False,mode=0,steps=100000,angle='',seed=731,scope=1):
 p=load(here/'two.json') if two else load(next((here.parents[1]/'Support/PrebuiltPipelines/Workshop/Synthetic').glob('(01)*.json')))
 p['0']['MDFSeed']=310
 p['1']['Dimensions']=dict(x=80,y=80,z=80)
 p['3']['PackingSeed']=409
 w=p.pop('5' if two else '7')
 if not two:del p['5'],p['6']
 m=load(cu/'synthetic.json')['1']
 m.pop('AlgorithmVersion',None)
 m.update(OrientationMode=mode,AngleFile=str(angle),IncludeSurfaceFeatures=scope,EnableOrientationOptimization=int(mode==0),UseFixedRandomSeeds=1,InitialOrientationSeed=seed,OptimizationSeed=11,MaxIterations=steps,ODFWeight=.5,WriteOptimizationReport=1,OptimizationReportPath=str(out/(name+'-report.json')))
 p['5']=m
 if plates:
  exports=load(cu/'exports.json')
  p['6']=exports['FindFeatureCentroids']
  p['7']=exports['FindSizes']
  p['8']=plate()
  old=['NeighborList','SharedSurfaceAreaList','NumNeighbors','SurfaceFeatures','MeasuredVolumes','EquivalentDiameters','NumElements','Centroids']
  arrays=[{'Name':k,'Flag':2,'Version':2,'Path':'SyntheticVolumeDataContainer/Grain Data/','Component Dimensions':[3 if k=='Centroids' else 1],'Tuple Dimensions':[1],'Object Type':'float'} for k in old]
  am={'Name':'Grain Data','Type':7,'Flag':1,'Data Arrays':arrays}
  dc={'Name':'SyntheticVolumeDataContainer','Type':0,'Flag':1,'Attribute Matricies':[am]}
  p['9']=dict(Filter_Name='RemoveArrays',Filter_Human_Label='Delete Data',Filter_Uuid='{7b1c8f46-90dd-584a-b3ba-34e16958a7d0}',DataArraysToRemove={'Data Containers':[dc]})
  p['10']=p['4']
  p['11']=p['7']
  p['12']=p['6']
 w.update(OutputFile=str(out/(name+'.dream3d')),WriteXdmfFile=1)
 p[str(len(p)-1)]=w
 return p
def verify(name,two=False,plates=False):
 report=load(out/(name+'-report.json'))
 with h5py.File(out/(name+'.dream3d')) as h:
  dc=h['DataContainers/SyntheticVolumeDataContainer']
  a=dc['Grain Data']
  c=dc['CellData']
  e=a['EulerAngles'][:].astype(float)
  q=a['AvgQuats'][1:].astype(float)
  ids=c['FeatureIds'][...,0]
  ph=a['Phases'][:].ravel()
  assert ids.min()>0 and ids.max()==len(e)-1 and np.array_equal(e[ids],c['EulerAngles'][:])
  assert np.array_equal(ph[ids],c['Phases'][...,0])
  assert np.isfinite(e).all() and abs(np.linalg.norm(q,axis=1)-1).max()<2e-6
  rot=R.from_euler('ZXZ',e[1:]).inv()
  delta=rot.inv()*R.from_quat(q)
  err=delta.magnitude().max()
  assert err<2e-6 and np.max(abs(np.linalg.det(rot.as_matrix())-1))<1e-12
  v=np.bincount(ids.ravel())
  assert v[1:].min()>0
  surf=a['SurfaceFeatures'][:].ravel().astype(bool)
  edges=dict(zip(zip(np.repeat(np.arange(len(e)),a['NumNeighbors'][:].ravel()),a['NeighborList'][:].ravel()),a['SharedSurfaceAreaList'][:].ravel()))
  assert all(i!=j and w>0 and edges[j,i]==w for (i,j),w in edges.items())
  print(name,'features',len(e)-1,'contacts',len(edges)//2,'angle rad',err,'unique',len(np.unique(q,axis=0)),flush=True)
  stats=h['DataContainers/StatsGeneratorDataContainer/CellEnsembleData']
  if plates:
   idx=np.where(ph==3)[0]
   assert len(idx)>0
   par=a['ParentIds'][:].ravel()[idx]
   assert (ph[par]==2).all() and a['NumFeaturesPerParent'][:].max()<=2
   assert np.array_equal(np.bincount(par,minlength=len(ph))[1:],a['NumFeaturesPerParent'][1:].ravel())
   assert dc['CellEnsembleData/CrystalStructures'][3,0]==stats['CrystalStructures'][3,0]==6
   assert np.array_equal(dc['CellEnsembleData/NumFeatures'][1:].ravel(),np.bincount(ph)[1:])
   assert np.allclose(a['Volumes'][1:],a['MeasuredVolumes'][1:])
   rel=rot[idx-1]*rot[par-1].inv()
   deg=np.degrees(rel.magnitude())
   axes=rel.as_rotvec()/rel.magnitude()[:,None]
   print('plates',len(idx),'voxels',v[idx].sum(),'degrees',deg.min(),deg.max(),'signs',np.unique(np.sign(axes),axis=0).shape[0],flush=True)
   assert abs(deg-60).max()<.01 and abs(abs(axes)-1/np.sqrt(3)).max()<.001
  else:
   mixed=[x for (i,j),x in edges.items() if i<j and ph[i]!=ph[j]]
   assert len(mixed)==report['mixedContactsExcludedFromMDF'] and np.isclose(sum(mixed),report['mixedArea'])
   for phase in ([1,2] if two else [1]):
    r=report['populations'][str(phase)] if two else report
    ind=np.where(ph==phase)[0]
    remap=dict(zip(ind,range(len(ind))))
    directed={(remap[i],remap[j]):val for (i,j),val in edges.items() if ph[i]==ph[j]==phase}
    g=geometry(v[ind],surf[ind],directed,'all' if r['scope']=='B' else 'incident')
    hist=np.vstack(full(e[ind][None],g)[:2])
    t=np.array([stats['Statistics/'+str(phase)+'/'+k][:].ravel() for k in ('ODF','MisorientationBins')],float)
    t/=t.sum(axis=1,keepdims=True)
    ref=((hist-t)**2).sum(axis=1)
    rec=r['final']['selected']
    print('phase',phase,'attempts',r['attempts'],'accepted',r['acceptedSwaps']+r['acceptedReplacements'],'errors',ref,'J',rec['J'],flush=True)
    assert hist.min()>=0 and abs(hist.sum(axis=1)-1).max()<1e-12
    assert np.allclose(ref,[rec['ODF'],rec['MDF']],rtol=0,atol=1e-10)
    assert rec['J']<=r['initial']['selected']['J']+1e-12
  return ids,e,ph,stats['Statistics/1/MisorientationBins'][:]
def run(name,**kw):
 execute(pipeline(name,**kw),name)
 return verify(name,kw.get('two',False),kw.get('plates',False))
def same(a,b):
 print('identical IDs, Euler, phases, target MDF', [np.array_equal(x,y) for x,y in zip(a,b)],flush=True)
 assert all(np.array_equal(x,y) for x,y in zip(a,b))
if __name__=='__main__':
 a=run('two',two=True)
 same(a,run('two-repeat',two=True))
 run('interior',two=True,scope=0,steps=1000)
 t=run('plates',two=True,plates=True)
 same(t,run('plates-repeat',two=True,plates=True))
 u=run('haar',mode=1)
 same(u,run('haar-repeat',mode=1))
 v=run('haar-other',mode=1,seed=1729)
 assert np.array_equal(u[0],v[0]) and not np.array_equal(u[1],v[1])
 a=run('cu')
 same(a,run('cu-repeat'))
 print('Phase 6 synthetic PASS')
