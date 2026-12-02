# Re-checks the evidence in this folder from the files alone (no Unreal, no login, no network).
# usage (from this folder): powershell -NoProfile -ExecutionPolicy Bypass -File check.ps1
# Expected last line: "N/N checks passed".
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$pass = 0; $total = 0
function Check([string]$what, [bool]$ok) {
    $script:total++
    if ($ok) { $script:pass++; Write-Output "ok   $what" } else { Write-Output "FAIL $what" }
}
function Rows([string]$path) {
    $text = [IO.File]::ReadAllText($path, [Text.Encoding]::UTF8)
    return ,@($text -split "`r`n" | Where-Object { $_ -ne '' })
}

# --- Run 3: the Sound Designer's tracker update
$run = Join-Path $here 'run-3-sound-designer'
$beforePath = Join-Path $run 'inputs\sons.before.csv'
$afterPath = Join-Path $run 'outputs\sons.after.csv'
$before = Rows $beforePath
$after = Rows $afterPath
Check 'run 3: input snapshot has 44 lines (header + 43 rows)' ($before.Count -eq 44)
Check 'run 3: output has 62 lines (18 rows added)' ($after.Count -eq 62)
$same = $true; for ($i = 0; $i -lt $before.Count; $i++) { if ($before[$i] -ne $after[$i]) { $same = $false } }
Check 'run 3: the 44 existing lines are unchanged' $same
$added = @($after | Select-Object -Skip $before.Count)
$ids = @($added | ForEach-Object { $_.Split(';')[0] })
$expected = @(44..61 | ForEach-Object { 'SND-{0:D3}' -f $_ })
Check 'run 3: new rows are SND-044 to SND-061, in order' ((Compare-Object $ids $expected -SyncWindow 0) -eq $null)
Check 'run 3: every row has 15 fields' (@($after | Where-Object { $_.Split(';').Count -ne 15 }).Count -eq 0)
Check 'run 3: every new row is "À générer" and dated 2026-11-16' (@($added | Where-Object { $f = $_.Split(';'); $f[12] -ne 'À générer' -or $f[14] -ne '2026-11-16' }).Count -eq 0)
$bytes = [IO.File]::ReadAllBytes($afterPath)
Check 'run 3: BOM and CRLF kept' ($bytes[0] -eq 0xEF -and -not ([regex]::IsMatch([Text.Encoding]::UTF8.GetString($bytes), '(?<!\r)\n')))
Check 'run 3: the trace shows the brief and the tool calls' ((Select-String -Path (Join-Path $run 'trace.md') -Pattern '^### Step ' | Measure-Object).Count -ge 1 -and (Select-String -Path (Join-Path $run 'trace.md') -Pattern 'Brief received' -Quiet))

# --- Runs 1 and 2: the Machine Coordinator hand-overs
foreach ($r in 'run-1-machine-coordinator', 'run-2-machine-coordinator') {
    $trace = Join-Path $here "$r\trace.md"
    Check "${r}: trace has a brief and at least one git step" ((Select-String -Path $trace -Pattern 'Brief received' -Quiet) -and (Select-String -Path $trace -Pattern '\bgit\b' -Quiet))
}

# --- The external board, pulled in
$tiers = @(Get-ChildItem (Join-Path $here 'boards\rank-odds\tiers') -Filter *.json)
Check 'board: 20 Rank Odds tiers' ($tiers.Count -eq 20)
$sums = @($tiers | ForEach-Object { $j = Get-Content $_.FullName -Raw | ConvertFrom-Json; $d = if ($j.data) { $j.data } else { $j }; [int]$d.shadow + [int]$d.asset + [int]$d.ace + [int]$d.general })
Check 'board: each tier''s rank odds add up to 100 %' (@($sums | Where-Object { $_ -ne 100 }).Count -eq 0)
$spirit = Get-Content (Join-Path $here 'boards\rank-odds\economy\spirit.json') -Raw | ConvertFrom-Json
Check 'board: the Spirit economy document is there' ($spirit -ne $null)

# --- No private data left in the traces
$leak = @(Get-ChildItem $here -Recurse -Filter trace.md | Select-String -Pattern '@gmail\.com|C:\\Users\\' )
Check 'traces: no e-mail address or home folder' ($leak.Count -eq 0)

Write-Output "$pass/$total checks passed"
if ($pass -ne $total) { exit 1 }
