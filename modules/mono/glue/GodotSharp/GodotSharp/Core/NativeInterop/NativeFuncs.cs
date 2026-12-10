// ReSharper disable InconsistentNaming

using System;
using System.Diagnostics;
using System.Diagnostics.CodeAnalysis;
using System.Runtime.CompilerServices;
using Godot.SourceGenerators.Internal;


namespace Godot.NativeInterop
{
    /*
     * IMPORTANT:
     * The order of the methods defined in NativeFuncs must match the order
     * in the array defined at the bottom of 'glue/runtime_interop.cpp'.
     */

    /// <summary>
    /// Calls into the engine's native glue (<c>modules/mono/glue/runtime_interop.cpp</c>). Generated bindings
    /// and source-generated code use these; they take and return native interop structs, whose ownership the
    /// caller must respect.
    /// </summary>
    [GenerateUnmanagedCallbacks(typeof(UnmanagedCallbacks))]
    [StackTraceHidden]
    [SuppressMessage("Naming", "CA1707", Justification = "Keeps the engine's C interop name, which generated and user code bind to; see COMPAT_OVERLOADS.md.")]
    [SuppressMessage("Style", "IDE1006", Justification = "Keeps the engine's C interop name, which generated and user code bind to; see COMPAT_OVERLOADS.md.")]
    public static unsafe partial class NativeFuncs
    {
        private static bool initialized;

        /// <summary>
        /// Stores the table of native functions the engine passes at startup. Called once by the engine; a second
        /// call, or a table whose size does not match, throws.
        /// </summary>
        // ReSharper disable once ParameterOnlyUsedForPreconditionCheck.Global
        public static void Initialize(IntPtr unmanagedCallbacks, int unmanagedCallbacksSize)
        {
            if (initialized)
                throw new InvalidOperationException("Already initialized.");
            initialized = true;

            if (unmanagedCallbacksSize != sizeof(UnmanagedCallbacks))
                throw new ArgumentException("Unmanaged callbacks size mismatch.", nameof(unmanagedCallbacksSize));

            _unmanagedCallbacks = Unsafe.AsRef<UnmanagedCallbacks>((void*)unmanagedCallbacks);
        }

        private partial struct UnmanagedCallbacks
        {
        }

        // Custom functions

        internal static partial godot_bool godotsharp_dotnet_module_is_initialized();

        internal static partial void godotsharp_initialize_marshaling_information(out ulong refCountOffset, out ulong capacityOffset, out ulong sizeOffset, out ulong dataOffset);

        /// <summary>
        /// Returns the native MethodBind of method <paramref name="methodname"/> in class <paramref name="classname"/>, or <see cref="IntPtr.Zero"/> if there is none.
        /// </summary>
        public static partial IntPtr godotsharp_method_bind_get_method(in godot_string_name classname,
            in godot_string_name methodname);

        /// <summary>
        /// Returns the native MethodBind of method <paramref name="methodname"/> in class <paramref name="classname"/> whose hash is <paramref name="hash"/>, including compatibility methods, or <see cref="IntPtr.Zero"/> if there is none.
        /// </summary>
        public static partial IntPtr godotsharp_method_bind_get_method_with_compatibility(
            in godot_string_name classname, in godot_string_name methodname, ulong hash);

        /// <summary>
        /// Returns the native constructor of class <paramref name="classname"/>, or <see langword="null"/> if the class cannot be instantiated.
        /// </summary>
        public static partial delegate* unmanaged<godot_bool, IntPtr> godotsharp_get_class_constructor(
            in godot_string_name classname);

        /// <summary>
        /// Returns the native pointer of the engine singleton named <paramref name="name"/>, or <see cref="IntPtr.Zero"/> if there is none.
        /// </summary>
        public static partial IntPtr godotsharp_engine_get_singleton(in godot_string name);


        internal static partial Error godotsharp_stack_info_vector_resize(
            ref DebuggingUtils.GodotStackInfoVector stackInfoVector, int size);

        internal static partial void godotsharp_stack_info_vector_destroy(
            ref DebuggingUtils.GodotStackInfoVector stackInfoVector);

        internal static partial void godotsharp_internal_editor_file_system_update_files(in godot_packed_string_array scriptPaths);

        internal static partial void godotsharp_internal_script_debugger_send_error(in godot_string func,
            in godot_string file, int line, in godot_string err, in godot_string descr,
            godot_error_handler_type type, in DebuggingUtils.GodotStackInfoVector stackInfoVector);

        internal static partial godot_bool godotsharp_internal_script_debugger_is_active();

        internal static partial IntPtr godotsharp_internal_object_get_associated_gchandle(IntPtr ptr);

        internal static partial void godotsharp_internal_object_disposed(IntPtr ptr, IntPtr gcHandleToFree);

        internal static partial void godotsharp_internal_refcounted_disposed(IntPtr ptr, IntPtr gcHandleToFree,
            godot_bool isFinalizer);

        internal static partial Error godotsharp_internal_signal_awaiter_connect(IntPtr source,
            in godot_string_name signal,
            IntPtr target, IntPtr awaiterHandlePtr);

        internal static partial void godotsharp_internal_tie_native_managed_to_unmanaged(IntPtr gcHandleIntPtr,
            IntPtr unmanaged, in godot_string_name nativeName, godot_bool refCounted);

        internal static partial void godotsharp_internal_tie_user_managed_to_unmanaged(IntPtr gcHandleIntPtr,
            IntPtr unmanaged, godot_ref* scriptPtr, godot_bool refCounted);

        internal static partial void godotsharp_internal_tie_managed_to_unmanaged_with_pre_setup(
            IntPtr gcHandleIntPtr, IntPtr unmanaged);

        internal static partial IntPtr godotsharp_internal_unmanaged_get_script_instance_managed(IntPtr unmanaged,
            out godot_bool hasCsScriptInstance);

        internal static partial IntPtr godotsharp_internal_unmanaged_get_instance_binding_managed(IntPtr unmanaged);

        internal static partial IntPtr godotsharp_internal_unmanaged_instance_binding_create_managed(IntPtr unmanaged,
            IntPtr oldGCHandlePtr);

        internal static partial void godotsharp_internal_new_csharp_script(godot_ref* dest);

        internal static partial godot_bool godotsharp_internal_script_load(in godot_string path, godot_ref* dest);

        internal static partial void godotsharp_internal_reload_registered_script(IntPtr scriptPtr);

        internal static partial void godotsharp_array_filter_godot_objects_by_native(scoped in godot_string_name nativeName,
            scoped in godot_array input, out godot_array output);

        internal static partial void godotsharp_array_filter_godot_objects_by_non_native(scoped in godot_array input,
            out godot_array output);

        /// <summary>
        /// Creates a native Ref that holds the RefCounted object <paramref name="refCountedPtr"/>, adding a reference.
        /// </summary>
        public static partial void godotsharp_ref_new_from_ref_counted_ptr(out godot_ref dest,
            IntPtr refCountedPtr);

        /// <summary>
        /// Releases a native Ref and the memory it owns.
        /// </summary>
        public static partial void godotsharp_ref_destroy(ref godot_ref instance);

        /// <summary>
        /// Creates a native StringName from a native String. The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_string_name_new_from_string(out godot_string_name dest,
            scoped in godot_string name);

        /// <summary>
        /// Creates a native NodePath from a native String. The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_node_path_new_from_string(out godot_node_path dest,
            scoped in godot_string name);

        /// <summary>
        /// Writes the text of a native StringName to a new native String. The caller owns the result and must dispose it.
        /// </summary>
        public static partial void
            godotsharp_string_name_as_string(out godot_string dest, scoped in godot_string_name name);

        /// <summary>
        /// Writes the text form of a native NodePath to the out parameter.
        /// </summary>
        public static partial void godotsharp_node_path_as_string(out godot_string dest, scoped in godot_node_path np);

        /// <summary>
        /// Creates a native PackedByteArray with a copy of <paramref name="length"/> elements from <paramref name="src"/>. The caller owns the result and must dispose it.
        /// </summary>
        public static partial godot_packed_byte_array godotsharp_packed_byte_array_new_mem_copy(byte* src,
            int length);

        /// <summary>
        /// Creates a native PackedInt32Array with a copy of <paramref name="length"/> elements from <paramref name="src"/>. The caller owns the result and must dispose it.
        /// </summary>
        public static partial godot_packed_int32_array godotsharp_packed_int32_array_new_mem_copy(int* src,
            int length);

        /// <summary>
        /// Creates a native PackedInt64Array with a copy of <paramref name="length"/> elements from <paramref name="src"/>. The caller owns the result and must dispose it.
        /// </summary>
        public static partial godot_packed_int64_array godotsharp_packed_int64_array_new_mem_copy(long* src,
            int length);

        /// <summary>
        /// Creates a native PackedFloat32Array with a copy of <paramref name="length"/> elements from <paramref name="src"/>. The caller owns the result and must dispose it.
        /// </summary>
        public static partial godot_packed_float32_array godotsharp_packed_float32_array_new_mem_copy(float* src,
            int length);

        /// <summary>
        /// Creates a native PackedFloat64Array with a copy of <paramref name="length"/> elements from <paramref name="src"/>. The caller owns the result and must dispose it.
        /// </summary>
        public static partial godot_packed_float64_array godotsharp_packed_float64_array_new_mem_copy(double* src,
            int length);

        /// <summary>
        /// Creates a native PackedVector2Array with a copy of <paramref name="length"/> elements from <paramref name="src"/>. The caller owns the result and must dispose it.
        /// </summary>
        public static partial godot_packed_vector2_array godotsharp_packed_vector2_array_new_mem_copy(Vector2* src,
            int length);

        /// <summary>
        /// Creates a native PackedVector3Array with a copy of <paramref name="length"/> elements from <paramref name="src"/>. The caller owns the result and must dispose it.
        /// </summary>
        public static partial godot_packed_vector3_array godotsharp_packed_vector3_array_new_mem_copy(Vector3* src,
            int length);

        /// <summary>
        /// Creates a native PackedVector4Array with a copy of <paramref name="length"/> elements from <paramref name="src"/>. The caller owns the result and must dispose it.
        /// </summary>
        public static partial godot_packed_vector4_array godotsharp_packed_vector4_array_new_mem_copy(Vector4* src,
            int length);

        /// <summary>
        /// Creates a native PackedColorArray with a copy of <paramref name="length"/> elements from <paramref name="src"/>. The caller owns the result and must dispose it.
        /// </summary>
        public static partial godot_packed_color_array godotsharp_packed_color_array_new_mem_copy(Color* src,
            int length);

        /// <summary>
        /// Appends a String to a native PackedStringArray.
        /// </summary>
        public static partial void godotsharp_packed_string_array_add(ref godot_packed_string_array dest,
            in godot_string element);

        /// <summary>
        /// Creates a native Callable that calls the managed delegate behind <paramref name="delegateHandle"/>.
        /// </summary>
        public static partial void godotsharp_callable_new_with_delegate(IntPtr delegateHandle, IntPtr trampoline,
            IntPtr godotObject, out godot_callable nativeCallable);

        internal static partial godot_bool godotsharp_callable_get_data_for_marshalling(scoped in godot_callable nativeCallable,
            out IntPtr delegateHandle, out IntPtr trampoline, out IntPtr godotObject, out godot_string_name name);

        internal static partial godot_variant godotsharp_callable_call(scoped in godot_callable nativeCallable,
            godot_variant** args, int argCount, out godot_variant_call_error callError);

        internal static partial void godotsharp_callable_call_deferred(in godot_callable nativeCallable,
            godot_variant** args, int argCount);

        internal static partial Color godotsharp_color_from_ok_hsl(float h, float s, float l, float alpha);

        internal static partial float godotsharp_color_get_ok_hsl_h(in Color self);

        internal static partial float godotsharp_color_get_ok_hsl_s(in Color self);

        internal static partial float godotsharp_color_get_ok_hsl_l(in Color self);

        // GDNative functions

        // gdnative.h

        /// <summary>
        /// Calls a native MethodBind with pointers to its arguments and return value (ptrcall); no Variant conversion happens.
        /// </summary>
        public static partial void godotsharp_method_bind_ptrcall(IntPtr methodBind, IntPtr instance, void** args,
            void* ret);

        /// <summary>
        /// Calls a native MethodBind with Variant arguments and returns the Variant result; the call error is written to the out parameter. The caller owns the result and must dispose it.
        /// </summary>
        public static partial godot_variant godotsharp_method_bind_call(IntPtr methodBind, IntPtr instance,
            godot_variant** args, int argCount, out godot_variant_call_error callError);

        // variant.h

        /// <summary>
        /// Creates a native Variant holding a native StringName. The caller owns the result and must dispose it.
        /// </summary>
        public static partial void
            godotsharp_variant_new_string_name(out godot_variant dest, scoped in godot_string_name s);

        /// <summary>
        /// Creates a native Variant with a copy of another native Variant's value (collections and objects in it are shared, as in Godot). The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_variant_new_copy(out godot_variant dest, scoped in godot_variant src);

        /// <summary>
        /// Creates a native Variant holding a copy of a native NodePath. The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_variant_new_node_path(out godot_variant dest, scoped in godot_node_path np);

        /// <summary>
        /// Creates a native Variant holding a reference to a native Object (a RefCounted object gains a reference). The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_variant_new_object(out godot_variant dest, IntPtr godotObject);

        /// <summary>
        /// Creates a native Variant holding a copy of a native Transform2D. The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_variant_new_transform2d(out godot_variant dest, scoped in Transform2D t2d);

        /// <summary>
        /// Creates a native Variant holding a copy of a native Basis. The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_variant_new_basis(out godot_variant dest, scoped in Basis basis);

        /// <summary>
        /// Creates a native Variant holding a copy of a native Transform3D. The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_variant_new_transform3d(out godot_variant dest, scoped in Transform3D trans);

        /// <summary>
        /// Creates a native Variant holding a copy of a native Projection. The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_variant_new_projection(out godot_variant dest, scoped in Projection proj);

        /// <summary>
        /// Creates a native Variant holding a copy of a native AABB. The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_variant_new_aabb(out godot_variant dest, scoped in Aabb aabb);

        /// <summary>
        /// Creates a native Variant that refers to the same dictionary as a native Dictionary; dictionaries are shared by reference, not copied. The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_variant_new_dictionary(out godot_variant dest,
            scoped in godot_dictionary dict);

        /// <summary>
        /// Creates a native Variant that refers to the same array as a native Array; arrays are shared by reference, not copied. The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_variant_new_array(out godot_variant dest, scoped in godot_array arr);

        /// <summary>
        /// Creates a native Variant holding a copy of a native PackedByteArray. The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_variant_new_packed_byte_array(out godot_variant dest,
            scoped in godot_packed_byte_array pba);

        /// <summary>
        /// Creates a native Variant holding a copy of a native PackedInt32Array. The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_variant_new_packed_int32_array(out godot_variant dest,
            scoped in godot_packed_int32_array pia);

        /// <summary>
        /// Creates a native Variant holding a copy of a native PackedInt64Array. The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_variant_new_packed_int64_array(out godot_variant dest,
            scoped in godot_packed_int64_array pia);

        /// <summary>
        /// Creates a native Variant holding a copy of a native PackedFloat32Array. The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_variant_new_packed_float32_array(out godot_variant dest,
            scoped in godot_packed_float32_array pra);

        /// <summary>
        /// Creates a native Variant holding a copy of a native PackedFloat64Array. The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_variant_new_packed_float64_array(out godot_variant dest,
            scoped in godot_packed_float64_array pra);

        /// <summary>
        /// Creates a native Variant holding a copy of a native PackedStringArray. The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_variant_new_packed_string_array(out godot_variant dest,
            scoped in godot_packed_string_array psa);

        /// <summary>
        /// Creates a native Variant holding a copy of a native PackedVector2Array. The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_variant_new_packed_vector2_array(out godot_variant dest,
            scoped in godot_packed_vector2_array pv2a);

        /// <summary>
        /// Creates a native Variant holding a copy of a native PackedVector3Array. The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_variant_new_packed_vector3_array(out godot_variant dest,
            scoped in godot_packed_vector3_array pv3a);

        /// <summary>
        /// Creates a native Variant holding a copy of a native PackedVector4Array. The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_variant_new_packed_vector4_array(out godot_variant dest,
            scoped in godot_packed_vector4_array pv4a);

        /// <summary>
        /// Creates a native Variant holding a copy of a native PackedColorArray. The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_variant_new_packed_color_array(out godot_variant dest,
            scoped in godot_packed_color_array pca);

        /// <summary>
        /// Converts a native Variant to bool by Godot's Variant rules (the stored value if it is a bool, a converted value where a conversion exists, otherwise the default value).
        /// </summary>
        public static partial godot_bool godotsharp_variant_as_bool(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to int by Godot's Variant rules (the stored value if it is a int, a converted value where a conversion exists, otherwise the default value).
        /// </summary>
        public static partial Int64 godotsharp_variant_as_int(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to float by Godot's Variant rules (the stored value if it is a float, a converted value where a conversion exists, otherwise the default value).
        /// </summary>
        public static partial double godotsharp_variant_as_float(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to String by Godot's Variant rules (the stored value if it is a String, a converted value where a conversion exists, otherwise the default value). The caller owns the result and must dispose it.
        /// </summary>
        public static partial godot_string godotsharp_variant_as_string(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to Vector2 by Godot's Variant rules (the stored value if it is a Vector2, a converted value where a conversion exists, otherwise the default value).
        /// </summary>
        public static partial Vector2 godotsharp_variant_as_vector2(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to Vector2i by Godot's Variant rules (the stored value if it is a Vector2i, a converted value where a conversion exists, otherwise the default value).
        /// </summary>
        public static partial Vector2I godotsharp_variant_as_vector2i(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to Rect2 by Godot's Variant rules (the stored value if it is a Rect2, a converted value where a conversion exists, otherwise the default value).
        /// </summary>
        public static partial Rect2 godotsharp_variant_as_rect2(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to Rect2i by Godot's Variant rules (the stored value if it is a Rect2i, a converted value where a conversion exists, otherwise the default value).
        /// </summary>
        public static partial Rect2I godotsharp_variant_as_rect2i(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to Vector3 by Godot's Variant rules (the stored value if it is a Vector3, a converted value where a conversion exists, otherwise the default value).
        /// </summary>
        public static partial Vector3 godotsharp_variant_as_vector3(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to Vector3i by Godot's Variant rules (the stored value if it is a Vector3i, a converted value where a conversion exists, otherwise the default value).
        /// </summary>
        public static partial Vector3I godotsharp_variant_as_vector3i(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to Transform2D by Godot's Variant rules (the stored value if it is a Transform2D, a converted value where a conversion exists, otherwise the default value).
        /// </summary>
        public static partial Transform2D godotsharp_variant_as_transform2d(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to Vector4 by Godot's Variant rules (the stored value if it is a Vector4, a converted value where a conversion exists, otherwise the default value).
        /// </summary>
        public static partial Vector4 godotsharp_variant_as_vector4(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to Vector4i by Godot's Variant rules (the stored value if it is a Vector4i, a converted value where a conversion exists, otherwise the default value).
        /// </summary>
        public static partial Vector4I godotsharp_variant_as_vector4i(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to Plane by Godot's Variant rules (the stored value if it is a Plane, a converted value where a conversion exists, otherwise the default value).
        /// </summary>
        public static partial Plane godotsharp_variant_as_plane(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to Quaternion by Godot's Variant rules (the stored value if it is a Quaternion, a converted value where a conversion exists, otherwise the default value).
        /// </summary>
        public static partial Quaternion godotsharp_variant_as_quaternion(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to AABB by Godot's Variant rules (the stored value if it is a AABB, a converted value where a conversion exists, otherwise the default value).
        /// </summary>
        public static partial Aabb godotsharp_variant_as_aabb(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to Basis by Godot's Variant rules (the stored value if it is a Basis, a converted value where a conversion exists, otherwise the default value).
        /// </summary>
        public static partial Basis godotsharp_variant_as_basis(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to Transform3D by Godot's Variant rules (the stored value if it is a Transform3D, a converted value where a conversion exists, otherwise the default value).
        /// </summary>
        public static partial Transform3D godotsharp_variant_as_transform3d(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to Projection by Godot's Variant rules (the stored value if it is a Projection, a converted value where a conversion exists, otherwise the default value).
        /// </summary>
        public static partial Projection godotsharp_variant_as_projection(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to Color by Godot's Variant rules (the stored value if it is a Color, a converted value where a conversion exists, otherwise the default value).
        /// </summary>
        public static partial Color godotsharp_variant_as_color(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to StringName by Godot's Variant rules (the stored value if it is a StringName, a converted value where a conversion exists, otherwise the default value). The caller owns the result and must dispose it.
        /// </summary>
        public static partial godot_string_name godotsharp_variant_as_string_name(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to NodePath by Godot's Variant rules (the stored value if it is a NodePath, a converted value where a conversion exists, otherwise the default value). The caller owns the result and must dispose it.
        /// </summary>
        public static partial godot_node_path godotsharp_variant_as_node_path(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to RID by Godot's Variant rules (the stored value if it is a RID, a converted value where a conversion exists, otherwise the default value).
        /// </summary>
        public static partial Rid godotsharp_variant_as_rid(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to Callable by Godot's Variant rules (the stored value if it is a Callable, a converted value where a conversion exists, otherwise the default value). The caller owns the result and must dispose it.
        /// </summary>
        public static partial godot_callable godotsharp_variant_as_callable(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to Signal by Godot's Variant rules (the stored value if it is a Signal, a converted value where a conversion exists, otherwise the default value). The caller owns the result and must dispose it.
        /// </summary>
        public static partial godot_signal godotsharp_variant_as_signal(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to Dictionary by Godot's Variant rules (the stored value if it is a Dictionary, a converted value where a conversion exists, otherwise the default value). The caller owns the result and must dispose it.
        /// </summary>
        public static partial godot_dictionary godotsharp_variant_as_dictionary(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to Array by Godot's Variant rules (the stored value if it is a Array, a converted value where a conversion exists, otherwise the default value). The caller owns the result and must dispose it.
        /// </summary>
        public static partial godot_array godotsharp_variant_as_array(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to PackedByteArray by Godot's Variant rules (the stored value if it is a PackedByteArray, a converted value where a conversion exists, otherwise the default value). The caller owns the result and must dispose it.
        /// </summary>
        public static partial godot_packed_byte_array godotsharp_variant_as_packed_byte_array(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to PackedInt32Array by Godot's Variant rules (the stored value if it is a PackedInt32Array, a converted value where a conversion exists, otherwise the default value). The caller owns the result and must dispose it.
        /// </summary>
        public static partial godot_packed_int32_array godotsharp_variant_as_packed_int32_array(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to PackedInt64Array by Godot's Variant rules (the stored value if it is a PackedInt64Array, a converted value where a conversion exists, otherwise the default value). The caller owns the result and must dispose it.
        /// </summary>
        public static partial godot_packed_int64_array godotsharp_variant_as_packed_int64_array(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to PackedFloat32Array by Godot's Variant rules (the stored value if it is a PackedFloat32Array, a converted value where a conversion exists, otherwise the default value). The caller owns the result and must dispose it.
        /// </summary>
        public static partial godot_packed_float32_array godotsharp_variant_as_packed_float32_array(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to PackedFloat64Array by Godot's Variant rules (the stored value if it is a PackedFloat64Array, a converted value where a conversion exists, otherwise the default value). The caller owns the result and must dispose it.
        /// </summary>
        public static partial godot_packed_float64_array godotsharp_variant_as_packed_float64_array(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to PackedStringArray by Godot's Variant rules (the stored value if it is a PackedStringArray, a converted value where a conversion exists, otherwise the default value). The caller owns the result and must dispose it.
        /// </summary>
        public static partial godot_packed_string_array godotsharp_variant_as_packed_string_array(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to PackedVector2Array by Godot's Variant rules (the stored value if it is a PackedVector2Array, a converted value where a conversion exists, otherwise the default value). The caller owns the result and must dispose it.
        /// </summary>
        public static partial godot_packed_vector2_array godotsharp_variant_as_packed_vector2_array(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to PackedVector3Array by Godot's Variant rules (the stored value if it is a PackedVector3Array, a converted value where a conversion exists, otherwise the default value). The caller owns the result and must dispose it.
        /// </summary>
        public static partial godot_packed_vector3_array godotsharp_variant_as_packed_vector3_array(scoped in godot_variant self);

        /// <summary>
        /// Converts a native Variant to PackedVector4Array by Godot's Variant rules (the stored value if it is a PackedVector4Array, a converted value where a conversion exists, otherwise the default value). The caller owns the result and must dispose it.
        /// </summary>
        public static partial godot_packed_vector4_array godotsharp_variant_as_packed_vector4_array(
            in godot_variant self);

        /// <summary>
        /// Converts a native Variant to PackedColorArray by Godot's Variant rules (the stored value if it is a PackedColorArray, a converted value where a conversion exists, otherwise the default value). The caller owns the result and must dispose it.
        /// </summary>
        public static partial godot_packed_color_array godotsharp_variant_as_packed_color_array(scoped in godot_variant self);

        /// <summary>
        /// Returns whether two native Variants are equal by Godot's <c>==</c> operator.
        /// </summary>
        public static partial godot_bool godotsharp_variant_equals(scoped in godot_variant a, scoped in godot_variant b);

        // string.h

        /// <summary>
        /// Creates a native String from the null-terminated UTF-16 characters at <paramref name="contents"/>.
        /// </summary>
        public static partial void godotsharp_string_new_with_utf16_chars(out godot_string dest, char* contents);

        // string_name.h

        /// <summary>
        /// Creates a native StringName that refers to the same interned name as another. The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_string_name_new_copy(out godot_string_name dest,
            scoped in godot_string_name src);

        // node_path.h

        /// <summary>
        /// Creates a native NodePath that copies another. The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_node_path_new_copy(out godot_node_path dest, scoped in godot_node_path src);

        // array.h

        /// <summary>
        /// Creates an empty native Array. The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_array_new(out godot_array dest);

        /// <summary>
        /// Creates a native Array that refers to the same array as another (Godot arrays are shared by reference). The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_array_new_copy(out godot_array dest, scoped in godot_array src);

        /// <summary>
        /// Returns a writable pointer to the first element of a native Array.
        /// </summary>
        public static partial godot_variant* godotsharp_array_ptrw(ref godot_array self);

        // dictionary.h

        /// <summary>
        /// Creates an empty native Dictionary. The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_dictionary_new(out godot_dictionary dest);

        /// <summary>
        /// Creates a native Dictionary that refers to the same dictionary as another (Godot dictionaries are shared by reference). The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_dictionary_new_copy(out godot_dictionary dest,
            scoped in godot_dictionary src);

        // destroy functions

        /// <summary>
        /// Releases a native PackedByteArray and the memory it owns.
        /// </summary>
        public static partial void godotsharp_packed_byte_array_destroy(ref godot_packed_byte_array self);

        /// <summary>
        /// Releases a native PackedInt32Array and the memory it owns.
        /// </summary>
        public static partial void godotsharp_packed_int32_array_destroy(ref godot_packed_int32_array self);

        /// <summary>
        /// Releases a native PackedInt64Array and the memory it owns.
        /// </summary>
        public static partial void godotsharp_packed_int64_array_destroy(ref godot_packed_int64_array self);

        /// <summary>
        /// Releases a native PackedFloat32Array and the memory it owns.
        /// </summary>
        public static partial void godotsharp_packed_float32_array_destroy(ref godot_packed_float32_array self);

        /// <summary>
        /// Releases a native PackedFloat64Array and the memory it owns.
        /// </summary>
        public static partial void godotsharp_packed_float64_array_destroy(ref godot_packed_float64_array self);

        /// <summary>
        /// Releases a native PackedStringArray and the memory it owns.
        /// </summary>
        public static partial void godotsharp_packed_string_array_destroy(ref godot_packed_string_array self);

        /// <summary>
        /// Releases a native PackedVector2Array and the memory it owns.
        /// </summary>
        public static partial void godotsharp_packed_vector2_array_destroy(ref godot_packed_vector2_array self);

        /// <summary>
        /// Releases a native PackedVector3Array and the memory it owns.
        /// </summary>
        public static partial void godotsharp_packed_vector3_array_destroy(ref godot_packed_vector3_array self);

        /// <summary>
        /// Releases a native PackedVector4Array and the memory it owns.
        /// </summary>
        public static partial void godotsharp_packed_vector4_array_destroy(ref godot_packed_vector4_array self);

        /// <summary>
        /// Releases a native PackedColorArray and the memory it owns.
        /// </summary>
        public static partial void godotsharp_packed_color_array_destroy(ref godot_packed_color_array self);

        /// <summary>
        /// Releases a native Variant and the memory it owns.
        /// </summary>
        public static partial void godotsharp_variant_destroy(ref godot_variant self);

        /// <summary>
        /// Releases a native String and the memory it owns.
        /// </summary>
        public static partial void godotsharp_string_destroy(ref godot_string self);

        /// <summary>
        /// Releases a native StringName and the memory it owns.
        /// </summary>
        public static partial void godotsharp_string_name_destroy(ref godot_string_name self);

        /// <summary>
        /// Releases a native NodePath and the memory it owns.
        /// </summary>
        public static partial void godotsharp_node_path_destroy(ref godot_node_path self);

        /// <summary>
        /// Releases a native Signal and the memory it owns.
        /// </summary>
        public static partial void godotsharp_signal_destroy(ref godot_signal self);

        /// <summary>
        /// Releases a native Callable and the memory it owns.
        /// </summary>
        public static partial void godotsharp_callable_destroy(ref godot_callable self);

        /// <summary>
        /// Releases a native Array and the memory it owns.
        /// </summary>
        public static partial void godotsharp_array_destroy(ref godot_array self);

        /// <summary>
        /// Releases a native Dictionary and the memory it owns.
        /// </summary>
        public static partial void godotsharp_dictionary_destroy(ref godot_dictionary self);

        // Array

        /// <summary>
        /// Runs Godot's <c>Array.add()</c> on a native Array.
        /// </summary>
        public static partial int godotsharp_array_add(ref godot_array self, in godot_variant item);

        /// <summary>
        /// Appends all elements of a native Array to another.
        /// </summary>
        public static partial int godotsharp_array_add_range(ref godot_array self, in godot_array collection);

        /// <summary>
        /// Runs Godot's <c>Array.binary_search()</c> on a native Array.
        /// </summary>
        public static partial int godotsharp_array_binary_search(ref godot_array self, int index, int count, in godot_variant value);

        /// <summary>
        /// Runs Godot's <c>Array.duplicate()</c> on a native Array.
        /// </summary>
        public static partial void godotsharp_array_duplicate(scoped ref godot_array self, godot_bool deep, out godot_array dest);

        /// <summary>
        /// Runs Godot's <c>Array.fill()</c> on a native Array.
        /// </summary>
        public static partial void godotsharp_array_fill(ref godot_array self, in godot_variant value);

        /// <summary>
        /// Runs Godot's <c>Array.index_of()</c> on a native Array.
        /// </summary>
        public static partial int godotsharp_array_index_of(ref godot_array self, in godot_variant item, int index = 0);

        /// <summary>
        /// Runs Godot's <c>Array.insert()</c> on a native Array.
        /// </summary>
        public static partial void godotsharp_array_insert(ref godot_array self, int index, in godot_variant item);

        /// <summary>
        /// Runs Godot's <c>Array.last_index_of()</c> on a native Array.
        /// </summary>
        public static partial int godotsharp_array_last_index_of(ref godot_array self, in godot_variant item, int index);

        /// <summary>
        /// Runs Godot's <c>Array.make_read_only()</c> on a native Array.
        /// </summary>
        public static partial void godotsharp_array_make_read_only(ref godot_array self);

        /// <summary>
        /// Makes a native Array typed: its elements must be of the given Variant type, class and script.
        /// </summary>
        public static partial void godotsharp_array_set_typed(
            ref godot_array self,
            uint elemType,
            in godot_string_name elemClassName,
            in godot_ref elemScript);

        /// <summary>
        /// Returns whether a native Array is typed.
        /// </summary>
        public static partial godot_bool godotsharp_array_is_typed(ref godot_array self);

        /// <summary>
        /// Runs Godot's <c>Array.max()</c> on a native Array.
        /// </summary>
        public static partial void godotsharp_array_max(scoped ref godot_array self, out godot_variant value);

        /// <summary>
        /// Runs Godot's <c>Array.min()</c> on a native Array.
        /// </summary>
        public static partial void godotsharp_array_min(scoped ref godot_array self, out godot_variant value);

        /// <summary>
        /// Runs Godot's <c>Array.pick_random()</c> on a native Array.
        /// </summary>
        public static partial void godotsharp_array_pick_random(scoped ref godot_array self, out godot_variant value);

        /// <summary>
        /// Returns whether two native Arrays have equal elements, comparing nested collections by content.
        /// </summary>
        public static partial godot_bool godotsharp_array_recursive_equal(ref godot_array self, in godot_array other);

        /// <summary>
        /// Runs Godot's <c>Array.remove_at()</c> on a native Array.
        /// </summary>
        public static partial void godotsharp_array_remove_at(ref godot_array self, int index);

        /// <summary>
        /// Runs Godot's <c>Array.resize()</c> on a native Array.
        /// </summary>
        public static partial Error godotsharp_array_resize(ref godot_array self, int newSize);

        /// <summary>
        /// Runs Godot's <c>Array.reverse()</c> on a native Array.
        /// </summary>
        public static partial void godotsharp_array_reverse(ref godot_array self);

        /// <summary>
        /// Runs Godot's <c>Array.shuffle()</c> on a native Array.
        /// </summary>
        public static partial void godotsharp_array_shuffle(ref godot_array self);

        /// <summary>
        /// Runs Godot's <c>Array.slice()</c> on a native Array.
        /// </summary>
        public static partial void godotsharp_array_slice(scoped ref godot_array self, int start, int end,
            int step, godot_bool deep, out godot_array dest);

        /// <summary>
        /// Runs Godot's <c>Array.sort()</c> on a native Array.
        /// </summary>
        public static partial void godotsharp_array_sort(ref godot_array self);

        /// <summary>
        /// Runs Godot's <c>Array.to_string()</c> on a native Array.
        /// </summary>
        public static partial void godotsharp_array_to_string(ref godot_array self, out godot_string str);

        /// <summary>
        /// Compresses a native PackedByteArray, as Godot's <c>PackedByteArray.compress()</c> does.
        /// </summary>
        public static partial void godotsharp_packed_byte_array_compress(scoped in godot_packed_byte_array src, int mode, out godot_packed_byte_array dst);

        /// <summary>
        /// Decompresses a native PackedByteArray to a known size, as Godot's <c>PackedByteArray.decompress()</c> does.
        /// </summary>
        public static partial void godotsharp_packed_byte_array_decompress(scoped in godot_packed_byte_array src, long bufferSize, int mode, out godot_packed_byte_array dst);

        /// <summary>
        /// Decompresses a native PackedByteArray of unknown size, as Godot's <c>PackedByteArray.decompress_dynamic()</c> does.
        /// </summary>
        public static partial void godotsharp_packed_byte_array_decompress_dynamic(scoped in godot_packed_byte_array src, long bufferSize, int mode, out godot_packed_byte_array dst);

        // Dictionary

        /// <summary>
        /// Looks up a key in a native Dictionary; returns whether it exists and writes its value to the out parameter.
        /// </summary>
        public static partial godot_bool godotsharp_dictionary_try_get_value(scoped ref godot_dictionary self,
            scoped in godot_variant key,
            out godot_variant value);

        /// <summary>
        /// Sets the value of a key in a native Dictionary, adding the key if needed.
        /// </summary>
        public static partial void godotsharp_dictionary_set_value(ref godot_dictionary self, in godot_variant key,
            in godot_variant value);

        /// <summary>
        /// Runs Godot's <c>Dictionary.keys()</c> on a native Dictionary.
        /// </summary>
        public static partial void godotsharp_dictionary_keys(scoped ref godot_dictionary self, out godot_array dest);

        /// <summary>
        /// Runs Godot's <c>Dictionary.values()</c> on a native Dictionary.
        /// </summary>
        public static partial void godotsharp_dictionary_values(scoped ref godot_dictionary self, out godot_array dest);

        /// <summary>
        /// Returns the number of entries in a native Dictionary.
        /// </summary>
        public static partial int godotsharp_dictionary_count(ref godot_dictionary self);

        /// <summary>
        /// Writes the key and value at an index of a native Dictionary's insertion order to the out parameters.
        /// </summary>
        public static partial void godotsharp_dictionary_key_value_pair_at(scoped ref godot_dictionary self, int index,
            out godot_variant key, out godot_variant value);

        /// <summary>
        /// Adds a key and value to a native Dictionary.
        /// </summary>
        public static partial void godotsharp_dictionary_add(ref godot_dictionary self, in godot_variant key,
            in godot_variant value);

        /// <summary>
        /// Runs Godot's <c>Dictionary.clear()</c> on a native Dictionary.
        /// </summary>
        public static partial void godotsharp_dictionary_clear(ref godot_dictionary self);

        /// <summary>
        /// Runs Godot's <c>Dictionary.contains_key()</c> on a native Dictionary.
        /// </summary>
        public static partial godot_bool godotsharp_dictionary_contains_key(ref godot_dictionary self,
            in godot_variant key);

        /// <summary>
        /// Runs Godot's <c>Dictionary.duplicate()</c> on a native Dictionary.
        /// </summary>
        public static partial void godotsharp_dictionary_duplicate(scoped ref godot_dictionary self, godot_bool deep,
            out godot_dictionary dest);

        /// <summary>
        /// Runs Godot's <c>Dictionary.merge()</c> on a native Dictionary.
        /// </summary>
        public static partial void godotsharp_dictionary_merge(ref godot_dictionary self, in godot_dictionary dictionary, godot_bool overwrite);

        /// <summary>
        /// Returns whether two native Dictionaries have equal entries, comparing nested collections by content.
        /// </summary>
        public static partial godot_bool godotsharp_dictionary_recursive_equal(ref godot_dictionary self, in godot_dictionary other);

        /// <summary>
        /// Runs Godot's <c>Dictionary.remove_key()</c> on a native Dictionary.
        /// </summary>
        public static partial godot_bool godotsharp_dictionary_remove_key(ref godot_dictionary self,
            in godot_variant key);

        /// <summary>
        /// Runs Godot's <c>Dictionary.make_read_only()</c> on a native Dictionary.
        /// </summary>
        public static partial void godotsharp_dictionary_make_read_only(ref godot_dictionary self);

        /// <summary>
        /// Makes a native Dictionary typed: its keys and values must be of the given Variant types, classes and scripts.
        /// </summary>
        public static partial void godotsharp_dictionary_set_typed(
            ref godot_dictionary self,
            uint keyType,
            in godot_string_name keyClassName,
            in godot_ref keyScript,
            uint valueType,
            in godot_string_name valueClassName,
            in godot_ref valueScript);

        /// <summary>
        /// Runs Godot's <c>Dictionary.is_typed_key()</c> on a native Dictionary.
        /// </summary>
        public static partial godot_bool godotsharp_dictionary_is_typed_key(ref godot_dictionary self);

        /// <summary>
        /// Runs Godot's <c>Dictionary.is_typed_value()</c> on a native Dictionary.
        /// </summary>
        public static partial godot_bool godotsharp_dictionary_is_typed_value(ref godot_dictionary self);

        /// <summary>
        /// Runs Godot's <c>Dictionary.get_typed_key_builtin()</c> on a native Dictionary.
        /// </summary>
        public static partial uint godotsharp_dictionary_get_typed_key_builtin(ref godot_dictionary self);

        /// <summary>
        /// Runs Godot's <c>Dictionary.get_typed_value_builtin()</c> on a native Dictionary.
        /// </summary>
        public static partial uint godotsharp_dictionary_get_typed_value_builtin(ref godot_dictionary self);

        /// <summary>
        /// Runs Godot's <c>Dictionary.get_typed_key_class_name()</c> on a native Dictionary.
        /// </summary>
        public static partial void godotsharp_dictionary_get_typed_key_class_name(ref godot_dictionary self, out godot_string_name dest);

        /// <summary>
        /// Runs Godot's <c>Dictionary.get_typed_value_class_name()</c> on a native Dictionary.
        /// </summary>
        public static partial void godotsharp_dictionary_get_typed_value_class_name(ref godot_dictionary self, out godot_string_name dest);

        /// <summary>
        /// Runs Godot's <c>Dictionary.get_typed_key_script()</c> on a native Dictionary.
        /// </summary>
        public static partial void godotsharp_dictionary_get_typed_key_script(ref godot_dictionary self, out godot_variant dest);

        /// <summary>
        /// Runs Godot's <c>Dictionary.get_typed_value_script()</c> on a native Dictionary.
        /// </summary>
        public static partial void godotsharp_dictionary_get_typed_value_script(ref godot_dictionary self, out godot_variant dest);

        /// <summary>
        /// Runs Godot's <c>Dictionary.to_string()</c> on a native Dictionary.
        /// </summary>
        public static partial void godotsharp_dictionary_to_string(scoped ref godot_dictionary self, out godot_string str);

        // StringExtensions

        /// <summary>
        /// Runs Godot's <c>String.simplify_path()</c> on a native String.
        /// </summary>
        public static partial void godotsharp_string_simplify_path(scoped in godot_string self,
            out godot_string simplifiedPath);

        /// <summary>
        /// Runs Godot's <c>String.capitalize()</c> on a native String.
        /// </summary>
        public static partial void godotsharp_string_capitalize(scoped in godot_string self,
            out godot_string capitalized);

        /// <summary>
        /// Runs Godot's <c>String.to_camel_case()</c> on a native String.
        /// </summary>
        public static partial void godotsharp_string_to_camel_case(scoped in godot_string self,
            out godot_string camelCase);

        /// <summary>
        /// Runs Godot's <c>String.to_pascal_case()</c> on a native String.
        /// </summary>
        public static partial void godotsharp_string_to_pascal_case(scoped in godot_string self,
            out godot_string pascalCase);

        /// <summary>
        /// Runs Godot's <c>String.to_snake_case()</c> on a native String.
        /// </summary>
        public static partial void godotsharp_string_to_snake_case(scoped in godot_string self,
            out godot_string snakeCase);

        /// <summary>
        /// Runs Godot's <c>String.to_kebab_case()</c> on a native String.
        /// </summary>
        public static partial void godotsharp_string_to_kebab_case(scoped in godot_string self,
            out godot_string kebabCase);

        /// <summary>
        /// Runs Godot's <c>String.casecmp_to()</c>: compares two native Strings by Unicode code point and returns -1, 0 or 1.
        /// </summary>
        public static partial int godotsharp_string_casecmp_to(scoped in godot_string self, scoped in godot_string to);

        /// <summary>
        /// Runs Godot's <c>String.nocasecmp_to()</c>: compares two native Strings by code point after converting both to
        /// upper case with the engine's case table, and returns -1, 0 or 1.
        /// </summary>
        public static partial int godotsharp_string_nocasecmp_to(scoped in godot_string self, scoped in godot_string to);

        // NodePath

        /// <summary>
        /// Returns a native NodePath with all names turned into subnames, as Godot's <c>NodePath.get_as_property_path()</c> does. The caller owns the result and must dispose it.
        /// </summary>
        public static partial void godotsharp_node_path_get_as_property_path(in godot_node_path self,
            ref godot_node_path dest);

        /// <summary>
        /// Runs Godot's <c>NodePath.get_concatenated_names()</c> on a native NodePath.
        /// </summary>
        public static partial void godotsharp_node_path_get_concatenated_names(scoped in godot_node_path self,
            out godot_string names);

        /// <summary>
        /// Runs Godot's <c>NodePath.get_concatenated_subnames()</c> on a native NodePath.
        /// </summary>
        public static partial void godotsharp_node_path_get_concatenated_subnames(scoped in godot_node_path self,
            out godot_string subnames);

        /// <summary>
        /// Runs Godot's <c>NodePath.get_name()</c> on a native NodePath.
        /// </summary>
        public static partial void godotsharp_node_path_get_name(scoped in godot_node_path self, int idx,
            out godot_string name);

        /// <summary>
        /// Runs Godot's <c>NodePath.get_name_count()</c> on a native NodePath.
        /// </summary>
        public static partial int godotsharp_node_path_get_name_count(in godot_node_path self);

        /// <summary>
        /// Runs Godot's <c>NodePath.get_subname()</c> on a native NodePath.
        /// </summary>
        public static partial void godotsharp_node_path_get_subname(scoped in godot_node_path self, int idx,
            out godot_string subname);

        /// <summary>
        /// Runs Godot's <c>NodePath.get_subname_count()</c> on a native NodePath.
        /// </summary>
        public static partial int godotsharp_node_path_get_subname_count(in godot_node_path self);

        /// <summary>
        /// Runs Godot's <c>NodePath.is_absolute()</c> on a native NodePath.
        /// </summary>
        public static partial godot_bool godotsharp_node_path_is_absolute(in godot_node_path self);

        /// <summary>
        /// Returns whether two native NodePaths are equal.
        /// </summary>
        public static partial godot_bool godotsharp_node_path_equals(in godot_node_path self, in godot_node_path other);

        /// <summary>
        /// Returns the hash of a native NodePath.
        /// </summary>
        public static partial int godotsharp_node_path_hash(in godot_node_path self);

        // GD, etc

        internal static partial void godotsharp_bytes_to_var(scoped in godot_packed_byte_array bytes,
            godot_bool allowObjects,
            out godot_variant ret);

        internal static partial void godotsharp_convert(scoped in godot_variant what, int type,
            out godot_variant ret);

        internal static partial int godotsharp_hash(in godot_variant variant);

        internal static partial IntPtr godotsharp_instance_from_id(ulong instanceId);

        internal static partial void godotsharp_print(in godot_string what);

        /// <summary>
        /// Prints <paramref name="what"/> to the output with BBCode formatting, as <c>print_rich()</c> does.
        /// </summary>
        public static partial void godotsharp_print_rich(in godot_string what);

        internal static partial void godotsharp_printerr(in godot_string what);

        internal static partial void godotsharp_printraw(in godot_string what);

        internal static partial void godotsharp_prints(in godot_string what);

        internal static partial void godotsharp_printt(in godot_string what);

        internal static partial float godotsharp_randf();

        internal static partial uint godotsharp_randi();

        internal static partial void godotsharp_randomize();

        internal static partial double godotsharp_randf_range(double from, double to);

        internal static partial double godotsharp_randfn(double mean, double deviation);

        internal static partial int godotsharp_randi_range(int from, int to);

        internal static partial uint godotsharp_rand_from_seed(ulong seed, out ulong newSeed);

        internal static partial void godotsharp_seed(ulong seed);

        internal static partial void godotsharp_weakref(IntPtr godotObject, out godot_ref weakRef);

        internal static partial void godotsharp_str_to_var(scoped in godot_string str, out godot_variant ret);

        internal static partial void godotsharp_var_to_bytes(scoped in godot_variant what, godot_bool fullObjects,
            out godot_packed_byte_array bytes);

        internal static partial void godotsharp_var_to_str(scoped in godot_variant variant, out godot_string ret);

        internal static partial void godotsharp_err_print_error(in godot_string function, in godot_string file, int line, in godot_string error, in godot_string message = default, godot_bool editorNotify = godot_bool.False, godot_error_handler_type type = godot_error_handler_type.ERR_HANDLER_ERROR);

        // Object

        /// <summary>
        /// Returns the text form of a native Object, as Godot's <c>Object.to_string()</c> does.
        /// </summary>
        public static partial void godotsharp_object_to_string(IntPtr godotObject, out godot_string str);
    }
}
