# Insert Transformation Phases (experimental)

Adapted from dream3d/TransformationPhase cfa1935fd6ab82672827d0ebb28554c5a8e1b5ea. See TransformationPhase-LICENSE.txt.
Use with positive grain IDs, constant grain orientations and cubic parents. Compute sizes and centroids first.
Use a defined habit plane, coherent fraction 1 and peninsula fraction 0. The number of attempts is uniform from zero to twice the requested count. A plate needs a half thickness above the smallest voxel spacing.
Recompute neighbors, surfaces, shapes and visualizations afterwards. Check connectivity. This is a geometric test model, not a validated metallurgical prediction.
