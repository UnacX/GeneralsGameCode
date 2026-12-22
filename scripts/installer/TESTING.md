# Testing

## Run

```powershell
.\test-installer.ps1 -ExePath E:\Dev\ZH-test-build\generalszh.exe -OutputDir E:\Dev\zh-installer-out -RealGameDir 'C:\Program Files\EA Games\Command and Conquer Generals Zero Hour\Command and Conquer Generals Zero Hour'
```

No admin rights. It builds `-Test` variants, which differ from the release only in: no admin
request, `HKCU\Software\ZHInstallerTest` instead of `HKLM`, Program Files roots read from that key,
a `/FAILAT=<step>` switch, and a refusal to write under real Program Files. Everything else is the
same script. Fake folders are under `<OutputDir>\test\runs`. Results: `<OutputDir>\test\results.txt`.
Exit code 0 means all passed. `-RealGameDir` is only read, to show it stayed unchanged.

## Cases

| Case | Checks |
|---|---|
| clean install | both files equal the source hash, both backups, state, Windows Apps entry |
| reinstall, update, uninstall | backups unchanged; folder byte for byte as before |
| after a manual install | player's `.104` files kept, also after uninstall |
| `.104` plus a different file | backup untouched, extra copy kept |
| community build without backup | no false backup; uninstall exits 15 |
| file changed after install | newer file not overwritten; exit 15 |
| locked `Game.dat` / `Generals.exe`; running program; locked at uninstall | exit 11, nothing changed |
| wrong, base Generals, missing folder | exit 10, nothing written |
| one game file missing | added, and removed again on uninstall |
| spaces, brackets, non-English letters; read-only files | works |
| forced failure at each step; during update; during uninstall | exit 12, everything as before |
| real failure (file cannot be moved) | first file rolled back |
| cut-off previous run | repaired |
| second game folder | exit 13 |
| folder detection: game key, EA App, Steam (simulated), nothing | correct folder, or exit 10 |
| release build | admin manifest, unsigned, version info |
| registry | script writes only our key; key lists, game key and real folder unchanged |

## Results

**2026-12-22 18:02**, Windows 11 Pro 10.0.26300, PowerShell 5.1.26100.10248, NSIS 3.13,
exe SHA-256 `DA8B07313CF31697ED047F93B8EC8CE8522F25877C3FE148CB755E95CED19D92`:
**31 passed, 0 failed.**

**Window check, same day** (test build, fake folders, buttons pressed by window message): with a
valid folder in the game registry key the folder was filled in and Install was enabled; Install led
to the finish page with version and check code `DA8B-0731`; exit 0. With an empty folder Install was
disabled.

**Release installer** `ZeroHour-Friends-Setup-1.4.601.2219-16ab3ba42.exe`, SHA-256
`E8A1B947DC8AF5F36CEA0D2F34552313D9CF89CE6AECF99D5B1DF9D493EFC034`, 2,424,800 bytes.

**Microsoft Defender**, `MpCmdRun.exe -Scan -ScanType 3 -File E:\Dev\zh-installer-out -DisableRemediation`,
engine 1.1.26110.12, signatures 1.467.123.0: `found no threats`, exit 0. This is one scanner on one
day, with a locally built file that has no download mark.

## Not tested

* The real admin prompt and an install into Program Files or `HKLM`. The release installer was built
  and scanned, not run.
* SmartScreen on a downloaded copy.
* A friend's PC, a Steam copy, the flat EA App layout, a second Windows account.
* Starting or playing the game, GameRanger, the ShockWave launcher, multiplayer.
* GenPatcher (not run).
* The retry button of the "game is still open" message, and Browse.
