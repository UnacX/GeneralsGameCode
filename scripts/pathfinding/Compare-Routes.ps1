# Compares pathtest.csv files and draws the routes.
# Example: .\Compare-Routes.ps1 -Out C:\out before=before.csv after=after.csv
param(
	[Parameter(Mandatory=$true)][string]$Out,
	[Parameter(Mandatory=$true, ValueFromRemainingArguments=$true)][string[]]$Runs
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$inv = [Globalization.CultureInfo]::InvariantCulture
$STOPPED = 0.1   # velocity per logic frame below which the vehicle counts as standing

$data = @()
foreach ($run in $Runs) {
	$name, $file = $run -split '=', 2
	$frames = @(); $legs = @(); $buildings = @(); $targets = @(); $complete = $false
	foreach ($line in Get-Content $file) {
		$f = $line -split ','
		switch ($f[0]) {
			'frame' { $frames += ,@($f[1], [int]$f[2], [double]::Parse($f[4],$inv), [double]::Parse($f[5],$inv), [double]::Parse($f[7],$inv)) }
			'leg' { $legs += ,@($f[1], [int]$f[2], [int]$f[3], [double]::Parse($f[4],$inv), $f[5]) }
			'building' { $buildings += ,@([double]::Parse($f[1],$inv), [double]::Parse($f[2],$inv)) }
			'target' { $targets += ,@([double]::Parse($f[2],$inv), [double]::Parse($f[3],$inv)) }
			'missing' { Write-Warning "$name : unit not found: $($f[1])" }
			'end' { $complete = $true }
		}
	}
	if (-not $complete) { Write-Warning "$name : the test did not finish" }
	$data += ,@{ Name = $name; Frames = $frames; Legs = $legs; Buildings = $buildings; Targets = $targets }
}

# Table: 30 logic frames are one game second.
$table = @('| Vehicle | Version | Time (s) | Standing still (s) | Legs not finished |', '|---|---|---|---|---|')
$units = $data[0].Legs | ForEach-Object { $_[0] } | Select-Object -Unique
foreach ($unit in $units) {
	foreach ($d in $data) {
		$legs = @($d.Legs | Where-Object { $_[0] -eq $unit })
		$time = ($legs | ForEach-Object { $_[2] } | Measure-Object -Sum).Sum / 30.0
		$still = @($d.Frames | Where-Object { $_[0] -eq $unit -and $_[4] -lt $STOPPED }).Count / 30.0
		$bad = @($legs | Where-Object { $_[4] -ne 'arrived' -or $_[3] -gt 40 }).Count
		$table += "| $unit | $($d.Name) | $($time.ToString('0.0',$inv)) | $($still.ToString('0.0',$inv)) | $bad |"
	}
}
New-Item -ItemType Directory -Force $Out | Out-Null
$table | Set-Content (Join-Path $Out 'results.md')
$table

# One picture per vehicle, all versions on top of each other.
$colors = @([Drawing.Color]::Red, [Drawing.Color]::Blue, [Drawing.Color]::Green, [Drawing.Color]::Orange)
foreach ($unit in $units) {
	$pts = @()
	foreach ($d in $data) { $pts += $d.Frames | Where-Object { $_[0] -eq $unit } | ForEach-Object { ,@($_[2], $_[3]) } }
	$pts += $data[0].Buildings; $pts += $data[0].Targets
	$xs = $pts | ForEach-Object { $_[0] } | Measure-Object -Minimum -Maximum
	$ys = $pts | ForEach-Object { $_[1] } | Measure-Object -Minimum -Maximum
	$scale = 900.0 / [Math]::Max($xs.Maximum - $xs.Minimum, $ys.Maximum - $ys.Minimum)
	$bmp = New-Object Drawing.Bitmap 1000, 1000
	$g = [Drawing.Graphics]::FromImage($bmp)
	$g.SmoothingMode = 'AntiAlias'
	$g.Clear([Drawing.Color]::White)
	$font = New-Object Drawing.Font 'Segoe UI', 14
	$px = { param($x, $y) New-Object Drawing.PointF ([single](50 + ($x - $xs.Minimum) * $scale)), ([single](950 - ($y - $ys.Minimum) * $scale)) }
	foreach ($b in $data[0].Buildings) { $p = & $px $b[0] $b[1]; $g.FillRectangle([Drawing.Brushes]::Gray, $p.X - 20, $p.Y - 20, 40, 40) }
	for ($t = 0; $t -lt $data[0].Targets.Count; $t++) {
		$p = & $px $data[0].Targets[$t][0] $data[0].Targets[$t][1]
		$g.DrawEllipse([Drawing.Pens]::Black, $p.X - 8, $p.Y - 8, 16, 16)
		$g.DrawString("$($t + 1)", $font, [Drawing.Brushes]::Black, $p.X + 8, $p.Y - 8)
	}
	$i = 0
	foreach ($d in $data) {
		$pen = New-Object Drawing.Pen $colors[$i % 4], 2
		$line = @($d.Frames | Where-Object { $_[0] -eq $unit } | ForEach-Object { & $px $_[2] $_[3] })
		if ($line.Count -gt 1) { $g.DrawLines($pen, [Drawing.PointF[]]$line) }
		$brush = New-Object Drawing.SolidBrush $colors[$i % 4]
		$g.DrawString($d.Name, $font, $brush, 10, 30 + 26 * $i)
		$i++
	}
	$g.DrawString($unit, $font, [Drawing.Brushes]::Black, 10, 4)
	$g.Dispose()
	$bmp.Save((Join-Path (Resolve-Path $Out) "$unit.png"), [Drawing.Imaging.ImageFormat]::Png)
	$bmp.Dispose()
}
