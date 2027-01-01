from pathlib import Path
import sys,csv
support=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(support/'Phase6'))
from test import *
table={tuple(int(a[k]) for k in 'ijk'):float(a['f']) for a in csv.DictReader((support/'Phase7/frac1024.csv').open())}
mass=np.array([table[tuple(sorted([abs(2*(i//m%18)-17)//2 for m in (1,18,324)],reverse=True))] for i in range(5832)])
mass/=mass.sum()
def check(name,two=False,seed=731):
 p=pipeline(name,two=two,mode=3,seed=seed)
 execute(p,name)
 report=load(out/(name+'-report.json'))
 with h5py.File(out/(name+'.dream3d')) as h:
  dc=h['DataContainers/SyntheticVolumeDataContainer']
  a=dc['Grain Data']
  e=a['EulerAngles'][:].astype(float)
  ph=a['Phases'][:].ravel()
  ids=dc['CellData/FeatureIds'][...,0]
  assert np.array_equal(e[ids],dc['CellData/EulerAngles'][:])
  assert np.array_equal(ph[ids],dc['CellData/Phases'][...,0])
  q=R.from_quat(a['AvgQuats'][1:])
  assert (R.from_euler('ZXZ',e[1:])*q).magnitude().max()<2e-6
  for i in range(1,3 if two else 2):
   r=report['populations'][str(i)] if two else report
   assert r['mode']==3 and r['attempts']==0 and r['acceptedDraws']==(ph==i).sum()
   assert (r['validBins'],r['emptyBins'],r['partialBins'])==(5672,160,1736)
   rv=q[ph[1:]==i].reduce(left=R.create_group('O')).as_rotvec()
   t=np.linalg.norm(rv,axis=1)
   hh=rv*(np.cbrt(.75*(t-np.sin(t)))/t)[:,None]
   bins=np.floor(9+9*hh/np.cbrt(.75*(np.pi/4-np.sin(np.pi/4)))).astype(int)@[1,18,324]
   hist=np.bincount(bins,weights=np.bincount(ids.ravel())[1:][ph[1:]==i],minlength=5832)
   assert abs(((hist/hist.sum()-mass)**2).sum()-r['final']['whole']['ODF'])<1e-10
   print(name,i,r['acceptedDraws'],r['rejectedDraws'],r['acceptanceRate'],flush=True)
 return ids,e,ph
if __name__=='__main__':
 a=check('fz')
 same(a,check('fz-repeat'))
 v=check('fz-other',seed=1729)
 assert np.array_equal(a[0],v[0]) and not np.array_equal(a[1],v[1])
 check('fz-two',True)
 print('Phase 7 FZ PASS')
