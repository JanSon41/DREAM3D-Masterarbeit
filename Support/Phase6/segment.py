"""Run after ebsd.py. Keep raw reference separate from cleanup output."""
from test import *
a=load(out/'mask.json')
p={'0':a['0'],'PipelineBuilder':a['PipelineBuilder']}
for i,x in enumerate(load(here/'segment.json'),1):p[str(i)]=x
p[str(i+1)]=dict(a['2'],OutputFile=str(out/'processed.txt'))
p[str(i+2)]=dict(a['4'],OutputFile=str(out/'processed.dream3d'))
execute(p,'segmentation')
with h5py.File(out/'processed.dream3d') as h:
 dc=h['DataContainers/Small IN100 Slice 1']
 c=dc['EBSD Scan Data']
 f=dc['Grain Data']
 ids=c['FeatureIds'][:].ravel()
 print('Segmented ID counts',np.bincount(ids),'good',c['Mask'][:].sum(),'grains',len(f['Phases'])-1)
 assert ids.max()==len(f['Phases'])-1 and ids.max()>=2
 assert np.isfinite(f['AvgQuats'][1:]).all()
 print('Synthetic segmentation PASS')
