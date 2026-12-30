# Building Frontier Kit 1.0

[Overview](README.md) · [Build script](Plugins/Source/Build.cmd) · [Release file hashes](Release-SHA256.txt)

The native build produces **five x64 ASI plug-ins and one ReShade add-on**. The eight installer options also include changes to game data. Those changes are applied locally by the installer.

## 1. Prepare the environment

Use a fresh checkout on Windows x64. Install **Visual Studio 2022 Build Tools** in its default location with Desktop development with C++, MSVC v143 for x64 and the Windows SDK. The scripts call `vcvars64.bat` from the Build Tools edition.

| Component | Version used for the reference rebuild |
| --- | --- |
| Visual Studio 2022 Build Tools | 17.14.8 |
| MSVC toolset | 14.44.35207 |
| Compiler / linker | 19.44.35211.0 / 14.44.35211.0 |
| Windows SDK | 10.0.26100.0 |
| Game | Assassin's Creed III Remastered 1.03, Steam x64 build 11324511 |

The tests require a local copy of `ACIII.exe` and the matching extra and DLC archives (6, 8 and 10). The executable's expected SHA-256 is

```text
450b76dea323089077a8bb8f0a9bafd3b7c02f48a46de48811f2f00b63aa13d1
```

ReShade and Dear ImGui headers are in [QuickSelect/SDK](Plugins/Source/QuickSelect/SDK). The offline tests use Direct3D 11 WARP and do not require a running game or an installed ASI loader.

## 2. Build and run the offline tests

From **cmd.exe** at the repository root, replace the example path with the full path to your copy of the game.

```bat
Plugins\Source\Build.cmd "C:\Games\Assassin's Creed III Remastered\ACIII.exe"
```

The component scripts refuse to reuse an existing `build` directory. For a second run, use another clean checkout. The build compiles and runs the test programs and generates HUD resources locally. It reads game assets without launching the game or installing the mod.

The expected final message is `All release modules and offline tests passed.`

| Directory under `Plugins/Source` | Native output under `build` | Test coverage |
| --- | --- | --- |
| [BAM/Combat](Plugins/Source/BAM/Combat) | `AC3_BAM_Combat.asi` | Combat rule selection and isolation |
| [BAM/Diagnostics](Plugins/Source/BAM/Diagnostics) | `AC3_BAM_Trace.asi` | Rank-based loadouts, inventory limits and player exclusion |
| [EnglishKeys](Plugins/Source/EnglishKeys) | `AC3_EnglishKeys.asi` | Keyboard labels and game compatibility |
| [Stealth](Plugins/Source/Stealth) | `AC3_Stealth.asi` | Stance transitions, keyboard layouts and detection |
| [QuickSelect](Plugins/Source/QuickSelect) | `AC3_QuickSelect.asi` | Weapon and tool cycles, heavy weapons, naval selection and audio |
| [QuickSelect](Plugins/Source/QuickSelect) | `AC3_QuickSelectHUD.addon64` | Native icon loading and Direct3D texture checks |

## 3. Compare the binaries

Run the following in PowerShell from the repository root after building. The command checks all six outputs against the published file list. It reads the binaries without loading them.

```powershell
$expected = @{}
Get-Content -LiteralPath .\Release-SHA256.txt | ForEach-Object {
    if ($_ -match '^([a-f0-9]{64})  Kit/Payload/(?:scripts/)?([^/]+\.(?:asi|addon64))$') {
        $expected[$Matches[2]] = $Matches[1]
    }
}
if ($expected.Count -ne 6) { throw 'Expected six native modules in the manifest.' }
$files = Get-ChildItem -LiteralPath .\Plugins\Source -File -Recurse |
    Where-Object { $_.Directory.Name -eq 'build' }
foreach ($name in ($expected.Keys | Sort-Object)) {
    $found = @($files | Where-Object { $_.Name -eq $name })
    if ($found.Count -ne 1) { throw "Expected one build output for $name" }
    $hash = (Get-FileHash -LiteralPath $found[0].FullName -Algorithm SHA256).Hash
    [pscustomobject]@{ Module = $name; Match = ($hash -eq $expected[$name]); SHA256 = $hash }
}
```

### Rebuild observations

Three clean builds passed the offline tests. In the first build all five ASIs matched the release. The HUD had a different layout. Its embedded resources matched and the two HUD object files contained the same 94 machine-code blocks in a different order.

In the second build **all six binaries matched byte for byte**. It used the default `TEMP` and `TMP` directories, with the sources under `ReleaseWork\ReviewBuild\Plugins\Source` and the command run from the directory above `ReleaseWork`. The first two builds varied in both paths and temporary directories. The precise cause of the layout difference is unresolved.

The third build used a clean export of this repository and the commands above. All six hashes matched again. The test run covered 72 recruit loadouts, 36 combat selector calls, 27 icon uploads and 39 keyboard prompt routes. These checks cover files and simulated game state. Confirm live behavior separately in the supported build.

## Release review

The SHA-256 of [Frontier-Kit-1.0.zip on Nexus Mods](https://www.nexusmods.com/assassinscreediiiremastered/mods/208?tab=files) is

```text
cf370c30775a3c0598f5fbc39019f8da26e42253b242096c351865d8cc0fb2ce
```

[Release-SHA256.txt](Release-SHA256.txt) lists all 42 archive members relative to the extracted release folder. [Integrity.json](Installer/Kit/Integrity.json) covers the 31 files checked inside the release's `Kit` directory. Matching hashes verify file identity. They cannot establish that software is safe.

- **Native code.** Some ASI modules use hooks and change memory protection within the game process. QuickSelect and Stealth read player inputs. The optional HUD registers with ReShade.
- **Installer.** [Setup.cmd](Installer/Setup.cmd) starts Windows PowerShell with a process-level `RemoteSigned` policy. [UI.ps1](Installer/Kit/UI.ps1) loads the WPF interface and can open a local HTML guide. [Engine.ps1](Installer/Kit/Engine.ps1) compiles [Forge.cs](Installer/Kit/Forge/Forge.cs) with `Add-Type` at runtime. There is no separate installer executable to build.
- **Data.** The original release contains 14 FRP3 patch data files, two illustrated guides and media. These are omitted from this source checkout. The [archive format](Installer/Kit/Forge/Format.md) and [audio recipe](Installer/Kit/Audio/audio.json) describe how the installer uses locally installed assets. The release ZIP cannot be reconstructed from this tree alone.
