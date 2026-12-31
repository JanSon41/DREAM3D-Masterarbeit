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
    match=workshop["5"]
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
    p["1"]=match
    for steps in (0,1000):
        out=tmp/(str(steps)+".dream3d")
        p["1"]["MaxIterations"]=steps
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
        err=max(np.degrees(diff.magnitude()))
        print("D8",count-1,steps,err,flush=True)
        assert err<.1
    # Reopen the result through the real reader with the original input selection.
    p["0"]["InputFile"]=str(out)
    p["1"]=p.pop("3")
    del p["2"]
    p["1"]["OutputFile"]=str(tmp/"copy.dream3d")
    execute(p)
    same(base,fields(tmp/"copy.dream3d"))
    print("Synthetic pipeline PASS")
