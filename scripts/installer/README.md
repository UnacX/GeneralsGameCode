# Zero Hour Friends Build installer

One `.exe` that puts the same community-built game executable on every friend's
PC, keeps their original files, and can undo itself. Each player needs their own
copy of Zero Hour. No EA files and no license data are included or touched.

| Document | For |
|---|---|
| [PLAYER-GUIDE.md](PLAYER-GUIDE.md) | friends who install it |
| [DESIGN.md](DESIGN.md) | decisions, safety rules, changes made, limits |
| [TESTING.md](TESTING.md) | tests and their results |
| [CHANGELOG.md](CHANGELOG.md) | what changed per version |

## Structure

| File | Purpose |
|---|---|
| `zh-installer.nsi` | installer and uninstaller (NSIS) |
| `build-installer.ps1` | hashes the exe, runs `makensis`, writes the SHA-256 file |
| `test-installer.ps1` | builds test variants and checks them on fake folders |

The license shown to players is the repository's `LICENSE.md` (GPL-3.0 with EA's
additional terms).

## Requirements

* Windows PowerShell 5.1.
* NSIS 3.x, portable zip from <https://sourceforge.net/projects/nsis/files/NSIS%203/>,
  unpacked to `E:\Dev\tools\nsis` (no admin install). Used here:
  `nsis-3.13.zip`, SHA-256
  `BA63DFFC4410EE89193E1CB5A41989991BD77C61068DA17E3156D136B7B0B3D8`
  (MD5 and SHA-1 matched SourceForge's listing on 2026-12-22).

## Build

```powershell
.\build-installer.ps1 -ExePath E:\Dev\ZH-test-build\generalszh.exe -SourceCommit 16ab3ba42369ffa7ae9f3a23e8dfe5ddf37840b0 -OutputDir E:\Dev\zh-installer-out
```

| Parameter | Meaning |
|---|---|
| `-ExePath` | game exe to package (required) |
| `-OutputDir` | where the installer goes (required) |
| `-SourceCommit` | full 40-character commit the exe was built from. Left out, the installer says the source is not established. A commit that contradicts the one stored in the exe stops the build. |
| `-VersionName` | shown to players. Default: exe file version and commit |
| `-ExpectedSha256` | stop unless the exe has exactly this hash |
| `-SourceRepo` | default `https://github.com/UnacX/GeneralsGameCode` |
| `-Makensis` | path to `makensis.exe` |
| `-Test` | test variant: no admin, HKCU test keys. **Never give it to anyone.** |

Output: `ZeroHour-Friends-Setup-<version>.exe` and `<that>.sha256.txt`.

## Releasing a new game build

1. Commit and push the game source, then build the exe from that commit.
2. Run `test-installer.ps1` (see TESTING.md). All cases must pass.
3. Run `build-installer.ps1` with the new `-ExePath` and `-SourceCommit`.
4. Scan the installer: `MpCmdRun.exe -Scan -ScanType 3 -File <installer> -DisableRemediation`.
5. Add a CHANGELOG entry.
6. Send friends the installer, the check code and the installer's SHA-256.
   Send the code and hash in a chat message, not only next to the download.

Friends run the new installer on top of the old one. Their original backups stay.

The same inputs do not give a byte-identical installer each time, so publish the
hash of the exact file you send.

## Command line and exit codes

```
setup.exe /S /D=C:\path to\Zero Hour          silent install; /D= last, no quotes
uninstall.exe /S _?=C:\...\ZHFriendsBuild     silent uninstall that waits
```

A silent run needs an already elevated prompt, otherwise Windows shows the admin
prompt. Without `_?=` the uninstaller returns at once and the exit code is lost.
With `_?=`, run a copy of `uninstall.exe` from another folder, or it cannot
delete itself.

| Code | Meaning |
|---|---|
| 0 | success |
| 1 | cancelled by the user |
| 2 | stopped before any change (e.g. installer already open) |
| 10 | not a Zero Hour folder |
| 11 | game files in use |
| 12 | failed, everything put back |
| 13 | already installed in another folder |
| 14 | installer damaged |
| 15 | uninstalled, but at least one file was left as it is |
| 16 | failed and could not be fully put back |

## Troubleshooting

| Problem | What to do |
|---|---|
| Install button is grey | Browse to the folder that contains `INIZH.big` |
| "The game is still open" | close the game, ShockWave launcher and GameRanger; check Task Manager for `generals.exe` or `game.dat` |
| SmartScreen warning | the file is unsigned. Compare the SHA-256 first (PLAYER-GUIDE.md) |
| Antivirus blocks it | do not turn protection off. Compare the SHA-256; if it differs, delete the file. If it matches, report it to the antivirus maker as a possible false positive |
| Game changed back to the original | GenPatcher or a game repair replaced the files. Run the installer again |
| Install information missing | `state.ini` was deleted. Restore `Game.dat.104` and `Generals.exe.104` by hand |
