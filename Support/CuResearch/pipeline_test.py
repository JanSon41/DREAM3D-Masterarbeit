"""Generate disposable synthetic test data from the public workshop example."""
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
with tempfile.TemporaryDirectory() as folder:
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
    for name,scope,opt,weight in [("initial",1,0,.5),("A",0,1,.5),("B",1,1,.5),
                                   ("repeat",1,1,.5),("mdf",1,1,0),("odf",1,1,1)]:
        out=tmp/(name+".dream3d")
        report=tmp/(name+".json")
        p["1"].update(IncludeSurfaceFeatures=scope,EnableOrientationOptimization=opt,
                      ODFWeight=weight,MDFWeight=str(1-weight),OptimizationReportPath=str(report))
        p["3"].update(OutputFile=str(out),WriteXdmfFile=1)
        log=execute(p)
        data=fields(out)
        same(base,data)
        assert out.with_suffix(".xdmf").is_file()
        e=data["Grain Data/EulerAngles"]
        q=data["Grain Data/AvgQuats"][1:]
        assert np.array_equal(e[data["CellData/FeatureIds"][...,0]],data["CellData/EulerAngles"])
        assert max(abs(np.linalg.norm(q,axis=1)-1))<1e-5
        diff=Rotation.from_euler("ZXZ",e[1:])*Rotation.from_quat(q)
        assert max(np.degrees(diff.reduce(right=Rotation.create_group("O")).magnitude()))<.1
        r=read(report)
        assert r["scope"]==("B" if scope else "A") and r["ODFWeight"]==weight
        assert r["initialSeed"]==731 and r["optimizationSeed"]==11
        assert (r["attempts"]>0)==bool(opt)
        for state in ("initial","final"):
            for stats in r[state].values():
                assert abs(stats["sumODF"]-1)<1e-12 and abs(stats["sumMDF"]-1)<1e-12
        assert r["final"]["selected"]["J"]<=r["initial"]["selected"]["J"]+1e-12
        if name=="initial": start=e
        if name=="A":
            mask=base["Grain Data/SurfaceFeatures"].ravel().astype(bool)
            assert np.array_equal(e[mask],start[mask])
        if name=="B":saved=data
        if name=="repeat":same(saved,data)
        print(name,count-1,r["attempts"],r["acceptedSwaps"],r["acceptedReplacements"],flush=True)
    # Reopen the result through the real reader with the original input selection.
    p["0"]["InputFile"]=str(out)
    p["1"]=p.pop("3")
    del p["2"]
    p["1"]["OutputFile"]=str(tmp/"copy.dream3d")
    execute(p)
    same(base,fields(tmp/"copy.dream3d"))
    print("Synthetic pipeline PASS")
