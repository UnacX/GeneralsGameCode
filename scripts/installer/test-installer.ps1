<#
.SYNOPSIS
  Tests the installer logic on fake game folders. No admin rights needed.
.DESCRIPTION
  Builds TEST variants (HKCU test keys, same logic), runs them silently against
  fake folders under <OutputDir>\test, and checks files, hashes, exit codes and
  the registry. It never writes to a real game folder. See TESTING.md.
.EXAMPLE
  .\test-installer.ps1 -ExePath E:\Dev\ZH-test-build\generalszh.exe -OutputDir E:\Dev\zh-installer-out `
      -RealGameDir 'C:\Program Files\EA Games\Command and Conquer Generals Zero Hour\Command and Conquer Generals Zero Hour'
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory)] [string] $ExePath,
    [Parameter(Mandatory)] [string] $OutputDir,
    [string] $RealGameDir,      # optional, read only: proves it stayed untouched
    [string] $Makensis = 'E:\Dev\tools\nsis\nsis-3.13\makensis.exe'
)
Set-StrictMode -Version 2
$ErrorActionPreference = 'Stop'
try { (Get-Process -Id $PID).PriorityClass = 'BelowNormal' } catch {}   # children inherit it

$testRoot = Join-Path ([IO.Path]::GetFullPath($OutputDir)) 'test'
$runs = Join-Path $testRoot 'runs'
if (Test-Path -LiteralPath $runs) { Remove-Item -LiteralPath $runs -Recurse -Force }
New-Item -ItemType Directory -Force $runs | Out-Null

$regKey = 'HKCU:\Software\ZHInstallerTest'
$uninstKey = "$regKey\Software\Microsoft\Windows\CurrentVersion\Uninstall\ZHFriendsBuild"
$gameKey = "$regKey\Software\Electronic Arts\EA Games\Command and Conquer Generals Zero Hour"

# ------------------------------------------------------------ builds
$build = Join-Path $PSScriptRoot 'build-installer.ps1'
$exeB = Join-Path $testRoot 'generalszh-B.exe'
Copy-Item -LiteralPath $ExePath -Destination $exeB -Force
$fs = [IO.File]::Open($exeB, 'Append'); $fs.WriteByte(0x42); $fs.Close()   # "a newer build"
$A = & $build -ExePath $ExePath -OutputDir (Join-Path $testRoot 'A') -VersionName 'test-A' -Test -Makensis $Makensis
$B = & $build -ExePath $exeB    -OutputDir (Join-Path $testRoot 'B') -VersionName 'test-B' -Test -Makensis $Makensis
$P = & $build -ExePath $ExePath -OutputDir (Join-Path $testRoot 'P') -VersionName 'test-prod' -Makensis $Makensis

# ------------------------------------------------------------ helpers
$script:results = New-Object System.Collections.ArrayList
$script:errors = @()
function Check([bool] $ok, [string] $what) { if (-not $ok) { $script:errors += $what } }
function Case([string] $name, [scriptblock] $body) {
    $script:errors = @()
    if (Test-Path $regKey) { Remove-Item $regKey -Recurse -Force }
    try { & $body } catch { $script:errors += "exception: $_" }
    $status = if ($script:errors.Count) { 'FAIL' } else { 'PASS' }
    $line = "$status  $name" + $(if ($script:errors.Count) { '  -> ' + ($script:errors -join '; ') })
    [void]$script:results.Add($line)
    Write-Host $line
}
function Sha([string] $path) { (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash }
function RandomFile([string] $path, [int] $size = 4096) {
    $bytes = New-Object byte[] $size
    (New-Object Security.Cryptography.RNGCryptoServiceProvider).GetBytes($bytes)
    [IO.File]::WriteAllBytes($path, $bytes)
}
function NewGame([string] $name) {
    $dir = Join-Path $runs $name
    New-Item -ItemType Directory -Force $dir | Out-Null
    RandomFile "$dir\INIZH.big"; RandomFile "$dir\Game.dat"; RandomFile "$dir\Generals.exe"
    $dir
}
# every file below a folder, with its hash: equal snapshots = byte for byte equal
function Snapshot([string] $dir) {
    (Get-ChildItem -LiteralPath $dir -Recurse -Force | Sort-Object FullName | ForEach-Object {
        $rel = $_.FullName.Substring($dir.Length)
        if ($_.PSIsContainer) { "$rel\" } else { "$rel=$(Sha $_.FullName)" }
    }) -join "`n"
}
function RunExe([string] $exe, [string] $arguments) {
    $p = Start-Process -FilePath $exe -ArgumentList $arguments -PassThru -Wait
    $p.ExitCode
}
# NSIS rule: /D= is last and never quoted
function Setup($installer, [string] $dir, [string] $extra = '') {
    RunExe $installer.Installer ("/S $extra" + $(if ($dir) { " /D=$dir" }))
}
# _?= makes the uninstaller run in place and wait, so we get its exit code.
# It is started from a copy so that it can delete the installed one.
function Uninstall([string] $dir, [string] $extra = '') {
    $copy = Join-Path $testRoot 'uninstall-copy.exe'
    Copy-Item -LiteralPath "$dir\ZHFriendsBuild\uninstall.exe" -Destination $copy -Force
    RunExe $copy "/S $extra _?=$dir\ZHFriendsBuild"
}
function Installed([string] $dir, $installer) {
    Check ((Sha "$dir\Game.dat") -eq $installer.ExeSha256) 'Game.dat hash'
    Check ((Sha "$dir\Generals.exe") -eq $installer.ExeSha256) 'Generals.exe hash'
    Check (-not (Get-ChildItem -LiteralPath $dir -Filter '*.zh?*' | Where-Object { $_.Name -notlike '*.zh-saved-*' })) 'temporary files left'
}
function LockFile([string] $path) { [IO.File]::Open($path, 'Open', 'Read', 'None') }

function MachineSnapshot {
    $lines = @()
    foreach ($k in 'HKCU:\Software', 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall',
                   'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall',
                   'HKLM:\SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall') {
        if (Test-Path $k) { $lines += Get-ChildItem $k -ErrorAction SilentlyContinue | Where-Object { $_.PSChildName -ne 'ZHInstallerTest' } | ForEach-Object { $_.Name } }
    }
    # Only these two values. The "ergc" license subkey is never opened.
    $hk = 'HKLM:\SOFTWARE\WOW6432Node\Electronic Arts\EA Games\Command and Conquer Generals Zero Hour'
    if (Test-Path $hk) { $v = Get-ItemProperty $hk; $lines += "InstallPath=$($v.InstallPath)"; $lines += "version=$($v.version)" }
    if ($RealGameDir) {
        $lines += Get-ChildItem -LiteralPath $RealGameDir -Force -File | Sort-Object Name | ForEach-Object { "$($_.Name) $($_.Length) $($_.LastWriteTimeUtc.Ticks)" }
        foreach ($f in 'Game.dat', 'Generals.exe') { if (Test-Path -LiteralPath "$RealGameDir\$f") { $lines += "$f=$(Sha "$RealGameDir\$f")" } }
    }
    $lines -join "`n"
}
$before = MachineSnapshot

# ------------------------------------------------------------ cases
Case 'clean install: files, backups, state, Windows Apps entry' {
    $g = NewGame 'clean'; $o1 = Sha "$g\Game.dat"; $o2 = Sha "$g\Generals.exe"
    Check ((Setup $A $g) -eq 0) 'exit code'
    Installed $g $A
    Check ((Sha "$g\Game.dat.104") -eq $o1) 'Game.dat.104'
    Check ((Sha "$g\Generals.exe.104") -eq $o2) 'Generals.exe.104'
    foreach ($f in 'uninstall.exe', 'state.ini', 'LICENSE.txt', 'version.txt') { Check (Test-Path -LiteralPath "$g\ZHFriendsBuild\$f") "missing $f" }
    Check ((Get-Content "$g\ZHFriendsBuild\version.txt" -Raw) -match [regex]::Escape($A.CheckCode)) 'check code in version.txt'
    $u = Get-ItemProperty $uninstKey
    Check ($u.InstallLocation -eq $g) 'InstallLocation'
    Check ($u.DisplayVersion -eq 'test-A') 'DisplayVersion'
}
Case 'reinstall, update, then uninstall restores originals byte for byte' {
    $g = NewGame 'cycle'; $start = Snapshot $g; $o1 = Sha "$g\Game.dat"
    Check ((Setup $A $g) -eq 0) 'install'
    Check ((Setup $A $g) -eq 0) 'reinstall'
    Installed $g $A
    Check ((Sha "$g\Game.dat.104") -eq $o1) 'backup changed by reinstall'
    Check ($A.ExeSha256 -ne $B.ExeSha256) 'A and B must differ'
    Check ((Setup $B $g) -eq 0) 'update'
    Installed $g $B
    Check ((Sha "$g\Game.dat.104") -eq $o1) 'backup changed by update'
    Check ((Get-ItemProperty $uninstKey).DisplayVersion -eq 'test-B') 'DisplayVersion after update'
    Check ((Uninstall $g) -eq 0) 'uninstall exit code'
    Check ((Snapshot $g) -eq $start) 'folder differs from the start'
    Check (-not (Test-Path $uninstKey)) 'Windows Apps entry left'
}
Case 'after a manual install: existing .104 backups are kept' {
    $g = NewGame 'manual'; $o1 = Sha "$g\Game.dat"; $o2 = Sha "$g\Generals.exe"
    Rename-Item "$g\Game.dat" 'Game.dat.104'; Rename-Item "$g\Generals.exe" 'Generals.exe.104'
    Copy-Item -LiteralPath $ExePath "$g\Game.dat"; Copy-Item -LiteralPath $ExePath "$g\Generals.exe"
    Check ((Setup $B $g) -eq 0) 'install'
    Installed $g $B
    Check ((Sha "$g\Game.dat.104") -eq $o1 -and (Sha "$g\Generals.exe.104") -eq $o2) 'backups changed'
    Check (-not (Get-ChildItem $g -Filter '*.zh-saved-*')) 'community build saved as if it were an original'
    Check ((Uninstall $g) -eq 0) 'uninstall'
    Check ((Sha "$g\Game.dat") -eq $o1 -and (Sha "$g\Generals.exe") -eq $o2) 'originals not restored'
    Check ((Sha "$g\Game.dat.104") -eq $o1 -and (Sha "$g\Generals.exe.104") -eq $o2) 'backup made by the player was removed'
}
Case 'old .104 plus a different file in place: backup untouched, extra copy kept' {
    $g = NewGame 'repatched'; RandomFile "$g\Game.dat.104"; $old = Sha "$g\Game.dat.104"; $now = Sha "$g\Game.dat"
    Check ((Setup $A $g) -eq 0) 'install'
    Check ((Sha "$g\Game.dat.104") -eq $old) 'existing backup overwritten'
    Check ((Sha "$g\Game.dat.zh-saved-$($now.Substring(0,8))") -eq $now) 'replaced file not kept'
}
Case 'community build without backup is never saved as an original' {
    $g = NewGame 'nobackup'
    Copy-Item -LiteralPath $ExePath "$g\Game.dat" -Force; Copy-Item -LiteralPath $ExePath "$g\Generals.exe" -Force
    Check ((Setup $B $g) -eq 0) 'install'
    Check (-not (Test-Path "$g\Game.dat.104") -and -not (Test-Path "$g\Generals.exe.104")) 'made a false backup'
    Check ((Uninstall $g) -eq 15) 'uninstall should report 15'
    Installed $g $B
}
Case 'file changed after install (repair/patcher): uninstall leaves it, keeps backup' {
    $g = NewGame 'changed'; $o1 = Sha "$g\Game.dat"; $o2 = Sha "$g\Generals.exe"
    Check ((Setup $A $g) -eq 0) 'install'
    RandomFile "$g\Game.dat"; $new = Sha "$g\Game.dat"
    Check ((Uninstall $g) -eq 15) 'exit code 15'
    Check ((Sha "$g\Game.dat") -eq $new) 'newer file overwritten'
    Check ((Sha "$g\Game.dat.104") -eq $o1) 'backup lost'
    Check ((Sha "$g\Generals.exe") -eq $o2) 'other file not restored'
}
foreach ($locked in 'Game.dat', 'Generals.exe') {
    Case "locked $locked blocks install, nothing changes" {
        $g = NewGame "lock-$locked"; $start = Snapshot $g
        $h = LockFile "$g\$locked"
        try { $code = Setup $A $g } finally { $h.Close() }
        Check ($code -eq 11) "exit code $code"
        Check ((Snapshot $g) -eq $start) 'folder changed'
        Check (-not (Test-Path $uninstKey)) 'registry written'
    }
}
Case 'a really running game blocks install' {
    $g = NewGame 'running'
    Copy-Item "$env:SystemRoot\System32\PING.EXE" "$g\Generals.exe" -Force
    $start = Snapshot $g
    $p = Start-Process "$g\Generals.exe" -ArgumentList '-n 60 127.0.0.1' -WindowStyle Hidden -PassThru
    try { $code = Setup $A $g } finally { Stop-Process -Id $p.Id -Force; $p.WaitForExit() }
    Check ($code -eq 11) "exit code $code"
    Check ((Snapshot $g) -eq $start) 'folder changed'
}
Case 'locked file blocks uninstall, nothing changes' {
    $g = NewGame 'lock-uninstall'
    Check ((Setup $A $g) -eq 0) 'install'
    $start = Snapshot $g
    $h = LockFile "$g\Game.dat"
    try { $code = Uninstall $g } finally { $h.Close() }
    Check ($code -eq 11) "exit code $code"
    Check ((Snapshot $g) -eq $start) 'folder changed'
    Check (Test-Path $uninstKey) 'entry removed'
}
Case 'wrong folder, base Generals folder and missing folder are rejected' {
    $empty = Join-Path $runs 'empty'; New-Item -ItemType Directory $empty | Out-Null
    Check ((Setup $A $empty) -eq 10) 'empty folder'
    Check (-not (Get-ChildItem $empty -Force)) 'wrote into empty folder'
    $base = NewGame 'base-generals'; Remove-Item "$base\INIZH.big"; RandomFile "$base\INI.big"; $start = Snapshot $base
    Check ((Setup $A $base) -eq 10) 'base Generals'
    Check ((Snapshot $base) -eq $start) 'base Generals changed'
    Check ((Setup $A (Join-Path $runs 'does-not-exist')) -eq 10) 'missing folder'
    Check (-not (Test-Path $uninstKey)) 'registry written'
}
foreach ($missing in 'Game.dat', 'Generals.exe') {
    Case "$missing missing: install adds it, uninstall removes it again" {
        $g = NewGame "missing-$missing"; Remove-Item "$g\$missing"; $start = Snapshot $g
        Check ((Setup $A $g) -eq 0) 'install'
        Installed $g $A
        Check ((Uninstall $g) -eq 0) 'uninstall'
        Check ((Snapshot $g) -eq $start) 'folder differs from the start'
    }
}
Case 'path with spaces, brackets and non-English letters' {
    $g = NewGame ("My Games (x86)\Sp" + [char]0x00E4 + "tzle & Co\Zero Hour"); $start = Snapshot $g
    Check ((Setup $A $g) -eq 0) 'install'
    Installed $g $A
    Check ((Uninstall $g) -eq 0) 'uninstall'
    Check ((Snapshot $g) -eq $start) 'folder differs from the start'
}
Case 'read-only original files' {
    $g = NewGame 'readonly'; Set-ItemProperty "$g\Game.dat" IsReadOnly $true; Set-ItemProperty "$g\Generals.exe" IsReadOnly $true
    Check ((Setup $A $g) -eq 0) 'install'
    Installed $g $A
}
foreach ($step in 'staged', 'backup', 'swap2', 'swapped') {
    Case "forced failure at '$step' on a clean folder rolls everything back" {
        $g = NewGame "fail-$step"; $start = Snapshot $g
        $code = Setup $A $g "/FAILAT=$step"
        Check ($code -eq 12) "exit code $code"
        Check ((Snapshot $g) -eq $start) 'folder differs from the start'
        Check (-not (Test-Path $uninstKey)) 'registry entry left'
    }
}
Case 'forced failure during an update keeps the old version working' {
    $g = NewGame 'fail-update'; $original = Snapshot $g
    Check ((Setup $A $g) -eq 0) 'install'
    $start = Snapshot $g
    Check ((Setup $B $g '/FAILAT=swap2') -eq 12) 'exit code'
    Check ((Snapshot $g) -eq $start) 'folder changed'
    Check ((Get-ItemProperty $uninstKey).DisplayVersion -eq 'test-A') 'entry changed'
    Check ((Uninstall $g) -eq 0) 'uninstall afterwards'
    Check ((Snapshot $g) -eq $original) 'originals not restored'
}
Case 'real failure (second file cannot be moved) rolls back the first' {
    $g = NewGame 'fail-real'
    New-Item -ItemType Directory "$g\Generals.exe.zhold" | Out-Null; RandomFile "$g\Generals.exe.zhold\blocker"
    $start = Snapshot $g
    $code = Setup $A $g
    Check ($code -eq 12) "exit code $code"
    Check ((Snapshot $g) -eq $start) 'folder differs from the start'
}
Case 'forced failure during uninstall keeps the install complete' {
    $g = NewGame 'fail-uninstall'
    Check ((Setup $A $g) -eq 0) 'install'
    $start = Snapshot $g
    $code = Uninstall $g '/FAILAT=unswap2'
    Check ($code -eq 12) "exit code $code"
    Check ((Snapshot $g) -eq $start) 'folder changed'
    Check (Test-Path $uninstKey) 'entry removed'
}
Case 'next run repairs a run that was cut off' {
    $g = NewGame 'cutoff'; $o1 = Sha "$g\Game.dat"
    Rename-Item "$g\Game.dat" 'Game.dat.zhold'; RandomFile "$g\Game.dat.zhnew"
    Check ((Setup $A $g) -eq 0) 'install'
    Installed $g $A
    Check ((Sha "$g\Game.dat.104") -eq $o1) 'original lost'
}
Case 'second game folder is refused while the first is installed' {
    $g1 = NewGame 'first'; $g2 = NewGame 'second'; $start = Snapshot $g2
    Check ((Setup $A $g1) -eq 0) 'install'
    Check ((Setup $A $g2) -eq 13) 'exit code'
    Check ((Snapshot $g2) -eq $start) 'second folder changed'
}
Case 'folder found from the game registry key (InstallPath with trailing \)' {
    $g = NewGame 'from-registry'
    New-Item $gameKey -Force | Out-Null; Set-ItemProperty $gameKey InstallPath "$g\"
    Check ((Setup $A '') -eq 0) 'install'
    Installed $g $A
}
Case 'fallback: EA App folder under Program Files when the key points elsewhere' {
    $pf = Join-Path $runs 'pf64'
    $g = NewGame 'pf64\EA Games\Command and Conquer Generals Zero Hour\Command and Conquer Generals Zero Hour'
    New-Item $gameKey -Force | Out-Null; Set-ItemProperty $gameKey InstallPath (Join-Path $runs 'gone')
    Set-ItemProperty $regKey ProgramFiles64 $pf
    Check ((Setup $A '') -eq 0) 'install'
    Installed $g $A
}
Case 'fallback: Steam library folder (simulated, not a real Steam install)' {
    $pf = Join-Path $runs 'pf32'
    $g = NewGame 'pf32\Steam\steamapps\common\Command & Conquer Generals - Zero Hour'
    New-Item $regKey -Force | Out-Null; Set-ItemProperty $regKey ProgramFiles32 $pf
    Check ((Setup $A '') -eq 0) 'install'
    Installed $g $A
}
Case 'nothing found and no /D: exit 10' {
    New-Item $regKey -Force | Out-Null
    Check ((Setup $A '') -eq 10) 'exit code'
}
Case 'production build: asks for admin, unsigned, honest version info' {
    $text = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($P.Installer))
    Check ($text.Contains('requireAdministrator')) 'manifest'
    Check ((Get-AuthenticodeSignature -LiteralPath $P.Installer).Status -eq 'NotSigned') 'signature state'
    $v = (Get-Item -LiteralPath $P.Installer).VersionInfo
    Check ($v.CompanyName -eq 'Unofficial community build') 'CompanyName'
}
Case 'script: the only registry writes are our own uninstall key' {
    $bad = Get-Content (Join-Path $PSScriptRoot 'zh-installer.nsi') |
        Where-Object { $_ -match '^\s*(WriteReg|DeleteReg)' -and $_ -notmatch '\$\{ROOT\} "\$\{UNINST_KEY\}"' }
    Check (-not $bad) "other registry writes: $bad"
    Check (-not (Select-String -Path (Join-Path $PSScriptRoot 'zh-installer.nsi') -Pattern '^[^;]*ergc' -Quiet)) 'license key referenced'
}
if (Test-Path $regKey) { Remove-Item $regKey -Recurse -Force }
$after = MachineSnapshot
Case 'machine unchanged: registry key lists, game key, real game folder' {
    Check ($before -eq $after) 'differs (another program installing at the same time also causes this)'
}

# ------------------------------------------------------------ report
$failed = @($script:results | Where-Object { $_ -like 'FAIL*' }).Count
$os = (Get-CimInstance Win32_OperatingSystem)
$summary = @(
    "Date: $(Get-Date -Format 'yyyy-MM-dd HH:mm')"
    "Windows: $($os.Caption) $($os.Version); PowerShell $($PSVersionTable.PSVersion); NSIS $(& $Makensis /VERSION)"
    "Exe SHA256: $($A.ExeSha256)"
    "Real game folder checked: $(if ($RealGameDir) { 'yes' } else { 'no' })"
    "Result: $($script:results.Count - $failed) passed, $failed failed"
    ''
) + $script:results
Set-Content -LiteralPath (Join-Path $testRoot 'results.txt') -Value $summary -Encoding utf8
$summary | Select-Object -First 5
exit ([int]($failed -gt 0))
