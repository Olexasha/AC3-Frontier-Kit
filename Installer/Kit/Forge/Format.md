# How the archive patch works

This is a technical note for the archive component. Use the pack's installer for installation and removal.

## Versions and scope

The reference build is Assassin's Creed III Remastered on Steam, build 11324511, depot 911401, manifest 3670596370283469393. Each selected archive must have the SHA-256 shown in the `source` field of `Forge.json`. The `target` field identifies the exact expected result. The installer must keep backups and swap in the new files only after all selected outputs pass verification.

- **Core** rebuilds the two compressed streams of bootstrap resource 53 in `DataPC_DX11.forge`. It changes five records out of 17,195. Record 23 adds 15 hunting goods to Myriam's first productive tier. The stock limit, two-minute interval and one-unit replenishment stay at their standard values. Record 37 revises combat sequences. Record 47 holds the six recruit loadouts and contract XP. Records 267 and 268 correct the two general-store map labels. Other records keep their original bytes after decompression. The original archive length and resource offsets stay fixed.
- **Frontier** registers two local recruit coordinators on the Frontier map. The original Boston coordinator templates are read on your PC. The code allocates separate local IDs for this world.
- **Areas** makes equivalent changes on twelve other campaign maps, including both underground networks and the land-based Kidd locations. The code reuses Boston's target indicator from the local game. A story restriction may still prevent a call.

## Contract XP

The XP bonus depends on the standard contract duration. The baseline uses 40, 50 or 60 XP depending on difficulty. Duration, required level, chance and payout remain unchanged.

| Duration in minutes | Additional XP |
| --- | --- |
| 2 | 0 |
| 5 | 5 |
| 8 | 10 |
| 10 | 15 |
| 12 | 20 |
| 15 | 25 |

The same rule applies to 84 main and 25 additional contract entries.

## Rebuilding from local files

`Forge.cs` compiles with Windows PowerShell 5.1 using Add-Type. It calls no external program and does not download anything. The Build method accepts a game folder, archive filename, unused destination path and recipe folder. It opens the source for reading only. The destination uses CreateNew, so it refuses to overwrite an existing file. On an exception after creation the method removes its incomplete output.

Each `.frp` file is a data recipe. It starts with ASCII FRP3, the source and result SHA-256 values, and a 32-bit region count. Numeric fields are little-endian. Each region identifies a destination range, source range, source digest and operation. The only possible sources are the selected archive and `DataPC_DX11_AC3_Boston.forge`. Boston stays read-only. Source regions and the final output are checked separately.

| Mode | Operation |
| --- | --- |
| 0 | Edit indices or metadata, or copy a local region verbatim |
| 1 | Expand a local resource, apply small edits and repack it with a token plan |
| 2 | Expand and edit the bootstrap, then repack it to precisely the original size |
| 3 | Clear unused space inside the original world allocation |

For modes 1 and 2, the code checks the Adler-32 value of every packed page before expansion. A mode 1 plan contains LZO commands with literal payloads omitted. The rebuilt local data supplies every literal. The decoder checks back-references against those data during replay. Mode 2 compresses pages locally with a deterministic encoder and uses raw pages as needed to meet the exact size budget.

## Validation

The original archive lengths and SHA-1 values were checked against the local Steam manifest. All 14 output files passed their SHA-256 checks in Windows PowerShell 5.1 on separate copies. An independent LZO decoder also confirmed the five updated records and the 17,190 untouched records in the core bootstrap. These checks cover files. Extra recruit locations and viewpoint music were also confirmed in gameplay on the development installation.
