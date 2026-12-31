"""Generate a fresh two-population fixture or reuse the saved synthetic array file."""
import json,sys,subprocess,tempfile
from pathlib import Path
import numpy as np
import h5py
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent/'CuResearch'))
from reference import full,geometry,quat,multiply,bins
def generate(runner):
    p=json.loads((here/'two.json').read_text())
    with tempfile.TemporaryDirectory() as folder:
        d=Path(folder)
        p['5']['OutputFile']=str(d/'two.dream3d')
        (d/'two.json').write_text(json.dumps(p))
        r=subprocess.run([runner,'-p',str(d/'two.json')],stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=240)
        if b'Pipeline Complete' not in r.stdout or r.returncode:raise RuntimeError(r.stdout[-500:])
        with h5py.File(d/'two.dream3d') as h:
            v=h['DataContainers/SyntheticVolumeDataContainer']
            g=v['Grain Data']
            phases=g['Phases'][...].ravel()
            ids=v['CellData/FeatureIds'][...].ravel()
            assert np.array_equal(phases[ids],v['CellData/Phases'][...].ravel())
            assert set(phases[1:])=={1,2} and ids.min()>0
            edges=np.column_stack((np.repeat(np.arange(len(phases)),g['NumNeighbors'][:].ravel()),
                                    g['NeighborList'][:].ravel(),g['SharedSurfaceAreaList'][:].ravel()))
            np.savez_compressed('packed.npz',p=phases,ids=ids,edges=edges)
if len(sys.argv)>1:generate(sys.argv[1])
with np.load('packed.npz') as data:
    p,ids,edges=data['p'],data['ids'],data['edges']
vol=np.bincount(ids)
assert len(p)==len(vol) and p[0]==0
print('active',len(p)-1,'volume fractions',np.bincount(p[ids])/len(ids),flush=True)
rows=[f'{len(p)} {len(edges)}']+[f'{a} {b}' for a,b in zip(p,vol)]+[f'{int(i)} {int(j)} {a:.17g}' for i,j,a in edges]
result=subprocess.run([str(Path('two-cubic').resolve()),'packed'],input='\n'.join(rows),capture_output=True,check=True,text=True)
print(result.stderr,end='')
lines=iter(result.stdout.splitlines())
e=np.array([np.fromstring(next(lines),sep=' ') for i in p[1:]],float)
q=quat(e)
for ph in [1,2]:
    sub=np.flatnonzero(p==ph)
    loc={i:k for k,i in enumerate(sub)}
    directed={(loc[i],loc[j]):a for i,j,a in edges if i in loc and j in loc}
    z=geometry(vol[sub],np.zeros(len(sub)),directed,'all')
    o,m=full(e[None,sub-1],z)[:2]
    for h in [o[0],m[0]]:
        raw=np.fromstring(next(lines),sep=' ')
        assert len(raw)==5832 and raw.min()>=0 and np.max(abs(raw/raw.sum()-h))<1e-12
    print('population',ph,'grains',len(sub),'contacts',len(directed)//2,'ODF MDF PASS')
cross={(int(i),int(j)):a for i,j,a in edges if i<j and p[int(i)]!=p[int(j)]}
i,j=np.array(sorted(cross)).T
mb=bins(multiply(q[i-1],q[j-1]*[-1,-1,-1,1]),True)[0]
assert np.array_equal(mb,np.fromstring(next(lines),sep=' ',dtype=int))
print('interfaces',len(cross),'bins PASS')
