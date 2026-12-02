# FBX tangent check

`quad.fbx` contains two untextured quads, one with regular UVs and one with mirrored U. It contains positions, normals, and UVs. Godot generates the tangents.

From this project directory, run the standard Godot build with GDScript support:

```sh
godot --headless --path . --script res://check.gd
```

For each triangle corner, the check compares the imported bitangent, `cross(normal, tangent.xyz) * tangent.w`, with the direction of increasing V calculated from the imported positions and UVs.

Exit status 0 means all 12 corners agree. Exit status 1 means at least one corner disagrees. Exit status 2 indicates a fixture or import error.

The two-quad mesh and check were created for this reproduction. The repro files are distributed under this repository's [MIT license](../../../LICENSE.txt).
