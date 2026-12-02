# Closes this project's editor the normal way (like clicking X), never by force.
# First, through the MCP: stops Play In Editor if it runs (never save during PIE), then saves every unsaved asset,
# so the editor does not stop on its "save changes?" prompt (designer, 2026-11-11: the agents must handle it alone).
#   powershell -NoProfile -ExecutionPolicy Bypass -File .claude\scripts\close-editor.ps1 [-NoSave]
# -NoSave skips the save (the editor may then ask the designer).
param([switch]$NoSave)
. (Join-Path $PSScriptRoot 'ue-common.ps1')
$proj = Get-UEProjectDir
$uproject = Get-UEProject $proj
if (-not $uproject) { Write-Output "No .uproject in $proj"; exit 2 }
$proj = $uproject.DirectoryName   # Saved, Source, Plugins are next to the .uproject
$p = Get-EditorProcess $uproject
if (-not $p) { Write-Output 'Editor already closed.'; exit 0 }

if (-not $NoSave) {
    $url = Get-McpUrl $proj
    if (Test-McpUp $url) {
        $null = Invoke-McpTool $url 'EditorToolset.EditorAppToolset.StopPIE' '{}' 30
        Start-Sleep -Seconds 2
        $saved = Invoke-McpTool $url 'editor_toolset.toolsets.asset.AssetTools.save_assets' '{"asset_paths":[]}' 300
        if ($saved -and $saved -match 'returnValue\W*:\s*true') { Write-Output 'Saved all unsaved assets.' }
        elseif ($saved) { Write-Output ('Save all returned: ' + $saved.Substring(0, [Math]::Min(300, $saved.Length))) }
        else { Write-Output 'Save all through the MCP failed (no answer): the editor may ask to save.' }
    } else {
        Write-Output 'MCP not reachable: could not save first, the editor may ask to save.'
    }
}

$proc = Get-Process -Id $p.ProcessId -ErrorAction SilentlyContinue
if ($proc) { $null = $proc.CloseMainWindow() }
for ($i = 0; $i -lt 60; $i++) {
    Start-Sleep -Seconds 1
    if (-not (Get-Process -Id $p.ProcessId -ErrorAction SilentlyContinue)) { Write-Output 'Editor closed.'; exit 0 }
}
Write-Output 'The editor is still open after 60 s: it is probably asking to save changes that the MCP save did not cover. Ask the designer. Never kill the editor.'
exit 1
