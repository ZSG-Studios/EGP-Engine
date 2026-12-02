# Enhanced Godot Project (EGP) Engine

Enhanced Godot Project (EGP) is a desktop fork of Godot 4.8 RC for C# and .NET 10. It keeps Godot’s editor, scene system, Mono integration, and GDExtension API. The retained rendering drivers are Direct3D 12 on Windows, Vulkan on Linux/BSD, and Metal on macOS.

## Engine changes

The fork removes GDScript, OpenGL, Godot’s built-in multiplayer stack and physics implementations, and the Android, iOS, visionOS, and web targets. It keeps the 2D and 3D physics server interfaces so extensions can supply the implementations.

The EGP workspace owns the integration layers under `godot-gdext/`. Box2D and Box3D implement the physics servers. LiteNet provides transport, Friflo ECS owns gameplay state, and the Friflo–LiteNet and BoxLN compatibility modules handle entity replication and physics rollback. LimboAI and Opus are separate addons. C# wrappers and module-specific APIs live with their GDE modules or the workspace’s shared bindings.

## Windows Mono build

Use an x64 Visual Studio developer shell with MSVC, the Windows SDK, Python with SCons, and the .NET 10 SDK. Run the commands from the engine checkout. Install the Direct3D 12 and AccessKit build dependencies before compiling.

```powershell
python -m pip install scons
python misc/scripts/install_d3d12_sdk_windows.py
python misc/scripts/install_accesskit.py
python -m SCons platform=windows target=editor arch=x86_64 module_mono_enabled=yes d3d12=yes accesskit=yes -j8
.\bin\godot.windows.editor.x86_64.mono.console.exe --headless --generate-mono-glue .\modules\mono\glue
python modules/mono/build_scripts/build_assemblies.py --godot-output-dir=./bin --godot-platform=windows
New-Item -ItemType Directory -Force .\bin\GodotNuGetPackages | Out-Null
Copy-Item .\bin\GodotSharp\Tools\nupkgs\*.nupkg .\bin\GodotNuGetPackages\
```

The workspace resolves its matching Godot SDK packages from `egodot/bin/GodotNuGetPackages`.

Run the source-generator tests from the engine checkout.

```powershell
dotnet test .\modules\mono\editor\Godot.NET.Sdk\Godot.SourceGenerators.Tests -c Release
```

For integration checks, the workspace expects this engine checkout at `egodot/`. Run these commands from the workspace root after building the editor and SDK.

```powershell
.\tools\build-gdext.bat base debug
.\egodot\bin\godot.windows.editor.x86_64.mono.console.exe --headless --path .\egodot-project --import
.\tools\run-readiness.ps1
```

The Windows validation of engine commit `858acc2f07df` linked the Mono editor with Direct3D 12 and AccessKit enabled. The rebuilt SDK passed all 43 source-generator tests, and the workspace readiness suite passed 162 checks across eight scenes.

## Repositories and attribution

- [Enhanced Godot Project workspace](https://github.com/ZSG-Studios/EnhancedGodotProject) has build tooling, addon integrations, and readiness scenes.
- [Engine fork](https://github.com/ZSG-Studios/EGP-Engine), [documentation fork](https://github.com/ZSG-Studios/EGP-Docs), and [website fork](https://github.com/ZSG-Studios/EGP-Website) are separate GitHub repositories. Engine development uses `master`.
- This engine derives from [Godot Engine](https://github.com/godotengine/godot) at upstream revision [`40be60ed71f4`](https://github.com/godotengine/godot/commit/40be60ed71f431c4907e4e3f82607fd2d62f4387). The upstream [MIT license](LICENSE.txt), [copyright notices](COPYRIGHT.txt), and [contributors](AUTHORS.md) are included.

<details>
<summary>Original upstream Godot README</summary>

# Godot Engine

<p align="center">
  <a href="https://godotengine.org">
    <img src="misc/logo/logo_outlined.svg" width="400" alt="Godot Engine logo">
  </a>
</p>

## 2D and 3D cross-platform game engine

**[Godot Engine](https://godotengine.org) is a feature-packed, cross-platform
game engine to create 2D and 3D games from a unified interface.** It provides a
comprehensive set of [common tools](https://godotengine.org/features), so that
users can focus on making games without having to reinvent the wheel. Games can
be exported with one click to a number of platforms, including the major desktop
platforms (Linux, macOS, Windows), mobile platforms (Android, iOS), as well as
Web-based platforms and [consoles](https://godotengine.org/consoles).

## Free, open source and community-driven

Godot is completely free and open source under the very permissive [MIT license](https://godotengine.org/license).
No strings attached, no royalties, nothing. The users' games are theirs, down
to the last line of engine code. Godot's development is fully independent and
community-driven, empowering users to help shape their engine to match their
expectations. It is supported by the [Godot Foundation](https://godot.foundation/)
not-for-profit.

Before being open sourced in [February 2014](https://github.com/godotengine/godot/commit/0b806ee0fc9097fa7bda7ac0109191c9c5e0a1ac),
Godot had been developed by [Juan Linietsky](https://github.com/reduz) and
[Ariel Manzur](https://github.com/punto-) for several years as an in-house
engine, used to publish several work-for-hire titles.

![Screenshot of a 3D scene in the Godot Engine editor](https://raw.githubusercontent.com/godotengine/godot-design/master/screenshots/editor_tps_demo_1920x1080.jpg)

## Getting the engine

### Binary downloads

Official binaries for the Godot editor and the export templates can be found
[on the Godot website](https://godotengine.org/download).

### Compiling from source

[See the official docs](https://docs.godotengine.org/en/latest/engine_details/development/compiling)
for compilation instructions for every supported platform.

## Community and contributing

Godot is not only an engine but an ever-growing community of users and engine
developers. The main community channels are listed [on the homepage](https://godotengine.org/community).

The best way to get in touch with the core engine developers is to join the
[Godot Contributors Chat](https://chat.godotengine.org).

To get started contributing to the project, see the [contributing guide](CONTRIBUTING.md).
This document also includes guidelines for reporting bugs.

## Documentation and demos

The official documentation is hosted on [Read the Docs](https://docs.godotengine.org).
It is maintained by the Godot community in its own [GitHub repository](https://github.com/godotengine/godot-docs).

The [class reference](https://docs.godotengine.org/en/latest/classes/)
is also accessible from the Godot editor.

We also maintain official demos in their own [GitHub repository](https://github.com/godotengine/godot-demo-projects)
as well as the [Asset Store](https://store.godotengine.org/).

There are also a number of other
[learning resources](https://docs.godotengine.org/en/latest/community/tutorials.html)
provided by the community, such as text and video tutorials, demos, etc.
Consult the [community channels](https://godotengine.org/community)
for more information.

[![Code Triagers Badge](https://www.codetriage.com/godotengine/godot/badges/users.svg)](https://www.codetriage.com/godotengine/godot)
[![Translate on Weblate](https://hosted.weblate.org/widgets/godot-engine/-/godot/svg-badge.svg)](https://hosted.weblate.org/engage/godot-engine/?utm_source=widget)

</details>
