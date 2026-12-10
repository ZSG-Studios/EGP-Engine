using System;
using System.Diagnostics.CodeAnalysis;
using System.Runtime.CompilerServices;
using Godot;
using Godot.NativeInterop;
using Godot.SourceGenerators.Internal;
using GodotTools.IdeMessaging.Requests;

namespace GodotTools.Internals
{
    [GenerateUnmanagedCallbacks(typeof(InternalUnmanagedCallbacks))]
    internal static partial class Internal
    {
        public const string CSharpLanguageType = "CSharpScript";
        public const string CSharpLanguageExtension = ".cs";

        public static string FullExportTemplatesDir
        {
            get
            {
                IcallInternalFullExportTemplatesDir(out godot_string dest);
                using (dest)
                    return Marshaling.ConvertStringToManaged(dest);
            }
        }

        public static string SimplifyGodotPath(this string path) => Godot.StringExtensions.SimplifyPath(path);

        public static bool GodotIs32Bits() => IcallInternalGodotIs32Bits();

        public static bool GodotIsRealTDouble() => IcallInternalGodotIsRealTDouble();

        public static void GodotMainIteration() => IcallInternalGodotMainIteration();

        public static bool IsAssembliesReloadingNeeded() => IcallInternalIsAssembliesReloadingNeeded();

        public static void ReloadAssemblies() => IcallInternalReloadAssemblies();

        public static void EditorDebuggerNodeReloadScripts() => IcallInternalEditorDebuggerNodeReloadScripts();

        public static void EditorTranslationParserAddParser(EditorTranslationParserPlugin translationParserPlugin) =>
            IcallEditorTranslationParserAddParser(translationParserPlugin.NativeInstance);

        public static bool ScriptEditorEdit(Resource resource, int line, int col, bool grabFocus = true) =>
            IcallInternalScriptEditorEdit(resource.NativeInstance, line, col, grabFocus);

        public static void EditorNodeShowScriptScreen() => IcallInternalEditorNodeShowScriptScreen();

        public static void EditorRunPlay() => IcallInternalEditorRunPlay();

        public static void EditorRunStop() => IcallInternalEditorRunStop();

        public static void EditorPluginAddControlToEditorRunBar(Control control) =>
            IcallInternalEditorPluginAddControlToEditorRunBar(control.NativeInstance);

        public static void ScriptEditorDebuggerReloadScripts() =>
            IcallInternalScriptEditorDebuggerReloadScripts();

        public static string[] CodeCompletionRequest(CodeCompletionRequest.CompletionKind kind,
            string scriptFile)
        {
            using godot_string scriptFileIn = Marshaling.ConvertStringToNative(scriptFile);
            IcallInternalCodeCompletionRequest((int)kind, scriptFileIn, out godot_packed_string_array res);
            using (res)
                return Marshaling.ConvertNativePackedStringArrayToSystemArray(res);
        }

        #region Internal

        private static bool _initialized = false;

        // ReSharper disable once ParameterOnlyUsedForPreconditionCheck.Global
        internal static unsafe void Initialize(IntPtr unmanagedCallbacks, int unmanagedCallbacksSize)
        {
            if (_initialized)
                throw new InvalidOperationException("Already initialized.");
            _initialized = true;

            if (unmanagedCallbacksSize != sizeof(InternalUnmanagedCallbacks))
                throw new ArgumentException("Unmanaged callbacks size mismatch.", nameof(unmanagedCallbacksSize));

            _unmanagedCallbacks = Unsafe.AsRef<InternalUnmanagedCallbacks>((void*)unmanagedCallbacks);
        }

        private partial struct InternalUnmanagedCallbacks
        {
        }

        /*
         * IMPORTANT:
         * The order of the methods defined in NativeFuncs must match the order
         * in the array defined at the bottom of 'editor/editor_internal_calls.cpp'.
         */

        public static partial void IcallGodotSharpDirsResMetadataDir(out godot_string dest);

        public static partial void IcallGodotSharpDirsMonoUserDir(out godot_string dest);

        public static partial void IcallGodotSharpDirsBuildLogsDirs(out godot_string dest);

        public static partial void IcallGodotSharpDirsDataEditorToolsDir(out godot_string dest);

        public static partial void IcallGodotSharpDirsCSharpProjectName(out godot_string dest);

        public static partial void IcallEditorProgressCreate(in godot_string task, in godot_string label,
            int amount, bool canCancel);

        public static partial void IcallEditorProgressDispose(in godot_string task);

        public static partial bool IcallEditorProgressStep(in godot_string task, in godot_string state,
            int step,
            bool forceRefresh);

        public static partial void IcallEditorTranslationParserAddParser(IntPtr translationParserPlugin);

        private static partial void IcallInternalFullExportTemplatesDir(out godot_string dest);

        private static partial bool IcallInternalGodotIs32Bits();

        private static partial bool IcallInternalGodotIsRealTDouble();

        private static partial void IcallInternalGodotMainIteration();

        private static partial bool IcallInternalIsAssembliesReloadingNeeded();

        private static partial void IcallInternalReloadAssemblies();

        private static partial void IcallInternalEditorDebuggerNodeReloadScripts();

        private static partial bool IcallInternalScriptEditorEdit(IntPtr resource, int line, int col,
            bool grabFocus);

        private static partial void IcallInternalEditorNodeShowScriptScreen();

        private static partial void IcallInternalEditorRunPlay();

        private static partial void IcallInternalEditorRunStop();

        private static partial void IcallInternalEditorPluginAddControlToEditorRunBar(IntPtr control);

        private static partial void IcallInternalScriptEditorDebuggerReloadScripts();

        private static partial void IcallInternalCodeCompletionRequest(int kind, in godot_string scriptFile,
            out godot_packed_string_array res);

        public static partial float IcallGlobalsEditorScale();

        public static partial void IcallGlobalsGlobalDef(in godot_string setting, in godot_variant defaultValue,
            bool restartIfChanged, out godot_variant result);

        public static partial void IcallGlobalsEditorDef(in godot_string setting, in godot_variant defaultValue,
            bool restartIfChanged, out godot_variant result);

        public static partial void
            IcallGlobalsEditorDefShortcut(in godot_string setting, in godot_string name, Key keycode, godot_bool physical, out godot_variant result);

        public static partial void
            IcallGlobalsEditorGetShortcut(in godot_string setting, out godot_variant result);

        public static partial void
            IcallGlobalsEditorShortcutOverride(in godot_string setting, in godot_string feature, Key keycode, godot_bool physical);

        public static partial void IcallGlobalsTTR(in godot_string text, out godot_string dest);

        public static partial void IcallUtilsOSGetPlatformName(out godot_string dest);

        public static partial bool IcallUtilsOSUnixFileHasExecutableAccess(in godot_string filePath);

        #endregion
    }
}
