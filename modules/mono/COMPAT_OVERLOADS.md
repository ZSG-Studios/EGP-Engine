# C# compatibility overloads

EGP's C# API (GodotSharp, GodotSharpEditor) keeps source compatibility with Godot's API but no binary compatibility with assemblies compiled against pre-EGP Godot: EGP runs on .NET 11, and such assemblies do not load as they are. Recompile them against EGP.

The engine keeps compatibility bindings (`bind_compatibility_method`) for old method signatures. The C# bindings generator (`editor/bindings_generator.cpp`) offers such an overload only when its C# parameters differ from every current method's. When they are the same:

- **Same C# return type:** the current method already serves callers of the old signature; nothing is generated.
- **Different C# return type:** C# cannot overload on the return type alone, so the old overload is not offered. Source code still compiles against the current method; a binary compiled against the old one does not bind to it.

Running the generator with `--verbose` prints one line per overload in the second group (`C# compat overload not generated, return type differs: …`). That output is authoritative; the list below was taken from the engine source for review.

## Not offered: return type differs

| Method | Old return type | Current return type |
|---|---|---|
| `AnimationPlayer.get_assigned_animation` | `String` | `StringName` |
| `AnimationPlayer.get_autoplay` | `String` | `StringName` |
| `AnimationPlayer.get_current_animation` | `String` | `StringName` |
| `AnimationPlayer.get_queue` | `Vector<String>` | `TypedArray<StringName>` |
| `AnimationTree.get_tree_root` | `Ref<AnimationNode>` | `Ref<AnimationRootNode>` |
| `Control.get_accessibility_live` | `DisplayServerEnums::AccessibilityLiveMode` | `AccessibilityServerEnums::AccessibilityLiveMode` |
| `EditorExportPreset.get_script_export_mode` | `int` | `ScriptExportMode` |
| `FileAccess.store_16` | `void` | `bool` |
| `FileAccess.store_32` | `void` | `bool` |
| `FileAccess.store_64` | `void` | `bool` |
| `FileAccess.store_8` | `void` | `bool` |
| `FileAccess.store_buffer` | `void` | `bool` |
| `FileAccess.store_csv_line` | `void` | `bool` |
| `FileAccess.store_double` | `void` | `bool` |
| `FileAccess.store_float` | `void` | `bool` |
| `FileAccess.store_half` | `void` | `bool` |
| `FileAccess.store_line` | `void` | `bool` |
| `FileAccess.store_pascal_string` | `void` | `bool` |
| `FileAccess.store_real` | `void` | `bool` |
| `FileAccess.store_string` | `void` | `bool` |
| `FileAccess.store_var` | `void` | `bool` |
| `GLTFAccessor.get_accessor_type` | `GLTFAccessor::GLTFAccessorType` | `GLTFAccessorType` |
| `GLTFAccessor.get_byte_offset` | `int` | `int64_t` |
| `GLTFAccessor.get_component_type` | `int` | `GLTFComponentType` |
| `GLTFAccessor.get_count` | `int` | `int64_t` |
| `GLTFAccessor.get_sparse_count` | `int` | `int64_t` |
| `GLTFAccessor.get_sparse_indices_buffer_view` | `int` | `GLTFBufferViewIndex` |
| `GLTFAccessor.get_sparse_indices_byte_offset` | `int` | `int64_t` |
| `GLTFAccessor.get_sparse_indices_component_type` | `int` | `GLTFComponentType` |
| `GLTFAccessor.get_sparse_values_buffer_view` | `int` | `GLTFBufferViewIndex` |
| `GLTFAccessor.get_sparse_values_byte_offset` | `int` | `int64_t` |
| `GLTFBufferView.get_byte_length` | `int` | `int64_t` |
| `GLTFBufferView.get_byte_offset` | `int` | `int64_t` |
| `GLTFBufferView.get_byte_stride` | `int` | `int64_t` |
| `GLTFState.get_accessors` | `TypedArray<GLTFAccessor>` | `const Vector<Ref<GLTFAccessor>> &` |
| `GLTFState.get_animations` | `TypedArray<GLTFAnimation>` | `const Vector<Ref<GLTFAnimation>> &` |
| `GLTFState.get_buffer_views` | `TypedArray<GLTFBufferView>` | `const Vector<Ref<GLTFBufferView>> &` |
| `GLTFState.get_buffers` | `TypedArray<PackedByteArray>` | `const Vector<PackedByteArray> &` |
| `GLTFState.get_cameras` | `TypedArray<GLTFCamera>` | `const Vector<Ref<GLTFCamera>> &` |
| `GLTFState.get_images` | `TypedArray<Texture2D>` | `const Vector<Ref<Texture2D>> &` |
| `GLTFState.get_lights` | `TypedArray<GLTFLight>` | `const Vector<Ref<GLTFLight>> &` |
| `GLTFState.get_materials` | `TypedArray<Material>` | `const Vector<Ref<Material>> &` |
| `GLTFState.get_meshes` | `TypedArray<GLTFMesh>` | `const Vector<Ref<GLTFMesh>> &` |
| `GLTFState.get_nodes` | `TypedArray<GLTFNode>` | `const Vector<Ref<GLTFNode>> &` |
| `GLTFState.get_skeletons` | `TypedArray<GLTFSkeleton>` | `const Vector<Ref<GLTFSkeleton>> &` |
| `GLTFState.get_skins` | `TypedArray<GLTFSkin>` | `const Vector<Ref<GLTFSkin>> &` |
| `GLTFState.get_texture_samplers` | `TypedArray<GLTFTextureSampler>` | `const Vector<Ref<GLTFTextureSampler>> &` |
| `GLTFState.get_textures` | `TypedArray<GLTFTexture>` | `const Vector<Ref<GLTFTexture>> &` |
| `GLTFState.get_unique_animation_names` | `TypedArray<String>` | `const HashSet<String> &` |
| `GLTFState.get_unique_names` | `TypedArray<String>` | `const HashSet<String> &` |
| `OptimizedTranslation.generate` | `void` | `bool` |
| `Shader.get_default_texture_parameter` | `Ref<Texture2D>` | `Ref<Texture>` |
| `Skeleton3D.add_bone` | `void` | `int` |
| `SpringBoneSimulator3D.get_end_bone_direction` | `compat::SpringBoneSimulator3D::BoneDirection` | `BoneDirection` |
| `SpringBoneSimulator3D.get_joint_rotation_axis` | `compat::SpringBoneSimulator3D::RotationAxis` | `RotationAxis` |
| `SpringBoneSimulator3D.get_rotation_axis` | `compat::SpringBoneSimulator3D::RotationAxis` | `RotationAxis` |
| `StreamPeerSocket.get_status` | `compat::StreamPeerTCP::Status` | `Status` |
| `TileMap.get_collision_visibility_mode` | `TileMap::VisibilityMode` | `DebugVisibilityMode` |
| `TileMap.get_navigation_visibility_mode` | `TileMap::VisibilityMode` | `DebugVisibilityMode` |
| `VisualShaderNodeCubemap.get_cube_map` | `Ref<Cubemap>` | `Ref<TextureLayered>` |
| `VisualShaderNodeTexture2DArray.get_texture_array` | `Ref<Texture2DArray>` | `Ref<TextureLayered>` |
| `XRServer.get_tracker` | `Ref<XRPositionalTracker>` | `Ref<XRTracker>` |
