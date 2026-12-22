# Design

## Decisions

| Decision | Reason |
|---|---|
| NSIS, one 32-bit Unicode exe | free, portable, well known; the game and its registry keys are 32-bit |
| The exe is written as both `Game.dat` and `Generals.exe` | GameRanger and the ShockWave launcher start the game by those names |
| Backups are named `*.104` | the same names as the manual install, so both ways are compatible |
| SHA-256 through Windows' own CryptoAPI (`System` plugin) | no third-party plugin |
| Game folder accepted only with `INIZH.big` plus `Game.dat`/`Generals.exe` (or their `.104`) | the base Generals folder has no `INIZH.big` |
| One Windows Apps entry, so one game folder at a time | a second folder would silently orphan the first uninstall entry |
| Unsigned, no packer, standard NSIS compression | no certificate is available; nothing is done to get around antivirus or SmartScreen |

## Finding the game folder

In order; the first valid Zero Hour folder wins.

1. `/D=` on the command line.
2. `InstallLocation` of our own earlier install.
3. `InstallPath` under `HKLM\SOFTWARE\Electronic Arts\EA Games\Command and Conquer Generals Zero Hour`,
   32-bit view. This is the key the game reads (`registry.cpp`). **Verified** on the author's PC.
4. `Program Files\EA Games\...\Command and Conquer Generals Zero Hour` (nested layout **verified** on
   the author's PC; the flat layout is **not verified**).
5. Steam, app 2732960: its uninstall key, then likely `steamapps\common` folder names.
   **Not verified**: no Steam copy was available. Extra Steam libraries are found only through the
   uninstall key.

The player can always use Browse.

## Safety rules

* Nothing changes until the folder is valid and both game files can be opened for writing
  (a running program's file cannot).
* New files are written as `*.zhnew` and their hash checked. Only then are the old files renamed to
  `*.zhold` and the new ones renamed into place. Renames on one drive are quick and reversible.
* Any failure restores the old files and removes backups made in that run.
* A run cut off by power loss is repaired by the next run (`Recover`).
* An existing `.104` file is never overwritten.
* A file is saved as an "original" only if it is not our exe and its version info does not name
  TheSuperHackers. This stops a community build being restored as if it were the original.
* If a `.104` exists and the file in place is something else (for example GenPatcher restored it),
  that file is kept as `<name>.zh-saved-<8 hex digits>`.
* The uninstaller replaces only a file that is still the one we installed (or already equals the
  backup). Anything newer is left, the backup is kept, and it exits with 15.

## What changes on the PC

In the game folder:

| Path | When |
|---|---|
| `Game.dat`, `Generals.exe` | replaced |
| `Game.dat.104`, `Generals.exe.104` | created if missing |
| `*.zh-saved-*` | only in the case above; never deleted |
| `ZHFriendsBuild\` (`uninstall.exe`, `state.ini`, `version.txt`, `LICENSE.txt`) | created; removed on uninstall |
| `*.zhnew`, `*.zhold`, `*.104.zhtmp` | temporary |

The read-only attribute on the two game files is cleared if set.

Uninstall removes a `.104` only if this installer made it. Backups the player made stay.

Registry: the only writes are the values under
`HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\ZHFriendsBuild` (32-bit view), deleted on
uninstall. Game keys are read only (`InstallPath`). The license data (`ergc`) is never opened.

## Known limits

* Power loss between the two renames can leave one file new and one old until the installer is run again.
* If Windows fails while writing the last small files or registry values during an **update**, the old
  game files are restored but `version.txt` or `uninstall.exe` may already be the new ones.
* Running the installer does not check that GenPatcher was run first; it cannot tell reliably.
* It does not check the game version of the originals.
* A community build made by someone else, with no version info, would be treated as an original.
* The packaged exe for 1.4.601.2219-16ab3ba42 is a **logging test build** from the
  `test/mismatch-hunt` branch (large address aware, asserts logged instead of shown). It can write log
  files. Build a normal exe before wider use if that is not wanted.
* The source link relies on the commit stored in the exe's version info and on the branch it was
  built from. It cannot prove the build machine had no uncommitted edits.
