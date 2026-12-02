# Runs a Python script headless in a UE project (UnrealEditor-Cmd). Editor tooling only.
#   powershell -NoProfile -ExecutionPolicy Bypass -File run_ue_python.ps1 -Script ue_smoke.py
#     [-Project <path.uproject>] [-Engine <dir>] [-ExtraArgs "..."] [-ScriptArgs "a b"]
# Default project: ../../DarkTouch.uproject. Log: %TEMP%\uepy_<script>.log
param([Parameter(Mandatory=$true)][string]$Script,
      [string]$Project = '',
      [string]$Engine = 'D:\EpicGames\UE_5.8',
      [string]$ExtraArgs = '',
      [string]$ScriptArgs = '',
      [int]$TimeoutSec = 1800)
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
if (-not $Project) { $Project = Join-Path $root '..\..\DarkTouch.uproject' }
$Project = (Resolve-Path $Project).Path
$Script = (Resolve-Path $Script).Path.Replace("\", "/")
$cmd = Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$log = Join-Path $env:TEMP ('uepy_' + [IO.Path]::GetFileNameWithoutExtension($Script) + '.log')
$exec = $Script
if ($ScriptArgs) { $exec = $Script + ' ' + $ScriptArgs }
$a = @('"' + $Project + '"', ('-ExecutePythonScript="""' + $exec + '"""'), '-unattended', '-nullrhi', '-nosplash', '-nosound', '-stdout', '-NoLogTimes', ('-abslog="' + $log + '"'))
if ($ExtraArgs) { $a += $ExtraArgs }
$p = Start-Process -FilePath $cmd -ArgumentList $a -PassThru -WindowStyle Hidden
if (-not $p.WaitForExit($TimeoutSec * 1000)) { Write-Output "Timeout after $TimeoutSec s"; exit 1 }
Write-Output "Exit $($p.ExitCode). Log: $log"
Select-String -Path $log -Pattern 'LogPython|Error:|PY_' | Select-Object -Last 80 | ForEach-Object { $_.Line }
