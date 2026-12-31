# Experimental two-population statistics test

This is a standalone diagnostic harness for one or two cubic-high primary populations. It is not a GUI filter or a steel constitutive model. No transformation, material constants or experimental inputs. No integration into the production targets. The geometry example is derived from the bundled DREAM.3D public single-phase workshop pipeline. Retain the DREAM3D license.

Model takes an immutable population assignment, voxel labels and a reciprocal directed contact table. Each unit-volume voxel contributes once. ID zero is excluded. Given a fixed population order and global IDs, populations use ascending local lists. The first stream uses the original seed, the second uses XOR with a fixed 64-bit constant. This is a deterministic separation scheme, not proof of statistical independence. Both populations initialize before optimization. The same-population objective uses the existing Whole policy with separate normalized volume and internal-area histograms and 0.5 weights per population. Iteration limits apply separately. No interpopulation swaps or interpopulation penalty. Interpopulation bins are refreshed on accepted changes for diagnostic use. Only cubic-high geometry is supported. Input labels are compact and all positive features must be active. A population without internal area is deliberately rejected. Use a fresh Model for each run.

Compile on Linux with BUILD pointing to a compatible DREAM.3D build tree with compile_commands.json and shared libraries in Bin. Set LIBRARY_PATH and LD_LIBRARY_PATH for Qt5Core and the other libraries. Python requires NumPy, SciPy and h5py. From a disposable directory run the following, setting P to the absolute path of this source folder.

~~~bash
python "$P/build.py"
./two-cubic
python "$P/packed.py" "$BUILD/Bin/PipelineRunner"
python "$P/packed.py"
~~~

The last invocation reuses packed.npz. The packing pipeline has independent time-based random sources. The C++ test checks per-proposal accounting on small fixtures, including a direct one-population comparison, and tests invalid inputs. The Python check uses a separate SciPy implementation on the final state of a generated 3D packing. It tests internal histograms and cross-contact bins. Keep assertions enabled in Python. Target weights are synthetic numerical stress cases. Material semantics, phase fractions and orientation relationships require separate validation.
