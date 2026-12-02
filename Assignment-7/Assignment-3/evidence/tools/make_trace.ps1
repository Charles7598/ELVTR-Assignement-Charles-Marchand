# Turns a Claude Code subagent transcript (.jsonl, from ~/.claude/projects/<project>/<session>/subagents/) into a readable
# Markdown trace: the brief the agent received, each of its messages, each tool call with its input and, right under it,
# that call's result (long ones cut). The home folder is shown as ~, the local account name and e-mail addresses removed.
# usage: powershell -NoProfile -File make_trace.ps1 -Transcript <agent-xxx.jsonl> -Out <trace.md> -Title "<run title>"
param([Parameter(Mandatory = $true)][string]$Transcript,
      [Parameter(Mandatory = $true)][string]$Out,
      [string]$Title = 'Agent run',
      [int]$MaxResult = 1500,
      [int]$MaxInput = 1500)

function Clean([string]$s) {
    if (-not $s) { return '' }
    $s = $s -replace [regex]::Escape($env:USERPROFILE), '~'
    $s = $s -replace [regex]::Escape($env:USERPROFILE.Replace('\', '/')), '~'
    $s = $s -creplace ('\b' + [regex]::Escape($env:USERNAME) + '\b'), '<user>'
    $s = $s -replace '[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}', '<email>'
    return $s
}
function Cut([string]$s, [int]$n) { if ($s.Length -le $n) { return $s }; return $s.Substring(0, $n) + "`n... (" + ($s.Length - $n) + ' more characters)' }
function Fence([string]$s) { return '```text' + "`n" + $s.Trim() + "`n" + '```' }
function ResultText($content) {
    if ($content -is [string]) { return $content }
    return ($content | Where-Object { $_.type -eq 'text' } | ForEach-Object { $_.text }) -join "`n"
}
function InputText($inp) {
    if ($inp.command) { $t = '$ ' + $inp.command; if ($inp.description) { $t = "# $($inp.description)`n" + $t }; return $t }
    $json = $inp | ConvertTo-Json -Depth 6
    foreach ($code in @("0026", "003c", "003e", "0027")) { $json = $json.Replace(([string][char]92 + 'u' + $code), [string][char][Convert]::ToInt32($code, 16)) }  # [char]92 = backslash
    return $json
}

$entries = Get-Content -LiteralPath $Transcript -Encoding UTF8 | ForEach-Object { try { $_ | ConvertFrom-Json } catch { $null } } | Where-Object { $_ }
# Results by tool call id, so each one prints under its own call even when calls run in parallel.
$results = @{}
foreach ($e in $entries) {
    if ($e.type -eq 'user' -and $e.message -and -not ($e.message.content -is [string])) {
        foreach ($part in $e.message.content) { if ($part.type -eq 'tool_result') { $results[$part.tool_use_id] = ResultText $part.content } }
    }
}
$sb = New-Object System.Text.StringBuilder
$stamped = $entries | Where-Object { $_.timestamp }
[void]$sb.AppendLine("# $Title")
[void]$sb.AppendLine('')
[void]$sb.AppendLine("Source: Claude Code subagent transcript ``$(Split-Path $Transcript -Leaf)``, $($entries.Count) entries, from $(($stamped | Select-Object -First 1).timestamp) to $(($stamped | Select-Object -Last 1).timestamp).")
[void]$sb.AppendLine('Made by `tools/make_trace.ps1`: home folder shown as `~`, local account name and e-mail addresses removed, long results cut.')
[void]$sb.AppendLine('')
$step = 0
$briefDone = $false
foreach ($e in $entries) {
    if ($e.type -eq 'user' -and $e.message -and -not $briefDone -and -not $e.isMeta) {
        $c = $e.message.content
        $text = if ($c -is [string]) { $c } else { ($c | Where-Object { $_.type -eq 'text' } | ForEach-Object { $_.text }) -join "`n" }
        if ($text.Trim()) {
            [void]$sb.AppendLine('## Brief received from the orchestrator'); [void]$sb.AppendLine(''); [void]$sb.AppendLine((Fence (Clean $text))); [void]$sb.AppendLine('')
            [void]$sb.AppendLine('## What the agent did'); [void]$sb.AppendLine('')
            $briefDone = $true
        }
    }
    elseif ($e.type -eq 'assistant' -and $e.message) {
        foreach ($part in $e.message.content) {
            if ($part.type -eq 'text' -and $part.text.Trim()) {
                [void]$sb.AppendLine('**Agent:** ' + (Clean $part.text).Trim()); [void]$sb.AppendLine('')
            }
            elseif ($part.type -eq 'tool_use') {
                $step++
                [void]$sb.AppendLine("### Step $step : $($part.name)"); [void]$sb.AppendLine('')
                [void]$sb.AppendLine((Fence (Cut (Clean (InputText $part.input)) $MaxInput))); [void]$sb.AppendLine('')
                if ($results.ContainsKey($part.id)) {
                    [void]$sb.AppendLine('Result:'); [void]$sb.AppendLine((Fence (Cut (Clean $results[$part.id]) $MaxResult))); [void]$sb.AppendLine('')
                }
            }
        }
    }
}
[System.IO.File]::WriteAllText($Out, $sb.ToString(), (New-Object System.Text.UTF8Encoding($false)))
"trace: $step tool calls -> $Out"
