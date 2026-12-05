# Windows installer

`godot.iss` builds the Enhanced Godot Project Windows x64 Mono editor installer.
It installs per user without administrator privileges and can optionally add
the editor directory to the user's `PATH`. Its install location and application
identity are separate from the upstream Godot installer.

To use Inno Setup on Linux, use [innoextract](https://constexpr.org/innoextract/)
to extract the Inno Setup installer then run `ISCC.exe` using
[WINE](https://www.winehq.org/).

## Building

- In a disposable checkout, stage the verified matching GUI and console
  executables, `D3D12Core.dll`, `d3d12SDKLayers.dll`, and the complete
  `GodotSharp` runtime and SDK feed beside `godot.iss`. Keep the original
  Windows x64 Mono artifact names. Stage the pinned DirectX Agility SDK
  license as `AgilitySDK-LICENSE.txt`.
- Run the Inno Setup Compiler (part of the Inno Setup suite) on the `godot.iss` file.

The installer uses the approved engine icon and includes the source checkout's
license and upstream copyright notices. Install the .NET 10 SDK and matching
export templates separately.
