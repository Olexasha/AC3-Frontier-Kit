# Frontier Kit

**Gameplay fixes and quality-of-life improvements for Assassin's Creed III Remastered**

[Mod page on Nexus](https://www.nexusmods.com/assassinscreediiiremastered/mods/208) · [Build and test](BUILDING.md) · [Release checksums](Release-SHA256.txt) · [Archive format](Installer/Kit/Forge/Format.md)

Frontier Kit started with a recruit who would enter combat empty-handed. His equipment depended on what Connor owned. Even with a weapon, he often repeated guard breaks instead of attacking. The fix separates rank-based equipment from combat decisions, so each behavior can be tested independently.

Version 1.0 brings those fixes together with real-time equipment selection, manual crouching, additional recruit locations and audio fixes. The English and Russian installer offers eight modules and selects six by default.

> **Compatibility** — Single-player campaign, Steam 1.03, build `11324511`, Windows x64. Liberation is outside the scope of this project. This repository contains source code and tests. The installer also needs release data that is omitted from this checkout.

## What changes in the game

| Module | Behavior | Default |
| --- | --- | :---: |
| QuickSelect | Scroll up for weapons and down for tools without pausing. At the helm, scroll to switch ammunition. | On |
| Stealth | Press **X** to crouch and **Shift** to stand. Guards take longer to detect a crouching player. | On |
| English key prompts | Keep English keyboard labels when switching layouts, with existing bindings intact. | On |
| Recruits and trade | Equip six recruits by rank, improve attack sequences, adjust contract XP, expand hunting supplies and correct shop visit labels. | On |
| Frontier recruits | Call unlocked recruits on the Frontier with **Q**. | On |
| Viewpoint music | End the theme after a leap of faith and raise the music volume ceiling by 3 dB. | On |
| QuickSelect HUD | Preview the previous, current and next item using icons from the installed game. Requires QuickSelect and ReShade. | Optional |
| 12 extra locations | Call recruits on additional land maps, including both underground networks. Mission restrictions still apply. | Optional |

## Engineering highlights

### Recruit equipment and combat

The [equipment module](Plugins/Source/BAM/Diagnostics/Ranked.h) resolves a recruit's rank against a [loadout catalog](Plugins/Source/BAM/Diagnostics/RankCatalog.h). The [test suite](Plugins/Source/BAM/Diagnostics/TraceTest.cpp) exercises all **72 recruit and rank combinations**, including full inventories, failed item additions and repeat spawns. It also checks that the player is excluded.

The [combat module](Plugins/Source/BAM/Combat/Combat.cpp) handles a separate problem. Its [regression test](Plugins/Source/BAM/Combat/CombatTest.cpp) checks that the targeted override leaves the original rule data intact and preserves normal dispatch for the other five recruits.

### Input and rendering

[QuickSelect](Plugins/Source/QuickSelect/QuickSelect.cpp) handles equipment selection independently of the optional [ReShade renderer](Plugins/Source/QuickSelect/Hud.cpp). They share a versioned [24-byte frame](Plugins/Source/QuickSelect/HudFrame.h) containing three item indices and a timestamp. The [Direct3D 11 tests](Plugins/Source/QuickSelect/TestIcons.cpp) use the WARP software renderer to check texture orientation, upload and cleanup for **27 icons**.

### Installation and recovery

The [PowerShell engine](Installer/Kit/Engine.ps1) checks the selected game files, stages the outputs and verifies their SHA-256 hashes before replacing any target. It keeps original files for rollback. The [C# archive patcher](Installer/Kit/Forge/Forge.cs) changes **5 of 17,195 records** in the core bootstrap while preserving archive size and resource offsets. The [format notes](Installer/Kit/Forge/Format.md) explain the constraints and how the output was verified.

## Working with the source

- **Build** the five ASI plug-ins and the optional HUD with Visual Studio 2022 Build Tools. [Build instructions](BUILDING.md) cover the required game assets, offline tests and binary comparison.
- **Review** the [installer entry point](Installer/Setup.cmd), [WPF interface](Installer/Kit/UI.xaml), [audio patch](Installer/Kit/Audio/Audio.ps1) and [input and output hashes](Installer/Kit/Files.json). The repository excludes game archives, compiled modules and binary patch data.
- **Report a bug** with your game build, enabled modules, location, steps to reproduce and expected behavior. Leave out personal files and saves.

## Credits

Project direction and gameplay testing by [Olexasha](https://github.com/Olexasha) (**telepuzic21** on Nexus Mods). OpenAI Codex generated substantial portions of the implementation, tests and documentation.

The HUD uses [ReShade](https://github.com/crosire/reshade) and [Dear ImGui](https://github.com/ocornut/imgui). Their [license notices](Installer/Notices) are included. [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader) and the ReShade runtime are separate dependencies.

Frontier Kit is an unofficial community project. Assassin's Creed is a trademark of Ubisoft.
