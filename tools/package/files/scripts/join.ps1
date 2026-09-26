# Join a co-op game with the host's code (or ip:port).
param([string]$Code)
. (Join-Path $PSScriptRoot "common.ps1")
Test-Setup
if (-not $Code) { $Code = Read-Host "Join code from your host (e.g. K7QM-4TXR)" }
$Code = ($Code -replace '[^A-Za-z0-9\-\.:]', '').Trim()
$record = Get-RecordPath "join"
if ($Code) {
    Write-Host "Joining $Code ..."
    Start-Engine @("--join", $Code, "--coop-record", $record)
} else {
    Write-Host "No code: starting the game; use Co-op > Join a game on the main menu."
    Start-Engine @("--coop-record", $record)
}
