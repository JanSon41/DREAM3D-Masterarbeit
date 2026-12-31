# Synthetic regression tests

The templates use public data and an artificial square-grid ANG file. No material calibration.
Use a clean Python 3.12 environment with the packages listed in Support/CuResearch/requirements-win.txt.
Run in this directory with a fresh writable output directory. Keep the two EBSD tests in order.

~~~powershell
python examples.py D:/test/examples
python test.py D:/Research/PipelineRunner.exe D:/test/six
python negative.py D:/Research/PipelineRunner.exe D:/test/invalid
python ebsd.py D:/Research/PipelineRunner.exe D:/test/ebsd
python segment.py D:/Research/PipelineRunner.exe D:/test/ebsd
~~~

For the empirical example select the exported angle file before use. The field consumes weighted Euler samples without smoothing. Switch off optimization for this and Haar mode.
The plate example uses a geometric transformation with cubic parents. It does not establish phase identity or connectivity. Check connected components before meshing.
The Windows build supplies additional C++ test programs in the development directory only.
