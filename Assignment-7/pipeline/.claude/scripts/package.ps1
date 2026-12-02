# Packages the players' build: Windows, Shipping, compressed paks, the maps listed in DefaultGame.ini
# ([/Script/UnrealEd.ProjectPackagingSettings]), Visual C++ runtime copied next to the exe (no installer).
# Then zips it for itch.io and prints the size. The editor must be closed.
#   powershell -NoProfile -ExecutionPolicy Bypass -File .claude\scripts\package.ps1 [-OutDir <dir>] [-NoZip]
#     [-Configuration Shipping|Development] [-SkipCook]
# Development writes a log (<game>\DarkTouch\Saved\Logs) and keeps the console: for checking a build, not for players.
# -SkipCook reuses the content cooked by the previous run (only the exe is rebuilt).
# Output: <OutDir>\Windows\ (the game) and <OutDir>\DarkTouch-Windows.zip. Default OutDir: <project>\Saved\Package.
# Log of the whole run: <OutDir>\package.log
param([string]$OutDir = '', [switch]$NoZip, [ValidateSet('Shipping', 'Development')][string]$Configuration = 'Shipping', [switch]$SkipCook)
. (Join-Path $PSScriptRoot 'ue-common.ps1')
$proj = Get-UEProjectDir
$uproject = Get-UEProject $proj
if (-not $uproject) { Write-Output "No .uproject in $proj"; exit 2 }
$proj = $uproject.DirectoryName
if (Get-EditorProcess $uproject) {
    Write-Output 'The editor is open: close it with .claude\scripts\close-editor.ps1, then package again.'
    exit 3
}
$engine = Get-UEEngineDir $uproject
if (-not $engine) { Write-Output 'Unreal Engine not found.'; exit 2 }
if (-not $OutDir) { $OutDir = Join-Path $proj 'Saved\Package' }
New-Item -ItemType Directory -Force $OutDir | Out-Null
$log = Join-Path $OutDir 'package.log'
$uat = Join-Path $engine 'Engine\Build\BatchFiles\RunUAT.bat'
$appLocal = Join-Path $engine 'Engine\Binaries\ThirdParty\AppLocalDependencies'
$uatArgs = @('BuildCookRun', ('-project="' + $uproject.FullName + '"'), '-noP4', '-platform=Win64', ('-clientconfig=' + $Configuration),
    '-build', $(if ($SkipCook) { '-skipcook' } else { '-cook' }), '-stage', '-pak', '-iostore', '-compressed', '-package', '-archive',
    ('-archivedirectory="' + $OutDir + '"'), ('-applocaldirectory="' + $appLocal + '"'), '-nodebuginfo', '-utf8output', '-unattended')
Write-Output ('Packaging ' + $uproject.BaseName + " (Win64 $Configuration) ... log: " + $log)
$start = Get-Date
& cmd.exe /c ('"' + $uat + '" ' + ($uatArgs -join ' ') + ' > "' + $log + '" 2>&1')
$code = $LASTEXITCODE
$minutes = [math]::Round(((Get-Date) - $start).TotalMinutes, 1)
if ($code -ne 0) {
    Write-Output ("PACKAGE FAILED (exit $code, $minutes min). Errors:")
    Select-String -Path $log -Pattern 'Error:|error [A-Z]+[0-9]+|ERROR:' | Select-Object -Last 25 | ForEach-Object { '  ' + $_.Line.Trim() }
    exit 1
}
$game = Join-Path $OutDir 'Windows'
$exe = Get-ChildItem $game -Filter '*.exe' -File -ErrorAction SilentlyContinue | Select-Object -First 1
if (-not $exe) { Write-Output "PACKAGE FAILED: no exe in $game"; exit 1 }
$sizeMb = [math]::Round(((Get-ChildItem $game -Recurse -File | Measure-Object Length -Sum).Sum) / 1MB)
Write-Output ("PACKAGE OK in $minutes min: " + $exe.FullName + " ($sizeMb MB unzipped)")
$warnings = @(Select-String -Path $log -Pattern 'Warning:' | Where-Object { $_.Line -match 'LogCook|LogInit|Map|Asset' })
if ($warnings.Count -gt 0) {
    Write-Output ("Cook warnings: " + $warnings.Count + " (last 15):")
    $warnings | Select-Object -Last 15 | ForEach-Object { '  ' + $_.Line.Trim() }
}
if ($NoZip) { exit 0 }
$zip = Join-Path $OutDir 'DarkTouch-Windows.zip'
if (Test-Path $zip) { Remove-Item $zip -Force }
Add-Type -AssemblyName System.IO.Compression.FileSystem
[IO.Compression.ZipFile]::CreateFromDirectory($game, $zip, [IO.Compression.CompressionLevel]::Optimal, $false)
$zipMb = [math]::Round((Get-Item $zip).Length / 1MB)
Write-Output ("ZIP: $zip ($zipMb MB)")
exit 0
