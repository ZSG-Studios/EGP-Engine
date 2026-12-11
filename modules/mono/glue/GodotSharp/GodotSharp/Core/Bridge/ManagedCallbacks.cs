using System;
using System.Runtime.InteropServices;
using Godot.NativeInterop;

namespace Godot.Bridge
{
    /// <summary>
    /// The table of managed functions the engine calls into (for script instances, signals, delegates and
    /// debugging). <see cref="Create()"/> fills it; its layout must match <c>ManagedCallbacks</c> in
    /// <c>modules/mono/mono_gd/gd_mono_cache.h</c>.
    /// </summary>
    [StructLayout(LayoutKind.Sequential)]
    public unsafe struct ManagedCallbacks
    {
        // @formatter:off
        /// <summary>Points to <c>SignalAwaiter.SignalCallback</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, godot_variant**, int, godot_bool*, void> SignalAwaiter_SignalCallback;
        /// <summary>Points to <c>DelegateUtils.InvokeWithVariantArgs</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, void*, godot_variant**, int, godot_variant*, void> DelegateUtils_InvokeWithVariantArgs;
        /// <summary>Points to <c>DelegateUtils.DelegateEquals</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, IntPtr, godot_bool> DelegateUtils_DelegateEquals;
        /// <summary>Points to <c>DelegateUtils.DelegateHash</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, int> DelegateUtils_DelegateHash;
        /// <summary>Points to <c>DelegateUtils.GetArgumentCount</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, godot_bool*, int> DelegateUtils_GetArgumentCount;
        /// <summary>Points to <c>DelegateUtils.TrySerializeDelegateWithGCHandle</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, godot_array*, godot_bool> DelegateUtils_TrySerializeDelegateWithGCHandle;
        /// <summary>Points to <c>DelegateUtils.TryDeserializeDelegateWithGCHandle</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<godot_array*, IntPtr*, godot_bool> DelegateUtils_TryDeserializeDelegateWithGCHandle;
        /// <summary>Points to <c>ScriptManagerBridge.FrameCallback</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<void> ScriptManagerBridge_FrameCallback;
        /// <summary>Points to <c>ScriptManagerBridge.CreateManagedForGodotObjectBinding</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<godot_string_name*, IntPtr, IntPtr> ScriptManagerBridge_CreateManagedForGodotObjectBinding;
        /// <summary>Points to <c>ScriptManagerBridge.CreateManagedForGodotObjectScriptInstance</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, IntPtr, godot_variant**, int, godot_bool> ScriptManagerBridge_CreateManagedForGodotObjectScriptInstance;
        /// <summary>Points to <c>ScriptManagerBridge.GetScriptNativeName</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, godot_string_name*, void> ScriptManagerBridge_GetScriptNativeName;
        /// <summary>Points to <c>ScriptManagerBridge.GetGlobalClassName</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<godot_string*, godot_string*, godot_string*, godot_bool*, godot_bool*, godot_string*, void> ScriptManagerBridge_GetGlobalClassName;
        /// <summary>Points to <c>ScriptManagerBridge.SetGodotObjectPtr</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, IntPtr, void> ScriptManagerBridge_SetGodotObjectPtr;
        /// <summary>Points to <c>ScriptManagerBridge.RaiseEventSignal</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, godot_string_name*, godot_variant**, int, godot_bool*, void> ScriptManagerBridge_RaiseEventSignal;
        /// <summary>Points to <c>ScriptManagerBridge.RaiseEventSignalViaTrampoline</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<RaiseSignalTrampolineDelegate, IntPtr, godot_variant**, int, godot_variant_call_error*, godot_bool*, void> ScriptManagerBridge_RaiseEventSignalViaTrampoline;
        /// <summary>Points to <c>ScriptManagerBridge.ScriptIsOrInherits</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, IntPtr, godot_bool> ScriptManagerBridge_ScriptIsOrInherits;
        /// <summary>Points to <c>ScriptManagerBridge.AddScriptBridge</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, godot_string*, godot_bool> ScriptManagerBridge_AddScriptBridge;
        /// <summary>Points to <c>ScriptManagerBridge.GetOrCreateScriptBridgeForPath</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<godot_string*, godot_ref*, void> ScriptManagerBridge_GetOrCreateScriptBridgeForPath;
        /// <summary>Points to <c>ScriptManagerBridge.RemoveScriptBridge</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, void> ScriptManagerBridge_RemoveScriptBridge;
        /// <summary>Points to <c>ScriptManagerBridge.TryReloadRegisteredScriptWithClass</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, godot_bool> ScriptManagerBridge_TryReloadRegisteredScriptWithClass;
        /// <summary>Points to <c>ScriptManagerBridge.UpdateScriptTrampolines</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, godot_bool*,
            delegate* unmanaged<IntPtr, godot_string_name*, int, void*, godot_bool, void>,
            delegate* unmanaged<IntPtr, godot_string_name*, void*, void*, void>,
            delegate* unmanaged<IntPtr, godot_string_name*, int, void*, void>,
            void> ScriptManagerBridge_UpdateScriptTrampolines;
        /// <summary>Points to <c>ScriptManagerBridge.UpdateScriptClassInfo</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, godot_csharp_type_info*, godot_array*, godot_dictionary*, godot_ref*, void> ScriptManagerBridge_UpdateScriptClassInfo;
        /// <summary>Points to <c>ScriptManagerBridge.SwapGCHandleForType</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, IntPtr*, godot_bool, godot_bool> ScriptManagerBridge_SwapGCHandleForType;
        /// <summary>Points to <c>ScriptManagerBridge.GetPropertyInfoList</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, delegate* unmanaged<IntPtr, godot_string*, void*, int, void>, void> ScriptManagerBridge_GetPropertyInfoList;
        /// <summary>Points to <c>ScriptManagerBridge.GetPropertyDefaultValues</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, delegate* unmanaged<IntPtr, void*, int, void>, void> ScriptManagerBridge_GetPropertyDefaultValues;
        /// <summary>Points to <c>ScriptManagerBridge.CallStatic</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, godot_string_name*, godot_variant**, int, godot_variant_call_error*, godot_variant*, godot_bool> ScriptManagerBridge_CallStatic;
        /// <summary>Points to <c>ScriptManagerBridge.CallStaticWithTrampoline</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<MethodTrampolineDelegate, godot_variant**, int, godot_variant_call_error*, godot_variant*, godot_bool> ScriptManagerBridge_CallStaticWithTrampoline;
        /// <summary>Points to <c>CSharpInstanceBridge.Call</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, godot_string_name*, godot_variant**, int, godot_variant_call_error*, godot_variant*, godot_bool> CSharpInstanceBridge_Call;
        /// <summary>Points to <c>CSharpInstanceBridge.Set</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, godot_string_name*, godot_variant*, godot_bool> CSharpInstanceBridge_Set;
        /// <summary>Points to <c>CSharpInstanceBridge.Get</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, godot_string_name*, godot_variant*, godot_bool> CSharpInstanceBridge_Get;
        /// <summary>Points to <c>CSharpInstanceBridge.CallViaTrampoline</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<MethodTrampolineDelegate, IntPtr, godot_variant**, int, godot_variant_call_error*, godot_variant*, godot_bool> CSharpInstanceBridge_CallViaTrampoline;
        /// <summary>Points to <c>CSharpInstanceBridge.SetViaTrampoline</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<PropertySetterTrampolineDelegate, IntPtr, godot_variant*, godot_bool> CSharpInstanceBridge_SetViaTrampoline;
        /// <summary>Points to <c>CSharpInstanceBridge.GetViaTrampoline</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<PropertyGetterTrampolineDelegate, IntPtr, godot_variant*, godot_bool> CSharpInstanceBridge_GetViaTrampoline;
        /// <summary>Points to <c>CSharpInstanceBridge.CallDispose</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, godot_bool, void> CSharpInstanceBridge_CallDispose;
        /// <summary>Points to <c>CSharpInstanceBridge.CallToString</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, godot_string*, godot_bool*, void> CSharpInstanceBridge_CallToString;
        /// <summary>Points to <c>CSharpInstanceBridge.HasMethodUnknownParams</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, godot_string_name*, godot_bool> CSharpInstanceBridge_HasMethodUnknownParams;
        /// <summary>Points to <c>CSharpInstanceBridge.SerializeState</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, godot_dictionary*, godot_dictionary*, void> CSharpInstanceBridge_SerializeState;
        /// <summary>Points to <c>CSharpInstanceBridge.DeserializeState</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, godot_dictionary*, godot_dictionary*, void> CSharpInstanceBridge_DeserializeState;
        /// <summary>Points to <c>GCHandleBridge.FreeGCHandle</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, void> GCHandleBridge_FreeGCHandle;
        /// <summary>Points to <c>GCHandleBridge.GCHandleIsTargetCollectible</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<IntPtr, godot_bool> GCHandleBridge_GCHandleIsTargetCollectible;
        /// <summary>Points to <c>DebuggingUtils.GetCurrentStackInfo</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<void*, void> DebuggingUtils_GetCurrentStackInfo;
        /// <summary>Points to <c>DisposablesTracker.OnGodotShuttingDown</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<void> DisposablesTracker_OnGodotShuttingDown;
        /// <summary>Points to <c>GD.OnCoreApiAssemblyLoaded</c>; the engine calls it through this table.</summary>
        public delegate* unmanaged<godot_bool, void> GD_OnCoreApiAssemblyLoaded;
        // @formatter:on

        /// <summary>
        /// Returns a table that points to the managed functions.
        /// </summary>
        public static ManagedCallbacks Create()
        {
            return new()
            {
                // @formatter:off
                SignalAwaiter_SignalCallback = &SignalAwaiter.SignalCallback,
                DelegateUtils_InvokeWithVariantArgs = &DelegateUtils.InvokeWithVariantArgs,
                DelegateUtils_DelegateEquals = &DelegateUtils.DelegateEquals,
                DelegateUtils_DelegateHash = &DelegateUtils.DelegateHash,
                DelegateUtils_GetArgumentCount = &DelegateUtils.GetArgumentCount,
                DelegateUtils_TrySerializeDelegateWithGCHandle = &DelegateUtils.TrySerializeDelegateWithGCHandle,
                DelegateUtils_TryDeserializeDelegateWithGCHandle = &DelegateUtils.TryDeserializeDelegateWithGCHandle,
                ScriptManagerBridge_FrameCallback = &ScriptManagerBridge.FrameCallback,
                ScriptManagerBridge_CreateManagedForGodotObjectBinding = &ScriptManagerBridge.CreateManagedForGodotObjectBinding,
                ScriptManagerBridge_CreateManagedForGodotObjectScriptInstance = &ScriptManagerBridge.CreateManagedForGodotObjectScriptInstance,
                ScriptManagerBridge_GetScriptNativeName = &ScriptManagerBridge.GetScriptNativeName,
                ScriptManagerBridge_GetGlobalClassName = &ScriptManagerBridge.GetGlobalClassName,
                ScriptManagerBridge_SetGodotObjectPtr = &ScriptManagerBridge.SetGodotObjectPtr,
                ScriptManagerBridge_RaiseEventSignal = &ScriptManagerBridge.RaiseEventSignal,
                ScriptManagerBridge_RaiseEventSignalViaTrampoline = &ScriptManagerBridge.RaiseEventSignalViaTrampoline,
                ScriptManagerBridge_ScriptIsOrInherits = &ScriptManagerBridge.ScriptIsOrInherits,
                ScriptManagerBridge_AddScriptBridge = &ScriptManagerBridge.AddScriptBridge,
                ScriptManagerBridge_GetOrCreateScriptBridgeForPath = &ScriptManagerBridge.GetOrCreateScriptBridgeForPath,
                ScriptManagerBridge_RemoveScriptBridge = &ScriptManagerBridge.RemoveScriptBridge,
                ScriptManagerBridge_TryReloadRegisteredScriptWithClass = &ScriptManagerBridge.TryReloadRegisteredScriptWithClass,
                ScriptManagerBridge_UpdateScriptTrampolines = &ScriptManagerBridge.UpdateScriptTrampolines,
                ScriptManagerBridge_UpdateScriptClassInfo = &ScriptManagerBridge.UpdateScriptClassInfo,
                ScriptManagerBridge_SwapGCHandleForType = &ScriptManagerBridge.SwapGCHandleForType,
                ScriptManagerBridge_GetPropertyInfoList = &ScriptManagerBridge.GetPropertyInfoList,
                ScriptManagerBridge_GetPropertyDefaultValues = &ScriptManagerBridge.GetPropertyDefaultValues,
                ScriptManagerBridge_CallStatic = &ScriptManagerBridge.CallStatic,
                ScriptManagerBridge_CallStaticWithTrampoline = &ScriptManagerBridge.CallStaticWithTrampoline,
                CSharpInstanceBridge_Call = &CSharpInstanceBridge.Call,
                CSharpInstanceBridge_Set = &CSharpInstanceBridge.Set,
                CSharpInstanceBridge_Get = &CSharpInstanceBridge.Get,
                CSharpInstanceBridge_CallViaTrampoline = &CSharpInstanceBridge.CallViaTrampoline,
                CSharpInstanceBridge_SetViaTrampoline = &CSharpInstanceBridge.SetViaTrampoline,
                CSharpInstanceBridge_GetViaTrampoline = &CSharpInstanceBridge.GetViaTrampoline,
                CSharpInstanceBridge_CallDispose = &CSharpInstanceBridge.CallDispose,
                CSharpInstanceBridge_CallToString = &CSharpInstanceBridge.CallToString,
                CSharpInstanceBridge_HasMethodUnknownParams = &CSharpInstanceBridge.HasMethodUnknownParams,
                CSharpInstanceBridge_SerializeState = &CSharpInstanceBridge.SerializeState,
                CSharpInstanceBridge_DeserializeState = &CSharpInstanceBridge.DeserializeState,
                GCHandleBridge_FreeGCHandle = &GCHandleBridge.FreeGCHandle,
                GCHandleBridge_GCHandleIsTargetCollectible = &GCHandleBridge.GCHandleIsTargetCollectible,
                DebuggingUtils_GetCurrentStackInfo = &DebuggingUtils.GetCurrentStackInfo,
                DisposablesTracker_OnGodotShuttingDown = &DisposablesTracker.OnGodotShuttingDown,
                GD_OnCoreApiAssemblyLoaded = &GD.OnCoreApiAssemblyLoaded,
                // @formatter:on
            };
        }

        /// <summary>
        /// Writes a table that points to the managed functions to the memory at <paramref name="outManagedCallbacks"/>,
        /// which must be large enough for a <see cref="ManagedCallbacks"/>.
        /// </summary>
        public static void Create(IntPtr outManagedCallbacks)
            => *(ManagedCallbacks*)outManagedCallbacks = Create();
    }
}
