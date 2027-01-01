"""Fail closed if a selected objective or orientation file is invalid."""
from test import *
for name,update,expected in [
 ('haar-opt',dict(OrientationMode=1,EnableOrientationOptimization=1),'Disable optimization'),
 ('fz-opt',dict(OrientationMode=3,EnableOrientationOptimization=1),'Disable optimization'),
 ('invalid-mode',dict(OrientationMode=4),'Invalid orientation mode'),
 ('invalid-weight',dict(ODFWeight=1.1),'ODF Weight'),
 ('unknown-file',dict(OrientationMode=2,AngleFile=str(out/'nonexistent.txt'),EnableOrientationOptimization=0),'readable ODF angle file')]:
 p=pipeline(name)
 p['5'].update(update)
 try:execute(p,name)
 except RuntimeError as err:
  assert expected in (out/(name+'.log')).read_text(),str(err)[-600:]
  print('Rejected',name)
 else:raise AssertionError(name)
