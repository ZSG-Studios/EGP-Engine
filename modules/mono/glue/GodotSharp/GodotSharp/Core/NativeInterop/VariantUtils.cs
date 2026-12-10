// ReSharper disable InconsistentNaming

using System;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using Godot.Collections;


#nullable enable

namespace Godot.NativeInterop
{
    /// <summary>
    /// Converts between managed values and native Variants (<see cref="godot_variant"/>). Generated bindings and source-generated code use these helpers.
    /// </summary>
    public static partial class VariantUtils
    {
        /// <summary>
        /// Creates a native Variant holding <paramref name="from"/>.
        /// </summary>
        public static godot_variant CreateFromRid(Rid from)
            => new() { Type = Variant.Type.Rid, Rid = from };

        /// <summary>
        /// Creates a native Variant holding <paramref name="from"/>.
        /// </summary>
        public static godot_variant CreateFromBool(bool from)
            => new() { Type = Variant.Type.Bool, Bool = from.ToGodotBool() };

        /// <summary>
        /// Creates a native Variant of type Int holding <paramref name="from"/>.
        /// </summary>
        public static godot_variant CreateFromInt(long from)
            => new() { Type = Variant.Type.Int, Int = from };

        /// <summary>
        /// Creates a native Variant of type Int holding <paramref name="from"/>.
        /// </summary>
        public static godot_variant CreateFromInt(ulong from)
            => new() { Type = Variant.Type.Int, Int = (long)from };

        /// <summary>
        /// Creates a native Variant of type Float holding <paramref name="from"/>.
        /// </summary>
        public static godot_variant CreateFromFloat(double from)
            => new() { Type = Variant.Type.Float, Float = from };

        /// <summary>
        /// Creates a native Variant holding <paramref name="from"/>.
        /// </summary>
        public static godot_variant CreateFromVector2(Vector2 from)
            => new() { Type = Variant.Type.Vector2, Vector2 = from };

        /// <summary>
        /// Creates a native Variant holding <paramref name="from"/>.
        /// </summary>
        public static godot_variant CreateFromVector2I(Vector2I from)
            => new() { Type = Variant.Type.Vector2I, Vector2I = from };

        /// <summary>
        /// Creates a native Variant holding <paramref name="from"/>.
        /// </summary>
        public static godot_variant CreateFromVector3(Vector3 from)
            => new() { Type = Variant.Type.Vector3, Vector3 = from };

        /// <summary>
        /// Creates a native Variant holding <paramref name="from"/>.
        /// </summary>
        public static godot_variant CreateFromVector3I(Vector3I from)
            => new() { Type = Variant.Type.Vector3I, Vector3I = from };

        /// <summary>
        /// Creates a native Variant holding <paramref name="from"/>.
        /// </summary>
        public static godot_variant CreateFromVector4(Vector4 from)
            => new() { Type = Variant.Type.Vector4, Vector4 = from };

        /// <summary>
        /// Creates a native Variant holding <paramref name="from"/>.
        /// </summary>
        public static godot_variant CreateFromVector4I(Vector4I from)
            => new() { Type = Variant.Type.Vector4I, Vector4I = from };

        /// <summary>
        /// Creates a native Variant holding <paramref name="from"/>.
        /// </summary>
        public static godot_variant CreateFromRect2(Rect2 from)
            => new() { Type = Variant.Type.Rect2, Rect2 = from };

        /// <summary>
        /// Creates a native Variant holding <paramref name="from"/>.
        /// </summary>
        public static godot_variant CreateFromRect2I(Rect2I from)
            => new() { Type = Variant.Type.Rect2I, Rect2I = from };

        /// <summary>
        /// Creates a native Variant holding <paramref name="from"/>.
        /// </summary>
        public static godot_variant CreateFromQuaternion(Quaternion from)
            => new() { Type = Variant.Type.Quaternion, Quaternion = from };

        /// <summary>
        /// Creates a native Variant holding <paramref name="from"/>.
        /// </summary>
        public static godot_variant CreateFromColor(Color from)
            => new() { Type = Variant.Type.Color, Color = from };

        /// <summary>
        /// Creates a native Variant holding <paramref name="from"/>.
        /// </summary>
        public static godot_variant CreateFromPlane(Plane from)
            => new() { Type = Variant.Type.Plane, Plane = from };

        /// <summary>
        /// Creates a native Variant holding <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_variant CreateFromTransform2D(Transform2D from)
        {
            NativeFuncs.godotsharp_variant_new_transform2d(out godot_variant ret, from);
            return ret;
        }

        /// <summary>
        /// Creates a native Variant holding <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_variant CreateFromBasis(Basis from)
        {
            NativeFuncs.godotsharp_variant_new_basis(out godot_variant ret, from);
            return ret;
        }

        /// <summary>
        /// Creates a native Variant holding <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_variant CreateFromTransform3D(Transform3D from)
        {
            NativeFuncs.godotsharp_variant_new_transform3d(out godot_variant ret, from);
            return ret;
        }

        /// <summary>
        /// Creates a native Variant holding <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_variant CreateFromProjection(Projection from)
        {
            NativeFuncs.godotsharp_variant_new_projection(out godot_variant ret, from);
            return ret;
        }

        /// <summary>
        /// Creates a native Variant holding <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_variant CreateFromAabb(Aabb from)
        {
            NativeFuncs.godotsharp_variant_new_aabb(out godot_variant ret, from);
            return ret;
        }

        /// <summary>
        /// Creates a native Variant that holds <paramref name="from"/> as its Callable, taking ownership: the Variant now releases it, so the caller must not dispose it. The caller owns the returned native value and must dispose it.
        /// </summary>
        // Explicit name to make it very clear
        public static godot_variant CreateFromCallableTakingOwnershipOfDisposableValue(godot_callable from)
            => new() { Type = Variant.Type.Callable, Callable = from };

        /// <summary>
        /// Creates a native Variant holding <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static godot_variant CreateFromCallable(Callable from)
            => CreateFromCallableTakingOwnershipOfDisposableValue(
                Marshaling.ConvertCallableToNative(from));

        /// <summary>
        /// Creates a native Variant that holds <paramref name="from"/> as its Signal, taking ownership: the Variant now releases it, so the caller must not dispose it. The caller owns the returned native value and must dispose it.
        /// </summary>
        // Explicit name to make it very clear
        public static godot_variant CreateFromSignalTakingOwnershipOfDisposableValue(godot_signal from)
            => new() { Type = Variant.Type.Signal, Signal = from };

        /// <summary>
        /// Creates a native Variant holding <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static godot_variant CreateFromSignal(Signal from)
            => CreateFromSignalTakingOwnershipOfDisposableValue(
                Marshaling.ConvertSignalToNative(from));

        /// <summary>
        /// Creates a native Variant that holds <paramref name="from"/> as its String, taking ownership: the Variant now releases it, so the caller must not dispose it. The caller owns the returned native value and must dispose it.
        /// </summary>
        // Explicit name to make it very clear
        public static godot_variant CreateFromStringTakingOwnershipOfDisposableValue(godot_string from)
            => new() { Type = Variant.Type.String, String = from };

        /// <summary>
        /// Creates a native Variant holding <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static godot_variant CreateFromString(string? from)
            => CreateFromStringTakingOwnershipOfDisposableValue(Marshaling.ConvertStringToNative(from));

        /// <summary>
        /// Creates a native Variant holding a copy of the native PackedByteArray <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_variant CreateFromPackedByteArray(scoped in godot_packed_byte_array from)
        {
            NativeFuncs.godotsharp_variant_new_packed_byte_array(out godot_variant ret, from);
            return ret;
        }

        /// <summary>
        /// Creates a native Variant holding a copy of the native PackedInt32Array <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_variant CreateFromPackedInt32Array(scoped in godot_packed_int32_array from)
        {
            NativeFuncs.godotsharp_variant_new_packed_int32_array(out godot_variant ret, from);
            return ret;
        }

        /// <summary>
        /// Creates a native Variant holding a copy of the native PackedInt64Array <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_variant CreateFromPackedInt64Array(scoped in godot_packed_int64_array from)
        {
            NativeFuncs.godotsharp_variant_new_packed_int64_array(out godot_variant ret, from);
            return ret;
        }

        /// <summary>
        /// Creates a native Variant holding a copy of the native PackedFloat32Array <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_variant CreateFromPackedFloat32Array(scoped in godot_packed_float32_array from)
        {
            NativeFuncs.godotsharp_variant_new_packed_float32_array(out godot_variant ret, from);
            return ret;
        }

        /// <summary>
        /// Creates a native Variant holding a copy of the native PackedFloat64Array <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_variant CreateFromPackedFloat64Array(scoped in godot_packed_float64_array from)
        {
            NativeFuncs.godotsharp_variant_new_packed_float64_array(out godot_variant ret, from);
            return ret;
        }

        /// <summary>
        /// Creates a native Variant holding a copy of the native PackedStringArray <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_variant CreateFromPackedStringArray(scoped in godot_packed_string_array from)
        {
            NativeFuncs.godotsharp_variant_new_packed_string_array(out godot_variant ret, from);
            return ret;
        }

        /// <summary>
        /// Creates a native Variant holding a copy of the native PackedVector2Array <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_variant CreateFromPackedVector2Array(scoped in godot_packed_vector2_array from)
        {
            NativeFuncs.godotsharp_variant_new_packed_vector2_array(out godot_variant ret, from);
            return ret;
        }

        /// <summary>
        /// Creates a native Variant holding a copy of the native PackedVector3Array <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_variant CreateFromPackedVector3Array(scoped in godot_packed_vector3_array from)
        {
            NativeFuncs.godotsharp_variant_new_packed_vector3_array(out godot_variant ret, from);
            return ret;
        }

        /// <summary>
        /// Creates a native Variant holding a copy of the native PackedVector4Array <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_variant CreateFromPackedVector4Array(scoped in godot_packed_vector4_array from)
        {
            NativeFuncs.godotsharp_variant_new_packed_vector4_array(out godot_variant ret, from);
            return ret;
        }

        /// <summary>
        /// Creates a native Variant holding a copy of the native PackedColorArray <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_variant CreateFromPackedColorArray(scoped in godot_packed_color_array from)
        {
            NativeFuncs.godotsharp_variant_new_packed_color_array(out godot_variant ret, from);
            return ret;
        }

        /// <summary>
        /// Creates a native Variant holding a PackedByteArray with a copy of the elements of <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static godot_variant CreateFromPackedByteArray(scoped Span<byte> from)
        {
            using var nativePackedArray = Marshaling.ConvertSystemArrayToNativePackedByteArray(from);
            return CreateFromPackedByteArray(nativePackedArray);
        }

        /// <summary>
        /// Creates a native Variant holding a PackedInt32Array with a copy of the elements of <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static godot_variant CreateFromPackedInt32Array(scoped Span<int> from)
        {
            using var nativePackedArray = Marshaling.ConvertSystemArrayToNativePackedInt32Array(from);
            return CreateFromPackedInt32Array(nativePackedArray);
        }

        /// <summary>
        /// Creates a native Variant holding a PackedInt64Array with a copy of the elements of <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static godot_variant CreateFromPackedInt64Array(scoped Span<long> from)
        {
            using var nativePackedArray = Marshaling.ConvertSystemArrayToNativePackedInt64Array(from);
            return CreateFromPackedInt64Array(nativePackedArray);
        }

        /// <summary>
        /// Creates a native Variant holding a PackedFloat32Array with a copy of the elements of <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static godot_variant CreateFromPackedFloat32Array(scoped Span<float> from)
        {
            using var nativePackedArray = Marshaling.ConvertSystemArrayToNativePackedFloat32Array(from);
            return CreateFromPackedFloat32Array(nativePackedArray);
        }

        /// <summary>
        /// Creates a native Variant holding a PackedFloat64Array with a copy of the elements of <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static godot_variant CreateFromPackedFloat64Array(scoped Span<double> from)
        {
            using var nativePackedArray = Marshaling.ConvertSystemArrayToNativePackedFloat64Array(from);
            return CreateFromPackedFloat64Array(nativePackedArray);
        }

        /// <summary>
        /// Creates a native Variant holding a PackedStringArray with a copy of the elements of <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static godot_variant CreateFromPackedStringArray(scoped Span<string> from)
        {
            using var nativePackedArray = Marshaling.ConvertSystemArrayToNativePackedStringArray(from);
            return CreateFromPackedStringArray(nativePackedArray);
        }

        /// <summary>
        /// Creates a native Variant holding a PackedVector2Array with a copy of the elements of <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static godot_variant CreateFromPackedVector2Array(scoped Span<Vector2> from)
        {
            using var nativePackedArray = Marshaling.ConvertSystemArrayToNativePackedVector2Array(from);
            return CreateFromPackedVector2Array(nativePackedArray);
        }

        /// <summary>
        /// Creates a native Variant holding a PackedVector3Array with a copy of the elements of <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static godot_variant CreateFromPackedVector3Array(scoped Span<Vector3> from)
        {
            using var nativePackedArray = Marshaling.ConvertSystemArrayToNativePackedVector3Array(from);
            return CreateFromPackedVector3Array(nativePackedArray);
        }

        /// <summary>
        /// Creates a native Variant holding a PackedVector4Array with a copy of the elements of <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static godot_variant CreateFromPackedVector4Array(scoped Span<Vector4> from)
        {
            using var nativePackedArray = Marshaling.ConvertSystemArrayToNativePackedVector4Array(from);
            return CreateFromPackedVector4Array(nativePackedArray);
        }

        /// <summary>
        /// Creates a native Variant holding a PackedColorArray with a copy of the elements of <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static godot_variant CreateFromPackedColorArray(scoped Span<Color> from)
        {
            using var nativePackedArray = Marshaling.ConvertSystemArrayToNativePackedColorArray(from);
            return CreateFromPackedColorArray(nativePackedArray);
        }

        /// <summary>
        /// Creates a native Variant holding a Godot Array with the elements of <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_variant CreateFromSystemArrayOfStringName(scoped Span<StringName> from)
        {
            if (from.IsEmpty && Unsafe.IsNullRef(ref MemoryMarshal.GetReference(from)))
                return default;
            using var fromGodot = new Collections.Array(from);
            return CreateFromArray((godot_array)fromGodot.NativeValue);
        }

        /// <summary>
        /// Creates a native Variant holding a Godot Array with the elements of <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_variant CreateFromSystemArrayOfNodePath(scoped Span<NodePath> from)
        {
            if (from.IsEmpty && Unsafe.IsNullRef(ref MemoryMarshal.GetReference(from)))
                return default;
            using var fromGodot = new Collections.Array(from);
            return CreateFromArray((godot_array)fromGodot.NativeValue);
        }

        /// <summary>
        /// Creates a native Variant holding a Godot Array with the elements of <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_variant CreateFromSystemArrayOfRid(scoped Span<Rid> from)
        {
            if (from.IsEmpty && Unsafe.IsNullRef(ref MemoryMarshal.GetReference(from)))
                return default;
            using var fromGodot = new Collections.Array(from);
            return CreateFromArray((godot_array)fromGodot.NativeValue);
        }

        /// <summary>
        /// Creates a native Variant holding a Godot Array with the elements of <paramref name="from"/>, or a Nil Variant if <paramref name="from"/> is <see langword="null"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_variant CreateFromSystemArrayOfGodotObject(GodotObject[]? from)
        {
            if (from == null)
                return default; // Nil
            using var fromGodot = new Collections.Array(from);
            return CreateFromArray((godot_array)fromGodot.NativeValue);
        }

        /// <summary>
        /// Creates a native Variant that refers to the same Godot array as the native Array <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_variant CreateFromArray(scoped in godot_array from)
        {
            NativeFuncs.godotsharp_variant_new_array(out godot_variant ret, from);
            return ret;
        }

        /// <summary>
        /// Creates a native Variant that refers to the same Godot array as <paramref name="from"/>, or a Nil Variant if it is <see langword="null"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static godot_variant CreateFromArray(Collections.Array? from)
            => from != null ? CreateFromArray((godot_array)from.NativeValue) : default;

        /// <summary>
        /// Creates a native Variant that refers to the same Godot array as <paramref name="from"/>, or a Nil Variant if it is <see langword="null"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static godot_variant CreateFromArray<[MustBeVariant] T>(Array<T>? from)
            => from != null ? CreateFromArray((godot_array)((Collections.Array)from).NativeValue) : default;

        /// <summary>
        /// Creates a native Variant that refers to the same Godot dictionary as the native Dictionary <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_variant CreateFromDictionary(scoped in godot_dictionary from)
        {
            NativeFuncs.godotsharp_variant_new_dictionary(out godot_variant ret, from);
            return ret;
        }

        /// <summary>
        /// Creates a native Variant that refers to the same Godot dictionary as <paramref name="from"/>, or a Nil Variant if it is <see langword="null"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static godot_variant CreateFromDictionary(Dictionary? from)
            => from != null ? CreateFromDictionary((godot_dictionary)from.NativeValue) : default;

        /// <summary>
        /// Creates a native Variant that refers to the same Godot dictionary as <paramref name="from"/>, or a Nil Variant if it is <see langword="null"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static godot_variant CreateFromDictionary<[MustBeVariant] TKey, [MustBeVariant] TValue>(Dictionary<TKey, TValue>? from)
            => from != null ? CreateFromDictionary((godot_dictionary)((Dictionary)from).NativeValue) : default;

        /// <summary>
        /// Creates a native Variant holding a copy of the native StringName <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_variant CreateFromStringName(scoped in godot_string_name from)
        {
            NativeFuncs.godotsharp_variant_new_string_name(out godot_variant ret, from);
            return ret;
        }

        /// <summary>
        /// Creates a native Variant holding <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static godot_variant CreateFromStringName(StringName? from)
            => from != null ? CreateFromStringName((godot_string_name)from.NativeValue) : default;

        /// <summary>
        /// Creates a native Variant holding a copy of the native NodePath <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_variant CreateFromNodePath(scoped in godot_node_path from)
        {
            NativeFuncs.godotsharp_variant_new_node_path(out godot_variant ret, from);
            return ret;
        }

        /// <summary>
        /// Creates a native Variant holding <paramref name="from"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static godot_variant CreateFromNodePath(NodePath? from)
            => from != null ? CreateFromNodePath((godot_node_path)from.NativeValue) : default;

        /// <summary>
        /// Creates a native Variant holding the native object <paramref name="from"/>, or a Nil Variant if it is <see cref="IntPtr.Zero"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_variant CreateFromGodotObjectPtr(IntPtr from)
        {
            if (from == IntPtr.Zero)
                return new godot_variant();
            NativeFuncs.godotsharp_variant_new_object(out godot_variant ret, from);
            return ret;
        }

        /// <summary>
        /// Creates a native Variant holding <paramref name="from"/>, or a Nil Variant if it is <see langword="null"/>. The caller owns the returned native value and must dispose it.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static godot_variant CreateFromGodotObject(GodotObject? from)
            => from != null ? CreateFromGodotObjectPtr(GodotObject.GetPtr(from)) : default;

        // We avoid the internal call if the stored type is the same we want.

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to Bool: the stored value if it is a Bool, otherwise the result of Godot's Variant conversion.
        /// </summary>
        public static bool ConvertToBool(in godot_variant variant)
            => variant.Type == Variant.Type.Bool ?
                variant.Bool.ToBool() :
                NativeFuncs.godotsharp_variant_as_bool(variant).ToBool();

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to <c>char</c>: its integer value (through Godot's Variant conversion if it is not an Int), truncated to <c>char</c>.
        /// </summary>
        public static char ConvertToChar(in godot_variant variant)
            => (char)(variant.Type == Variant.Type.Int ?
                variant.Int :
                NativeFuncs.godotsharp_variant_as_int(variant));

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to <c>sbyte</c>: its integer value (through Godot's Variant conversion if it is not an Int), truncated to <c>sbyte</c>.
        /// </summary>
        public static sbyte ConvertToInt8(in godot_variant variant)
            => (sbyte)(variant.Type == Variant.Type.Int ?
                variant.Int :
                NativeFuncs.godotsharp_variant_as_int(variant));

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to <c>short</c>: its integer value (through Godot's Variant conversion if it is not an Int), truncated to <c>short</c>.
        /// </summary>
        public static short ConvertToInt16(in godot_variant variant)
            => (short)(variant.Type == Variant.Type.Int ?
                variant.Int :
                NativeFuncs.godotsharp_variant_as_int(variant));

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to <c>int</c>: its integer value (through Godot's Variant conversion if it is not an Int), truncated to <c>int</c>.
        /// </summary>
        public static int ConvertToInt32(in godot_variant variant)
            => (int)(variant.Type == Variant.Type.Int ?
                variant.Int :
                NativeFuncs.godotsharp_variant_as_int(variant));

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to <c>long</c>: its integer value, through Godot's Variant conversion if it is not an Int.
        /// </summary>
        public static long ConvertToInt64(in godot_variant variant)
            => variant.Type == Variant.Type.Int ? variant.Int : NativeFuncs.godotsharp_variant_as_int(variant);

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to <c>byte</c>: its integer value (through Godot's Variant conversion if it is not an Int), truncated to <c>byte</c>.
        /// </summary>
        public static byte ConvertToUInt8(in godot_variant variant)
            => (byte)(variant.Type == Variant.Type.Int ?
                variant.Int :
                NativeFuncs.godotsharp_variant_as_int(variant));

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to <c>ushort</c>: its integer value (through Godot's Variant conversion if it is not an Int), truncated to <c>ushort</c>.
        /// </summary>
        public static ushort ConvertToUInt16(in godot_variant variant)
            => (ushort)(variant.Type == Variant.Type.Int ?
                variant.Int :
                NativeFuncs.godotsharp_variant_as_int(variant));

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to <c>uint</c>: its integer value (through Godot's Variant conversion if it is not an Int), truncated to <c>uint</c>.
        /// </summary>
        public static uint ConvertToUInt32(in godot_variant variant)
            => (uint)(variant.Type == Variant.Type.Int ?
                variant.Int :
                NativeFuncs.godotsharp_variant_as_int(variant));

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to <c>ulong</c>: its integer value (through Godot's Variant conversion if it is not an Int), reinterpreted as unsigned, so a negative value wraps around.
        /// </summary>
        public static ulong ConvertToUInt64(in godot_variant variant)
            => (ulong)(variant.Type == Variant.Type.Int ?
                variant.Int :
                NativeFuncs.godotsharp_variant_as_int(variant));

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to <c>float</c>: its floating-point value (through Godot's Variant conversion if it is not a Float).
        /// </summary>
        public static float ConvertToFloat32(in godot_variant variant)
            => (float)(variant.Type == Variant.Type.Float ?
                variant.Float :
                NativeFuncs.godotsharp_variant_as_float(variant));

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to <c>double</c>: its floating-point value (through Godot's Variant conversion if it is not a Float).
        /// </summary>
        public static double ConvertToFloat64(in godot_variant variant)
            => variant.Type == Variant.Type.Float ?
                variant.Float :
                NativeFuncs.godotsharp_variant_as_float(variant);

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to Vector2: the stored value if it is a Vector2, otherwise the result of Godot's Variant conversion.
        /// </summary>
        public static Vector2 ConvertToVector2(in godot_variant variant)
            => variant.Type == Variant.Type.Vector2 ?
                variant.Vector2 :
                NativeFuncs.godotsharp_variant_as_vector2(variant);

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to Vector2I: the stored value if it is a Vector2I, otherwise the result of Godot's Variant conversion.
        /// </summary>
        public static Vector2I ConvertToVector2I(in godot_variant variant)
            => variant.Type == Variant.Type.Vector2I ?
                variant.Vector2I :
                NativeFuncs.godotsharp_variant_as_vector2i(variant);

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to Rect2: the stored value if it is a Rect2, otherwise the result of Godot's Variant conversion.
        /// </summary>
        public static Rect2 ConvertToRect2(in godot_variant variant)
            => variant.Type == Variant.Type.Rect2 ?
                variant.Rect2 :
                NativeFuncs.godotsharp_variant_as_rect2(variant);

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to Rect2I: the stored value if it is a Rect2I, otherwise the result of Godot's Variant conversion.
        /// </summary>
        public static Rect2I ConvertToRect2I(in godot_variant variant)
            => variant.Type == Variant.Type.Rect2I ?
                variant.Rect2I :
                NativeFuncs.godotsharp_variant_as_rect2i(variant);

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to Transform2D: the stored value if it is a Transform2D, otherwise the result of Godot's Variant conversion.
        /// </summary>
        public static unsafe Transform2D ConvertToTransform2D(in godot_variant variant)
            => variant.Type == Variant.Type.Transform2D ?
                *variant.Transform2D :
                NativeFuncs.godotsharp_variant_as_transform2d(variant);

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to Vector3: the stored value if it is a Vector3, otherwise the result of Godot's Variant conversion.
        /// </summary>
        public static Vector3 ConvertToVector3(in godot_variant variant)
            => variant.Type == Variant.Type.Vector3 ?
                variant.Vector3 :
                NativeFuncs.godotsharp_variant_as_vector3(variant);

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to Vector3I: the stored value if it is a Vector3I, otherwise the result of Godot's Variant conversion.
        /// </summary>
        public static Vector3I ConvertToVector3I(in godot_variant variant)
            => variant.Type == Variant.Type.Vector3I ?
                variant.Vector3I :
                NativeFuncs.godotsharp_variant_as_vector3i(variant);

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to Vector4: the stored value if it is a Vector4, otherwise the result of Godot's Variant conversion.
        /// </summary>
        public static unsafe Vector4 ConvertToVector4(in godot_variant variant)
            => variant.Type == Variant.Type.Vector4 ?
                variant.Vector4 :
                NativeFuncs.godotsharp_variant_as_vector4(variant);

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to Vector4I: the stored value if it is a Vector4I, otherwise the result of Godot's Variant conversion.
        /// </summary>
        public static unsafe Vector4I ConvertToVector4I(in godot_variant variant)
            => variant.Type == Variant.Type.Vector4I ?
                variant.Vector4I :
                NativeFuncs.godotsharp_variant_as_vector4i(variant);

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to Basis: the stored value if it is a Basis, otherwise the result of Godot's Variant conversion.
        /// </summary>
        public static unsafe Basis ConvertToBasis(in godot_variant variant)
            => variant.Type == Variant.Type.Basis ?
                *variant.Basis :
                NativeFuncs.godotsharp_variant_as_basis(variant);

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to Quaternion: the stored value if it is a Quaternion, otherwise the result of Godot's Variant conversion.
        /// </summary>
        public static Quaternion ConvertToQuaternion(in godot_variant variant)
            => variant.Type == Variant.Type.Quaternion ?
                variant.Quaternion :
                NativeFuncs.godotsharp_variant_as_quaternion(variant);

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to Transform3D: the stored value if it is a Transform3D, otherwise the result of Godot's Variant conversion.
        /// </summary>
        public static unsafe Transform3D ConvertToTransform3D(in godot_variant variant)
            => variant.Type == Variant.Type.Transform3D ?
                *variant.Transform3D :
                NativeFuncs.godotsharp_variant_as_transform3d(variant);

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to Projection: the stored value if it is a Projection, otherwise the result of Godot's Variant conversion.
        /// </summary>
        public static unsafe Projection ConvertToProjection(in godot_variant variant)
            => variant.Type == Variant.Type.Projection ?
                *variant.Projection :
                NativeFuncs.godotsharp_variant_as_projection(variant);

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to Aabb: the stored value if it is a Aabb, otherwise the result of Godot's Variant conversion.
        /// </summary>
        public static unsafe Aabb ConvertToAabb(in godot_variant variant)
            => variant.Type == Variant.Type.Aabb ?
                *variant.Aabb :
                NativeFuncs.godotsharp_variant_as_aabb(variant);

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to Color: the stored value if it is a Color, otherwise the result of Godot's Variant conversion.
        /// </summary>
        public static Color ConvertToColor(in godot_variant variant)
            => variant.Type == Variant.Type.Color ?
                variant.Color :
                NativeFuncs.godotsharp_variant_as_color(variant);

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to Plane: the stored value if it is a Plane, otherwise the result of Godot's Variant conversion.
        /// </summary>
        public static Plane ConvertToPlane(in godot_variant variant)
            => variant.Type == Variant.Type.Plane ?
                variant.Plane :
                NativeFuncs.godotsharp_variant_as_plane(variant);

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to Rid: the stored value if it is a Rid, otherwise the result of Godot's Variant conversion.
        /// </summary>
        public static Rid ConvertToRid(in godot_variant variant)
            => variant.Type == Variant.Type.Rid ?
                variant.Rid :
                NativeFuncs.godotsharp_variant_as_rid(variant);

        /// <summary>
        /// Returns the native pointer of the object in the native Variant <paramref name="variant"/>, or <see cref="IntPtr.Zero"/> if it holds no live object.
        /// </summary>
        public static IntPtr ConvertToGodotObjectPtr(in godot_variant variant)
        {
            if (variant.Type != Variant.Type.Object || variant.ObjectId == 0)
            {
                return IntPtr.Zero;
            }

            return NativeFuncs.godotsharp_instance_from_id(variant.ObjectId);
        }

        /// <summary>
        /// Returns the managed <see cref="GodotObject"/> for the object in the native Variant <paramref name="variant"/>, or <see langword="null"/> if it holds no live object.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static GodotObject ConvertToGodotObject(in godot_variant variant)
            => InteropUtils.UnmanagedGetManaged(ConvertToGodotObjectPtr(variant));

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to a .NET string: a Nil Variant gives an empty string, a String gives its text, any other type its text form.
        /// </summary>
        public static string ConvertToString(in godot_variant variant)
        {
            switch (variant.Type)
            {
                case Variant.Type.Nil:
                    return ""; // Otherwise, Variant -> String would return the string "Null"
                case Variant.Type.String:
                {
                    // We avoid the internal call if the stored type is the same we want.
                    return Marshaling.ConvertStringToManaged(variant.String);
                }
                default:
                {
                    using godot_string godotString = NativeFuncs.godotsharp_variant_as_string(variant);
                    return Marshaling.ConvertStringToManaged(godotString);
                }
            }
        }

        /// <summary>
        /// Returns a native StringName from the native Variant <paramref name="variant"/>: a copy of the stored value if it is one, otherwise the result of Godot's Variant conversion. The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_string_name ConvertToNativeStringName(scoped in godot_variant variant)
            => variant.Type == Variant.Type.StringName ?
                NativeFuncs.godotsharp_string_name_new_copy(variant.StringName) :
                NativeFuncs.godotsharp_variant_as_string_name(variant);

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to StringName: the stored value if it is a StringName, otherwise the result of Godot's Variant conversion.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static StringName ConvertToStringName(in godot_variant variant)
            => StringName.CreateTakingOwnershipOfDisposableValue(ConvertToNativeStringName(variant));

        /// <summary>
        /// Returns a native NodePath from the native Variant <paramref name="variant"/>: a copy of the stored value if it is one, otherwise the result of Godot's Variant conversion. The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_node_path ConvertToNativeNodePath(scoped in godot_variant variant)
            => variant.Type == Variant.Type.NodePath ?
                NativeFuncs.godotsharp_node_path_new_copy(variant.NodePath) :
                NativeFuncs.godotsharp_variant_as_node_path(variant);

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to NodePath: the stored value if it is a NodePath, otherwise the result of Godot's Variant conversion.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static NodePath ConvertToNodePath(in godot_variant variant)
            => NodePath.CreateTakingOwnershipOfDisposableValue(ConvertToNativeNodePath(variant));

        /// <summary>
        /// Returns a native Callable from the native Variant <paramref name="variant"/>: a copy of the stored value if it is one, otherwise the result of Godot's Variant conversion. The caller owns the returned native value and must dispose it.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static godot_callable ConvertToNativeCallable(scoped in godot_variant variant)
            => NativeFuncs.godotsharp_variant_as_callable(variant);

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to Callable: the stored value if it is a Callable, otherwise the result of Godot's Variant conversion.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static Callable ConvertToCallable(in godot_variant variant)
        {
            using var callable = ConvertToNativeCallable(variant);
            return Marshaling.ConvertCallableToManaged(callable);
        }

        /// <summary>
        /// Returns a native Signal from the native Variant <paramref name="variant"/>: a copy of the stored value if it is one, otherwise the result of Godot's Variant conversion. The caller owns the returned native value and must dispose it.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static godot_signal ConvertToNativeSignal(scoped in godot_variant variant)
            => NativeFuncs.godotsharp_variant_as_signal(variant);

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to Signal: the stored value if it is a Signal, otherwise the result of Godot's Variant conversion.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static Signal ConvertToSignal(in godot_variant variant)
        {
            using var signal = ConvertToNativeSignal(variant);
            return Marshaling.ConvertSignalToManaged(signal);
        }

        /// <summary>
        /// Returns a native Array from the native Variant <paramref name="variant"/>: a new reference to the same array if it holds one, otherwise the result of Godot's Variant conversion (a packed array gives a new array with its elements, any other value a new empty array). The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_array ConvertToNativeArray(scoped in godot_variant variant)
            => variant.Type == Variant.Type.Array ?
                NativeFuncs.godotsharp_array_new_copy(variant.Array) :
                NativeFuncs.godotsharp_variant_as_array(variant);

        /// <summary>
        /// Returns a managed Godot array that refers to the array in the native Variant <paramref name="variant"/>. A packed array gives a new array with its elements; any other value that is not an array gives a new empty array.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static Collections.Array ConvertToArray(in godot_variant variant)
            => Collections.Array.CreateTakingOwnershipOfDisposableValue(ConvertToNativeArray(variant));

        /// <summary>
        /// Returns a managed Godot array that refers to the array in the native Variant <paramref name="variant"/>. A packed array gives a new array with its elements; any other value that is not an array gives a new empty array.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static Array<T> ConvertToArray<[MustBeVariant] T>(in godot_variant variant)
            => Array<T>.CreateTakingOwnershipOfDisposableValue(ConvertToNativeArray(variant));

        /// <summary>
        /// Returns a native Dictionary from the native Variant <paramref name="variant"/>: a new reference to the same dictionary if it holds one, otherwise a new empty dictionary. The caller owns the returned native value and must dispose it.
        /// </summary>
        public static godot_dictionary ConvertToNativeDictionary(scoped in godot_variant variant)
            => variant.Type == Variant.Type.Dictionary ?
                NativeFuncs.godotsharp_dictionary_new_copy(variant.Dictionary) :
                NativeFuncs.godotsharp_variant_as_dictionary(variant);

        /// <summary>
        /// Returns a managed Godot dictionary that refers to the dictionary in the native Variant <paramref name="variant"/>, or a new empty one if it holds none.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static Dictionary ConvertToDictionary(in godot_variant variant)
            => Dictionary.CreateTakingOwnershipOfDisposableValue(ConvertToNativeDictionary(variant));

        /// <summary>
        /// Returns a managed typed Godot dictionary that refers to the dictionary in the native Variant
        /// <paramref name="variant"/>, or a new empty one if it holds none.
        /// </summary>
        /// <typeparam name="TKey">The type of the keys.</typeparam>
        /// <typeparam name="TValue">The type of the values.</typeparam>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static Dictionary<TKey, TValue> ConvertToDictionary<[MustBeVariant] TKey, [MustBeVariant] TValue>(in godot_variant variant)
            => Dictionary<TKey, TValue>.CreateTakingOwnershipOfDisposableValue(ConvertToNativeDictionary(variant));

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to a PackedByteArray by Godot's Variant rules and returns a new .NET array with a copy of its elements.
        /// </summary>
        public static byte[] ConvertAsPackedByteArrayToSystemArray(in godot_variant variant)
        {
            using var packedArray = NativeFuncs.godotsharp_variant_as_packed_byte_array(variant);
            return Marshaling.ConvertNativePackedByteArrayToSystemArray(packedArray);
        }

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to a PackedInt32Array by Godot's Variant rules and returns a new .NET array with a copy of its elements.
        /// </summary>
        public static int[] ConvertAsPackedInt32ArrayToSystemArray(in godot_variant variant)
        {
            using var packedArray = NativeFuncs.godotsharp_variant_as_packed_int32_array(variant);
            return Marshaling.ConvertNativePackedInt32ArrayToSystemArray(packedArray);
        }

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to a PackedInt64Array by Godot's Variant rules and returns a new .NET array with a copy of its elements.
        /// </summary>
        public static long[] ConvertAsPackedInt64ArrayToSystemArray(in godot_variant variant)
        {
            using var packedArray = NativeFuncs.godotsharp_variant_as_packed_int64_array(variant);
            return Marshaling.ConvertNativePackedInt64ArrayToSystemArray(packedArray);
        }

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to a PackedFloat32Array by Godot's Variant rules and returns a new .NET array with a copy of its elements.
        /// </summary>
        public static float[] ConvertAsPackedFloat32ArrayToSystemArray(in godot_variant variant)
        {
            using var packedArray = NativeFuncs.godotsharp_variant_as_packed_float32_array(variant);
            return Marshaling.ConvertNativePackedFloat32ArrayToSystemArray(packedArray);
        }

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to a PackedFloat64Array by Godot's Variant rules and returns a new .NET array with a copy of its elements.
        /// </summary>
        public static double[] ConvertAsPackedFloat64ArrayToSystemArray(in godot_variant variant)
        {
            using var packedArray = NativeFuncs.godotsharp_variant_as_packed_float64_array(variant);
            return Marshaling.ConvertNativePackedFloat64ArrayToSystemArray(packedArray);
        }

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to a PackedStringArray by Godot's Variant rules and returns a new .NET array with a copy of its elements.
        /// </summary>
        public static string[] ConvertAsPackedStringArrayToSystemArray(in godot_variant variant)
        {
            using var packedArray = NativeFuncs.godotsharp_variant_as_packed_string_array(variant);
            return Marshaling.ConvertNativePackedStringArrayToSystemArray(packedArray);
        }

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to a PackedVector2Array by Godot's Variant rules and returns a new .NET array with a copy of its elements.
        /// </summary>
        public static Vector2[] ConvertAsPackedVector2ArrayToSystemArray(in godot_variant variant)
        {
            using var packedArray = NativeFuncs.godotsharp_variant_as_packed_vector2_array(variant);
            return Marshaling.ConvertNativePackedVector2ArrayToSystemArray(packedArray);
        }

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to a PackedVector3Array by Godot's Variant rules and returns a new .NET array with a copy of its elements.
        /// </summary>
        public static Vector3[] ConvertAsPackedVector3ArrayToSystemArray(in godot_variant variant)
        {
            using var packedArray = NativeFuncs.godotsharp_variant_as_packed_vector3_array(variant);
            return Marshaling.ConvertNativePackedVector3ArrayToSystemArray(packedArray);
        }

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to a PackedVector4Array by Godot's Variant rules and returns a new .NET array with a copy of its elements.
        /// </summary>
        public static Vector4[] ConvertAsPackedVector4ArrayToSystemArray(in godot_variant variant)
        {
            using var packedArray = NativeFuncs.godotsharp_variant_as_packed_vector4_array(variant);
            return Marshaling.ConvertNativePackedVector4ArrayToSystemArray(packedArray);
        }

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to a PackedColorArray by Godot's Variant rules and returns a new .NET array with a copy of its elements.
        /// </summary>
        public static Color[] ConvertAsPackedColorArrayToSystemArray(in godot_variant variant)
        {
            using var packedArray = NativeFuncs.godotsharp_variant_as_packed_color_array(variant);
            return Marshaling.ConvertNativePackedColorArrayToSystemArray(packedArray);
        }

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to a Godot Array and returns a new .NET array with its elements as StringName.
        /// </summary>
        public static StringName[] ConvertToSystemArrayOfStringName(in godot_variant variant)
        {
            using var godotArray = NativeFuncs.godotsharp_variant_as_array(variant);
            return Marshaling.ConvertNativeGodotArrayToSystemArrayOfStringName(godotArray);
        }

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to a Godot Array and returns a new .NET array with its elements as NodePath.
        /// </summary>
        public static NodePath[] ConvertToSystemArrayOfNodePath(in godot_variant variant)
        {
            using var godotArray = NativeFuncs.godotsharp_variant_as_array(variant);
            return Marshaling.ConvertNativeGodotArrayToSystemArrayOfNodePath(godotArray);
        }

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to a Godot Array and returns a new .NET array with its elements as Rid.
        /// </summary>
        public static Rid[] ConvertToSystemArrayOfRid(in godot_variant variant)
        {
            using var godotArray = NativeFuncs.godotsharp_variant_as_array(variant);
            return Marshaling.ConvertNativeGodotArrayToSystemArrayOfRid(godotArray);
        }

        /// <summary>
        /// Converts the native Variant <paramref name="variant"/> to a Godot Array and returns a new .NET array with its elements as GodotObject.
        /// </summary>
        public static T[] ConvertToSystemArrayOfGodotObject<T>(in godot_variant variant)
            where T : GodotObject
        {
            using var godotArray = NativeFuncs.godotsharp_variant_as_array(variant);
            return Marshaling.ConvertNativeGodotArrayToSystemArrayOfGodotObjectType<T>(godotArray);
        }
    }
}
