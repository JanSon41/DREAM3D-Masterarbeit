"""Known two-component square-grid ANG, confidence mask, two unit systems and 3D sampling."""
from test import *
angles=np.array([[.2,.35,.4],[1.2,.7,1.1],[.9,1.,2.]])
raw=out/'artificial.ang'
with raw.open('w') as f:
 f.write('''# TEM_PIXperUM          1.000000
# x-star                0.500000
# y-star                0.500000
# z-star                0.500000
# WorkingDistance       5.000000
#
# Phase 1
# MaterialName          Synthetic
# Formula               Cu
# Info
# Symmetry              43
# LatticeConstants      3.615 3.615 3.615  90.000 90.000 90.000
# NumberFamilies        1
# hklFamilies           1 1 1 1 0.000000
# Categories 0 0 0 0 0
#
# GRID: SqrGrid
# XSTEP: 1.000000
# YSTEP: 1.000000
# NCOLS_ODD: 16
# NCOLS_EVEN: 16
# NROWS: 12
#
# OPERATOR: synthetic
# SAMPLEID: grid
# SCANID: test
#
''')
 for y in range(12):
  for x in range(16):
   i=0 if x<9 else 1 if x<12 else 2
   print(*angles[i],float(x),float(y),200.,.95 if i!=2 else .02,1,100,1.,file=f)
ex=load(here.parents[1]/'Support/PrebuiltPipelines/Examples/StatsGenOdfData.json')
for k in ('1','2'):del ex[k]
ex['1']=ex.pop('3')
ex['2']=ex.pop('4')
ex['0']['InputFile']=str(raw)
ex['2'].update(OutputFile=str(out/'deg.txt'),Weight=50.,Sigma=1,Delimiter=2)
ex['3']=dict(ex['2'],OutputFile=str(out/'rad.txt'),ConvertToDegrees=0)
ex['4']=dict(load(here/'two.json')['5'],OutputFile=str(out/'grid.dream3d'))
execute(ex,'mask')
with h5py.File(out/'grid.dream3d') as h:
 a=h['DataContainers/Small IN100 Slice 1/EBSD Scan Data']
 mask=a['Mask'][:].ravel().astype(bool)
 e=a['EulerAngles'][:].reshape(-1,3)
 assert mask.sum()==144 and np.allclose(e[~mask],angles[2])
for units in ['deg','rad']:
 path=out/(units+'_Phase_1.txt')
 data=np.loadtxt(path,skiprows=next(i+1 for i,l in enumerate(path.read_text().splitlines()) if l.startswith('Angle Count:')))
 if units=='deg':data[:,:3]=np.radians(data[:,:3])
 assert np.allclose(data[:,:3],e[mask],atol=2e-6) and np.all(data[:,3:]==[50,1])
 print('masked',units,len(data),flush=True)
 name='empirical-'+units
 ids,eu,_,_=run(name,mode=2,angle=path)
 d=np.linalg.norm(eu[1:,None]-angles,axis=-1)
 assert d.min(axis=1).max()<3e-6
 x=d.argmin(axis=1)
 assert x.max()==1
 print('counts',np.bincount(x),'volume share first',np.mean(x[ids-1]==0),flush=True)
 assert abs(np.mean(x==0)-.75)<5*np.sqrt(.75*.25/len(x))
 if units=='deg':first=x
 else:assert np.array_equal(first,x)
p=pipeline('bulk',steps=0)
p['0']['StatsDataArray']['1']['ODF-Weights']={key:data[:,j].tolist() for j,key in enumerate(['Euler 1','Euler 2','Euler 3','Weight','Sigma'])}
execute(p,'bulk')
_,eu,_,_=verify('bulk')
with h5py.File(out/'bulk.dream3d') as h:
 target=h['DataContainers/StatsGeneratorDataContainer/CellEnsembleData/Statistics/1/ODF'][:].ravel()
 print('target',np.where(target>0)[0][:8],target[target>0][:8],flush=True)
 assert np.allclose(np.sort(target[target>0]),[.25,.75])
rel=np.array([(R.from_euler('ZXZ',eu[1:]).inv()*R.from_euler('ZXZ',a)).reduce(left=R.create_group('O')).magnitude() for a in angles[:2]])
print('bulk classes',np.bincount(rel.argmin(axis=0)),'max deviation degrees',np.degrees(rel.min(axis=0)).max(),flush=True)
assert np.degrees(rel.min(axis=0)).max()<15
print('Synthetic EBSD PASS')
