# Measures the effect warm-up in a packaged Development build (Shipping writes no log).
#   powershell -NoProfile -ExecutionPolicy Bypass -File measure-warmup.ps1 -GameDir <...\PackageDev\Windows> [-Seconds 45]
# Starts the game on the test level with fresh settings (so the first-run card shows), lets it run, closes it, and
# prints the warm-up lines of its log and how many PSOs the engine still met unprepared after the warm-up ended.
param([Parameter(Mandatory = $true)][string]$GameDir, [int]$Seconds = 45)
$saved = Join-Path $GameDir 'DarkTouch\Saved'
if (Test-Path $saved) { Remove-Item $saved -Recurse -Force }
$exe = Join-Path $GameDir 'DarkTouch.exe'
Start-Process -FilePath $exe -ArgumentList '/Game/DarkTouch/Maps/L_Graybox', '-windowed', '-ResX=1280', '-ResY=720' | Out-Null
Start-Sleep -Seconds $Seconds
# The launcher starts the real game exe (also named DarkTouch.exe) under Binaries: close every process of this build.
$procs = @(Get-Process | Where-Object { try { $_.Path -like ($GameDir + '*') } catch { $false } })
foreach ($p in $procs) { $p.CloseMainWindow() | Out-Null }
foreach ($p in $procs) { if (-not $p.WaitForExit(60000)) { Stop-Process -Id $p.Id -Force } }
$log = Get-ChildItem (Join-Path $saved 'Logs') -Filter *.log | Sort-Object LastWriteTime -Descending | Select-Object -First 1
Write-Output ("log: " + $log.FullName)
Select-String -Path $log.FullName -Pattern 'LogEffectWarmUp|Fatal error|Accessed None' | ForEach-Object { $_.Line }
$lines = Get-Content $log.FullName
$done = ($lines | Select-String 'Warm-up done').LineNumber
if ($done) {
    Write-Output ("PSOs met unprepared after the warm-up: " + @($lines[$done..($lines.Count - 1)] | Select-String 'PSOPrecacheState: Missed').Count)
} else { Write-Output 'The warm-up did not end while the game ran.' }
