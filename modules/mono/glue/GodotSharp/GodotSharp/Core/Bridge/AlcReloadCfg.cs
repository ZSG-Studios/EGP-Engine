namespace Godot.Bridge;

/// <summary>
/// Configures whether script assemblies are loaded in a collectible context so they can be reloaded.
/// </summary>
public static class AlcReloadCfg
{
    private static bool _configured;

    /// <summary>
    /// Enables or disables assembly reloading. Only the first call has an effect; GodotPlugins calls it at startup, enabled in the editor.
    /// </summary>
    public static void Configure(bool alcReloadEnabled)
    {
        if (_configured)
            return;

        _configured = true;

        IsAlcReloadingEnabled = alcReloadEnabled;
    }

    internal static bool IsAlcReloadingEnabled;
}
