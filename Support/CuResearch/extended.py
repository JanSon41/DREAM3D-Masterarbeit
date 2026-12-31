"""Generate disposable synthetic test data from the public workshop example."""
from reference import full,geometry,quat
import json, os, subprocess, sys, tempfile
from pathlib import Path
import h5py
import numpy as np
from scipy.spatial.transform import Rotation
here = Path(__file__).resolve().parent
src, runner = map(Path, sys.argv[1:3])
def read(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))
def execute(p):
    p["PipelineBuilder"]["Number_Filters"] = len(p)-1
    path = tmp/"pipeline.json"
    path.write_text(json.dumps(p), encoding="utf-8")
    r = subprocess.run([str(runner), "-p", str(path)], cwd=tmp,
                       stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=480)
    log = r.stdout.decode(errors="replace")
    if r.returncode or "Pipeline Complete" not in log:
        raise RuntimeError(log[-4000:])
    return log
def fields(path):
    with h5py.File(path) as h:
        a=h["DataContainers/SyntheticVolumeDataContainer"]
        return {k+"/"+n:a[k][n][...] for k in ("CellData","Grain Data") for n in a[k]}
def same(before, after):
    for k in before:
        assert np.array_equal(before[k],after[k]),k
with tempfile.TemporaryDirectory(prefix="Cu Test ") as folder:
    tmp=Path(folder)
    workshop=read(next((src/"Support/PrebuiltPipelines/Workshop/Synthetic").glob("(01)*.json")))
    assert [workshop[str(i)]["Filter_Name"] for i in range(8)]==[
        "StatsGeneratorFilter","InitializeSyntheticVolume","EstablishShapeTypes",
        "PackPrimaryPhases","FindNeighbors","MatchCrystallography","GenerateIPFColors","DataContainerWriter"]
    workshop["1"]["Dimensions"]=dict(x=80,y=80,z=80)
    common=tmp/"start.dream3d"
    workshop["7"].update(OutputFile=str(common),WriteXdmfFile=0)
    ipf=workshop.pop("6")
    workshop["5"]=workshop.pop("7")
    execute(workshop)
    base=fields(common)
    count=len(base["Grain Data/Phases"])
    p=read(here/"synthetic.json")
    p["0"]["InputFile"]=str(common)
    proxy=p["0"]["InputFileDataContainerArrayProxy"]["Data Containers"]
    for dc in proxy:
        for am in dc["Attribute Matricies"]:
            for a in am["Data Arrays"]:
                if am["Name"]=="Grain Data":a["Tuple Dimensions"]=[count]
                if am["Name"]=="CellData":a["Tuple Dimensions"]=[80]*3
    p["3"]=p["2"]
    p["2"]=ipf
    saved={}
    for name,limit,initial,optim,scope in [('zero',0,731,11,1),('long',100000,731,11,1),
            ('copy',100000,731,11,1),('init2',0,137,11,1),('opt2',100000,731,31,1),('inside',1000,731,11,0)]:
        out=tmp/(name+'.dream3d')
        report=tmp/(name+'.json')
        p['1'].update(IncludeSurfaceFeatures=scope,EnableOrientationOptimization=1,
            InitialOrientationSeed=initial,OptimizationSeed=optim,MaxIterations=limit,
            OptimizationReportPath=str(report))
        p['3'].update(OutputFile=str(out),WriteXdmfFile=1)
        execute(p)
        r=read(report)
        assert r['initialSeed']==initial and r['optimizationSeed']==optim and r['maxIterations']==limit
        assert (r['attempts']>0)==(limit>0)
        data=fields(out)
        same(base,data)
        e=data['Grain Data/EulerAngles'][1:].astype(float)
        q=data['Grain Data/AvgQuats'][1:].astype(float)
        ids=data['CellData/FeatureIds'][...,0]
        assert ids.min()>0 and np.array_equal(e[ids-1],data['CellData/EulerAngles'])
        assert np.isfinite(e).all() and np.max(np.abs(np.linalg.norm(q,axis=1)-1))<1e-5
        dots=np.sum(quat(e)*q,axis=1)
        assert np.min(abs(dots))>1-1e-6
        with h5py.File(out) as f:
            a=f['DataContainers/SyntheticVolumeDataContainer/Grain Data']
            v=np.bincount(ids.ravel())[1:]
            surf=a['SurfaceFeatures'][1:].ravel().astype(bool)
            edges=dict(zip(zip(np.repeat(np.arange(count),a['NumNeighbors'][:].ravel())-1,
                  a['NeighborList'][:].ravel()-1),a['SharedSurfaceAreaList'][:].ravel()))
            t=np.array([f['DataContainers/StatsGeneratorDataContainer/CellEnsembleData/Statistics/1/'+k][:].ravel()
                for k in ('ODF','MisorientationBins')],float)
            t/=t.sum(axis=1,keepdims=True)
        for key in ('whole','selected'):
            g=geometry(v,surf,edges,'all' if scope or key=='whole' else 'incident')
            hist=np.vstack(full(e[None],g)[:2])
            assert hist.min()>=0 and np.allclose(hist.sum(axis=1),1,atol=1e-12,rtol=0)
            ref=((hist-t)**2).sum(axis=1)
            rec=r['final'][key]
            assert np.allclose(ref,[rec['ODF'],rec['MDF']],rtol=0,atol=1e-10),(ref,rec)
            assert len(g[2])==rec['contacts']
        saved[name]=e
        from reference import reduce_cubic
        duplicates=len(e)-len(np.unique(reduce_cubic(quat(e)).round(7),axis=0))
        print('Recomputed',name,len(e),r['attempts'],rec['J'],'duplicates',duplicates,'sign flips',int(sum(dots<0)),flush=True)
    assert np.array_equal(saved['long'],saved['copy'])
    assert not np.array_equal(saved['zero'],saved['init2'])
    print('Changed by optimization seed',sum(np.any(saved['long']!=saved['opt2'],axis=1)))
    if '--exports' in sys.argv:
        x=read(here/'exports.json')
        stl=tmp/'stl'
        stl.mkdir()
        csv=tmp/'features.csv'
        x['WriteStlFile']['OutputStlDirectory']=str(stl)
        x['FeatureDataCSVWriter']['FeatureDataFile']=str(csv)
        writer=p.pop('3')
        for i,k in enumerate(['FindFeatureCentroids','FindSizes','ConvertOrientations','FeatureDataCSVWriter',
                              'QuickSurfaceMesh','LaplacianSmoothing','WriteStlFile'],3):
            p[str(i)]=x[k]
        p['10']=writer
        writer['OutputFile']=str(tmp/'mesh.dream3d')
        execute(p)
        meshes=list(stl.glob('*.stl'))
        assert meshes and all(a.stat().st_size>84 for a in meshes) and csv.stat().st_size>100
        with h5py.File(writer['OutputFile']) as f:
            v=f['DataContainers/SyntheticVolumeDataContainer']
            assert np.isfinite(v['Grain Data/Centroids'][1:]).all()
            assert np.allclose(v['Grain Data/NumElements'][1:].ravel(),np.bincount(ids.ravel())[1:])
            assert np.isfinite(v['CellData/Quats'][:]).all()
            assert len(f['DataContainers/TriangleDataContainer/FaceData/FaceLabels'])>0
        print('Functional exports PASS',len(meshes),csv.stat().st_size)
