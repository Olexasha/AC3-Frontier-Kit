# Building the AC III Remastered plug-ins

These sources are optional. Players can use the prebuilt release.

On x64 Windows, install Visual Studio 2022 Build Tools in its default location with the C++ toolchain and Windows SDK. Start in a freshly extracted Source folder with no build subdirectories. Run this command from cmd.exe with the full path to your copy of the supported ACIII.exe.

```bat
Build.cmd "FULL_PATH_TO_ACIII.EXE"
```

The check suite expects the Steam x64 build with SHA-256 `450b76dea323089077a8bb8f0a9bafd3b7c02f48a46de48811f2f00b63aa13d1` and the matching extra and DLC archives. The tests read the game files without launching ACIII.exe. The D3D11 tests use WARP. Graphics and audio tests create temporary build assets inside the build directories. Nothing is installed automatically.

Each component writes its outputs to its own build subdirectory. The HUD is built with QuickSelect. The component in BAM/Diagnostics produces AC3_BAM_Trace.asi, the rank-based equipment module. The public builds omit the per-session file loggers and the personal inventory experiment. QuickSelect and Stealth each have an INI beside their source.

The QuickSelect/SDK folder contains ReShade headers and Dear ImGui headers. Retain the accompanying copyright and license notices in source and binary distributions.