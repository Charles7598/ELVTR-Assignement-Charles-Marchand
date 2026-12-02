# Copies the AI pipeline of Dark Touch (no game content) into a separate folder that becomes the public repository
# (Assignment 7, inbox W2-PROD-02). The game repository stays private: Content/ holds licensed assets (Mixamo, W1-ANIM-41).
#   powershell -NoProfile -ExecutionPolicy Bypass -File .claude\scripts\export-pipeline.ps1 [-OutDir <dir>]
# Default OutDir: a folder "darktouch-ai-pipeline" next to this repository. The folder's own .git (if any) is kept;
# everything else in it is replaced. Only files git tracks or would track (not ignored) are copied.
# Checks after the copy (exit 1 if one fails): no Unreal asset, mesh, archive or audio file, no file over 50 MB,
# no API key or token pattern, no e-mail address, no absolute user path in text files.
param([string]$OutDir = '')
$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
if (-not $OutDir) { $OutDir = Join-Path (Split-Path $repo -Parent) 'darktouch-ai-pipeline' }

# What the pipeline is made of (paths relative to the repository root).
$include = @(
    'CLAUDE.md', 'HANDOFF.md', 'plan.md',
    '.claude/agents', '.claude/hooks', '.claude/scripts', '.claude/settings.json',
    'review/index.html', 'review/inbox.js', 'review/decisions.md', 'review/review-desk.agent.md', 'review/sons.csv',
    'review/prompts', 'review/proposals', 'review/concepts',
    'Agentic Documentation',
    'Assignment-3', 'Assignment-4', 'Assignment-5', 'Assignment-6', 'Assignment-7',
    'UE5 Project/DarkTouch.uproject', 'UE5 Project/Config', 'UE5 Project/Source', 'UE5 Project/Tools',
    'UE5 Project/Plugins/GameSystems/GameSystems.uplugin', 'UE5 Project/Plugins/GameSystems/Source'
)
# Never copied: engine binaries and caches, Unreal assets, meshes, archives, audio (third-party sound libraries),
# the machine-local Claude settings and reminders.
$forbiddenExt = @('.uasset', '.umap', '.fbx', '.obj', '.glb', '.blend', '.zip', '.7z', '.mp3', '.wav', '.ogg', '.flac',
    '.pyc', '.pdb', '.dll', '.lib', '.exp', '.exe', '.lnk', '.old')
$forbiddenPath = '(^|/)(Binaries|Intermediate|Saved|DerivedDataCache|__pycache__)/|settings\.local\.json$|machines\.txt$|/reminders/'
$maxBytes = 50MB

Push-Location $repo
try {
    $files = @(git -c core.quotepath=off ls-files --cached --others --exclude-standard -- $include)
} finally { Pop-Location }
$selected = New-Object System.Collections.Generic.List[string]
$skipped = New-Object System.Collections.Generic.List[string]
foreach ($rel in $files) {
    $full = Join-Path $repo $rel
    if (-not (Test-Path -LiteralPath $full -PathType Leaf)) { continue }   # deleted but still in the index
    $ext = [IO.Path]::GetExtension($rel).ToLowerInvariant()
    $size = (Get-Item -LiteralPath $full).Length
    if ($forbiddenExt -contains $ext -or $rel -match $forbiddenPath -or $size -gt $maxBytes) {
        $skipped.Add(('{0}  ({1:N1} MB)' -f $rel, ($size / 1MB))); continue
    }
    $selected.Add($rel)
}

# Fresh copy, keeping the target's own git history.
New-Item -ItemType Directory -Force $OutDir | Out-Null
Get-ChildItem -LiteralPath $OutDir -Force | Where-Object { $_.Name -ne '.git' } | Remove-Item -Recurse -Force
foreach ($rel in $selected) {
    $dest = Join-Path $OutDir $rel
    New-Item -ItemType Directory -Force (Split-Path $dest -Parent) | Out-Null
    Copy-Item -LiteralPath (Join-Path $repo $rel) -Destination $dest
}
# The designer's Windows user folder (in the canon and in the recorded runs that quote it) becomes %USERPROFILE%.
$userPath = 'C:\\\\?Users\\\\?' + [regex]::Escape($env:USERNAME) + '|C:/Users/' + [regex]::Escape($env:USERNAME)
$textExt = @('.md', '.txt', '.ps1', '.py', '.sh', '.cs', '.h', '.cpp', '.ini', '.json', '.js', '.html', '.csv', '.uproject', '.uplugin', '.mmd', '.svg', '.diff')
$redacted = 0
foreach ($rel in $selected) {
    $dest = Join-Path $OutDir $rel
    if ($textExt -notcontains [IO.Path]::GetExtension($rel).ToLowerInvariant()) { continue }
    $bytes = [IO.File]::ReadAllBytes($dest)
    $text = [Text.Encoding]::UTF8.GetString($bytes)
    if ($text -notmatch $userPath) { continue }
    $text = [regex]::Replace($text, $userPath, '%USERPROFILE%')
    $bom = $bytes.Length -ge 3 -and $bytes[0] -eq 0xEF -and $bytes[1] -eq 0xBB -and $bytes[2] -eq 0xBF
    [IO.File]::WriteAllText($dest, $text.TrimStart([char]0xFEFF), (New-Object Text.UTF8Encoding $bom))
    $redacted++
}
$readme = Join-Path $repo 'Assignment-7\pipeline-repo\README.md'
if (Test-Path $readme) { Copy-Item $readme (Join-Path $OutDir 'README.md') -Force }
$gitignore = Join-Path $repo 'Assignment-7\pipeline-repo\gitignore.txt'
if (Test-Path $gitignore) { Copy-Item $gitignore (Join-Path $OutDir '.gitignore') -Force }

# Checks on what landed in the folder.
$problems = New-Object System.Collections.Generic.List[string]
$secret = 'sk-ant-[A-Za-z0-9_-]{10,}|sk-[A-Za-z0-9]{32,}|ghp_[A-Za-z0-9]{20,}|xi-api-key\s*[:=]|AKIA[0-9A-Z]{16}|-----BEGIN [A-Z ]*PRIVATE KEY'
$email = '[A-Za-z0-9._%+-]+@(gmail|hotmail|outlook|yahoo|icloud)\.[a-z]{2,}'
$out = Get-ChildItem -LiteralPath $OutDir -Recurse -File -Force | Where-Object { $_.FullName -notmatch '[\\/]\.git[\\/]' }
foreach ($f in $out) {
    $rel = $f.FullName.Substring($OutDir.Length).TrimStart('\', '/').Replace('\', '/')
    if ($forbiddenExt -contains $f.Extension.ToLowerInvariant()) { $problems.Add("forbidden type: $rel") }
    if ($f.Length -gt $maxBytes) { $problems.Add("over 50 MB: $rel") }
    if ($textExt -contains $f.Extension.ToLowerInvariant()) {
        $hit = Select-String -LiteralPath $f.FullName -Pattern $secret -List -CaseSensitive   # keys are case-exact; base64 images match otherwise
        if ($hit) { $problems.Add("secret pattern: ${rel}:$($hit.LineNumber)") }
        $hit = Select-String -LiteralPath $f.FullName -Pattern $email -List
        if ($hit -and $hit.Line -notmatch 'Pattern|leak') { $problems.Add("e-mail address: ${rel}:$($hit.LineNumber)") }
        $hit = Select-String -LiteralPath $f.FullName -Pattern $userPath -List
        if ($hit) { $problems.Add("user path: ${rel}:$($hit.LineNumber)") }
    }
}
$totalMb = [math]::Round((($out | Measure-Object Length -Sum).Sum) / 1MB, 1)
$manifest = @("Exported from the Dark Touch repository on $(Get-Date -Format 'yyyy-MM-dd HH:mm') by .claude/scripts/export-pipeline.ps1",
    "$($selected.Count) files, $totalMb MB.", '', 'Left out (licensed assets, binaries, audio, machine-local files, over 50 MB):') + ($skipped | ForEach-Object { '  ' + $_ })
Set-Content -LiteralPath (Join-Path $OutDir 'EXPORT-MANIFEST.txt') -Value $manifest -Encoding UTF8

Write-Output ("Exported $($selected.Count) files ($totalMb MB) to $OutDir; left out $($skipped.Count); user folder replaced in $redacted file(s).")
if ($problems.Count -gt 0) {
    Write-Output ("CHECKS FAILED ($($problems.Count)):")
    $problems | Select-Object -First 40 | ForEach-Object { '  ' + $_ }
    exit 1
}
Write-Output 'CHECKS OK: no asset, mesh, archive, audio, secret, e-mail address or user path.'
exit 0
