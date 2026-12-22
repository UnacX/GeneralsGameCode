<#
.SYNOPSIS
  Builds the Zero Hour Friends Build installer around one game exe.
.EXAMPLE
  .\build-installer.ps1 -ExePath E:\Dev\ZH-test-build\generalszh.exe `
      -SourceCommit 16ab3ba42369ffa7ae9f3a23e8dfe5ddf37840b0 -OutputDir E:\Dev\zh-installer-out
.NOTES
  Windows PowerShell 5.1. See README.md.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory)] [string] $ExePath,
    [string] $VersionName,                 # default: version stored in the exe
    [string] $SourceCommit,                # full commit id; omit if not known
    [Parameter(Mandatory)] [string] $OutputDir,
    [string] $ExpectedSha256,              # stop if the exe is not this one
    [string] $SourceRepo = 'https://github.com/UnacX/GeneralsGameCode',
    [string] $Makensis = 'E:\Dev\tools\nsis\nsis-3.13\makensis.exe',
    [switch] $Test                         # test variant: no admin, HKCU test keys
)
Set-StrictMode -Version 2
$ErrorActionPreference = 'Stop'

function Fail($message) { throw "build-installer: $message" }

if (-not (Test-Path -LiteralPath $Makensis)) { Fail "makensis not found: $Makensis" }
if (-not (Test-Path -LiteralPath $ExePath -PathType Leaf)) { Fail "exe not found: $ExePath" }
$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$license = Join-Path $repoRoot 'LICENSE.md'
if (-not (Test-Path -LiteralPath $license)) { Fail "license not found: $license" }

New-Item -ItemType Directory -Force $OutputDir | Out-Null
$OutputDir = (Resolve-Path -LiteralPath $OutputDir).Path

# Work on a private copy, so the exe cannot change between hashing and packing.
$work = Join-Path $OutputDir 'work'
New-Item -ItemType Directory -Force $work | Out-Null
$payload = Join-Path $work 'generalszh.exe'
Copy-Item -LiteralPath $ExePath -Destination $payload -Force
$sha = (Get-FileHash -LiteralPath $payload -Algorithm SHA256).Hash
if ($ExpectedSha256 -and $sha -ne $ExpectedSha256) {
    Fail "exe SHA256 is $sha, expected $ExpectedSha256. Nothing was built."
}
$checkCode = $sha.Substring(0, 4) + '-' + $sha.Substring(4, 4)

$info = (Get-Item -LiteralPath $payload).VersionInfo
$fileVersion = '{0}.{1}.{2}.{3}' -f $info.FileMajorPart, $info.FileMinorPart, $info.FileBuildPart, $info.FilePrivatePart
# TheSuperHackers builds store "<version> <short commit>" in ProductVersion.
$embedded = ''
if ($info.ProductVersion -match '\s([0-9a-f]{7,40})\b') { $embedded = $Matches[1] }
if ($SourceCommit -and $embedded -and -not $SourceCommit.StartsWith($embedded)) {
    Fail "the exe says it was built from $embedded, not $SourceCommit."
}
if (-not $VersionName) {
    $VersionName = if ($embedded) { "$fileVersion-$embedded" } else { $fileVersion }
}
# The name goes into an NSIS string and a file name.
if ($VersionName -notmatch '^[A-Za-z0-9 ._()\-]{1,60}$') { Fail 'VersionName: use letters, digits, space . _ ( ) - only.' }
if ($SourceCommit) {
    if ($SourceCommit -notmatch '^[0-9a-f]{40}$') { Fail 'SourceCommit must be a full 40-character commit id.' }
    $source = "$SourceRepo/tree/$SourceCommit"
} else {
    $source = 'not established for this build'
}

$prefix = if ($Test) { 'TEST-' } else { '' }
$outName = $prefix + 'ZeroHour-Friends-Setup-' + ($VersionName -replace '[ ()]+', '-').Trim('-') + '.exe'
$outFile = Join-Path $OutputDir $outName
if (Test-Path -LiteralPath $outFile) { Remove-Item -LiteralPath $outFile }

$nsisArgs = @(
    '/V2', '/INPUTCHARSET', 'UTF8',
    "/DEXE_SOURCE=$payload",
    "/DEXE_SHA256=$sha",
    "/DCHECK_CODE=$checkCode",
    "/DVERSION_NAME=$VersionName",
    "/DFILE_VERSION=$fileVersion",
    "/DSOURCE_TEXT=$source",
    "/DLICENSE_SOURCE=$license",
    "/DOUTFILE=$outFile"
)
if ($Test) { $nsisArgs += '/DTEST' }
$nsisArgs += (Join-Path $PSScriptRoot 'zh-installer.nsi')

& $Makensis @nsisArgs | Out-Host
if ($LASTEXITCODE -ne 0 -or -not (Test-Path -LiteralPath $outFile)) { Fail "makensis failed ($LASTEXITCODE)." }

$installerSha = (Get-FileHash -LiteralPath $outFile -Algorithm SHA256).Hash
$report = @(
    "Installer: $outName"
    "Installer SHA256: $installerSha"
    "Installer size: $((Get-Item -LiteralPath $outFile).Length) bytes"
    "Game version: $VersionName"
    "Game exe SHA256: $sha"
    "Check code: $checkCode"
    "Source: $source"
)
Set-Content -LiteralPath "$outFile.sha256.txt" -Value $report -Encoding utf8
$report | Out-Host

[pscustomobject]@{
    Installer = $outFile; InstallerSha256 = $installerSha
    ExeSha256 = $sha; CheckCode = $checkCode; VersionName = $VersionName
}
