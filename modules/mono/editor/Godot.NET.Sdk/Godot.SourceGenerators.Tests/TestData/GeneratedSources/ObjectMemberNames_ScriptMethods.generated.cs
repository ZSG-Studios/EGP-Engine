using Godot;
using Godot.NativeInterop;

partial class ObjectMemberNames
{
    /// <summary>
    /// Cached StringNames for the methods contained in this class, for fast lookup.
    /// </summary>
    public new class MethodName : global::Godot.GodotObject.MethodName {
        /// <summary>
        /// Cached name for the 'Equals' method.
        /// </summary>
        public new static readonly global::Godot.StringName @Equals = "Equals";
    }
    /// <summary>
    /// Get the method information for all the methods declared in this class.
    /// This method is used by Godot to register the available methods in the editor.
    /// Do not call this method.
    /// </summary>
    [global::System.ComponentModel.EditorBrowsable(global::System.ComponentModel.EditorBrowsableState.Never)]
    internal static global::System.Collections.Generic.List<global::Godot.Bridge.MethodInfo> GetGodotMethodList()
    {
        var methods = new global::System.Collections.Generic.List<global::Godot.Bridge.MethodInfo>(1);
        methods.Add(new(name: MethodName.@Equals, returnVal: new(type: (global::Godot.Variant.Type)0, name: "", hint: (global::Godot.PropertyHint)0, hintString: "", usage: (global::Godot.PropertyUsageFlags)6, exported: false), flags: (global::Godot.MethodFlags)1, arguments: null, defaultArguments: null));
        return methods;
    }
    protected internal static partial class GodotInternal
    {
        public static void GetGodotMethodTrampolines(global::Godot.Bridge.MethodTrampolineCollector collector)
        {
            static godot_variant trampoline_0_Equals(object godotObject, NativeVariantPtrArgs args, ref godot_variant_call_error callError)
            {
                if (args.Count != 0) {
                    callError = godot_variant_call_error.CreateInvalidArgumentCountError(expected: 0, provided: args.Count);
                    return default;
                }
                ((global::ObjectMemberNames)godotObject).@Equals();
                return default;
            }
            var aux_delegate_0_Equals = trampoline_0_Equals;
            collector.TryAdd(new(MethodName.@Equals, 0), new(aux_delegate_0_Equals.Method.MethodHandle.GetFunctionPointer(), isStatic: false));
        }
    }
}
