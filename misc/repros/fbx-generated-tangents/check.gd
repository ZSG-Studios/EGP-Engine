extends SceneTree

func _initialize() -> void:
	var document := FBXDocument.new()
	var state := FBXState.new()
	var error := document.append_from_file(ProjectSettings.globalize_path("res://quad.fbx"), state)
	if error != OK:
		printerr("FBX import failed with error ", error)
		quit(2)
		return
	var scene := document.generate_scene(state)
	var matches := scene.find_children("*", "MeshInstance3D", true, false)
	if matches.size() != 1:
		printerr("Expected one mesh, found ", matches.size())
		scene.free()
		quit(2)
		return
	var mesh_node := matches[0] as MeshInstance3D
	var arrays := mesh_node.mesh.surface_get_arrays(0)
	var positions: PackedVector3Array = arrays[Mesh.ARRAY_VERTEX]
	var normals: PackedVector3Array = arrays[Mesh.ARRAY_NORMAL]
	var tangents: PackedFloat32Array = arrays[Mesh.ARRAY_TANGENT]
	var uvs: PackedVector2Array = arrays[Mesh.ARRAY_TEX_UV]
	var indices: PackedInt32Array = arrays[Mesh.ARRAY_INDEX]
	var tested := 0
	var inversions := 0
	var left_sign := 0.0
	var right_sign := 0.0
	for i in range(0, indices.size(), 3):
		var a := indices[i]
		var b := indices[i + 1]
		var c := indices[i + 2]
		var dp1 := positions[b] - positions[a]
		var dp2 := positions[c] - positions[a]
		var duv1 := uvs[b] - uvs[a]
		var duv2 := uvs[c] - uvs[a]
		var determinant := duv1.cross(duv2)
		var expected := ((duv1.x * dp2 - duv2.x * dp1) / determinant).normalized()
		for corner in [a, b, c]:
			var t: int = corner * 4
			var tangent := Vector3(tangents[t], tangents[t + 1], tangents[t + 2])
			var handedness := tangents[t + 3]
			var bitangent := normals[corner].cross(tangent).normalized() * handedness
			if positions[corner].x < 0.0:
				left_sign = handedness
			else:
				right_sign = handedness
			tested += 1
			if bitangent.dot(expected) < 0.99:
				inversions += 1
	print("Corners: ", tested, ", wrong: ", inversions, ", regular W: ", left_sign, ", mirrored W: ", right_sign)
	scene.free()
	if tested != 12 or left_sign * right_sign != -1.0:
		quit(2)
		return
	quit(0 if inversions == 0 else 1)
