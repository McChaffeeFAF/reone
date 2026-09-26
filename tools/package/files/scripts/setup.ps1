# First-run setup: find the KotOR and KotOR II installs and write reone.cfg.
# It only reads the game folders; it never writes to them.
param([switch]$NoDialog)
$Root = Split-Path -Parent $PSScriptRoot
$Config = Join-Path $Root "reone.cfg"
$Defaults = Join-Path $Root "coop-defaults.cfg"

function Get-SteamLibraries {
    $libs = @()
    foreach ($steam in @("${env:ProgramFiles(x86)}\Steam", "$env:ProgramFiles\Steam")) {
        if (-not (Test-Path $steam)) { continue }
        $libs += (Join-Path $steam "steamapps\common")
        $vdf = Join-Path $steam "steamapps\libraryfolders.vdf"
        if (Test-Path $vdf) {
            foreach ($m in [regex]::Matches((Get-Content $vdf -Raw), '"path"\s+"([^"]+)"')) {
                $libs += (Join-Path ($m.Groups[1].Value -replace '\\\\', '\') "steamapps\common")
            }
        }
    }
    return $libs | Select-Object -Unique
}

function Test-Install([string]$Path, [string]$Exe) {
    return $Path -and (Test-Path (Join-Path $Path "chitin.key")) -and (Test-Path (Join-Path $Path $Exe))
}

function Find-Install([string[]]$Names, [string]$Exe) {
    foreach ($lib in Get-SteamLibraries) {
        foreach ($name in $Names) {
            $p = Join-Path $lib $name
            if (Test-Install $p $Exe) { return $p }
        }
    }
    return $null
}

function Ask-Folder([string]$Title, [string]$Exe, [string]$Suggested) {
    while ($true) {
        $answer = $null
        if ($Suggested) {
            Write-Host "$Title found at: $Suggested"
            $yes = Read-Host "Use it? [Y/n]"
            if ($yes -eq "" -or $yes -match '^[Yy]') { return $Suggested }
        }
        if (-not $NoDialog) {
            try {
                Add-Type -AssemblyName System.Windows.Forms
                $dialog = New-Object System.Windows.Forms.FolderBrowserDialog
                $dialog.Description = "Select your $Title install folder (the one with $Exe)"
                if ($dialog.ShowDialog() -eq [System.Windows.Forms.DialogResult]::OK) { $answer = $dialog.SelectedPath }
            } catch { $answer = $null }
        }
        if (-not $answer) { $answer = Read-Host "Path of your $Title folder (with $Exe)" }
        $answer = $answer.Trim('"', ' ')
        if (Test-Install $answer $Exe) { return $answer }
        Write-Host "That folder has no chitin.key and $Exe. Try again." -ForegroundColor Yellow
        $Suggested = $null
    }
}

Write-Host "KotOR co-op test build: setup" -ForegroundColor Cyan
$k1 = Ask-Folder "Knights of the Old Republic" "swkotor.exe" (Find-Install @("swkotor", "Star Wars Knights of the Old Republic") "swkotor.exe")
$k2 = Ask-Folder "Knights of the Old Republic II" "swkotor2.exe" (Find-Install @("Knights of the Old Republic II", "swkotor2") "swkotor2.exe")
$name = ""
while (-not $name) {
    $name = (Read-Host "Your name in co-op (what other players see)").Trim()
    $name = ($name -replace '[^\w \-\.]', '')
    if ($name.Length -gt 24) { $name = $name.Substring(0, 24) }
}
$hud = Read-Host "HUD style: k2 (KotOR II look) or k1 [k2]"
if ($hud -ne "k1") { $hud = "k2" }

$lines = @("game=$k1", "k2game=$k2", "hud=$hud", "coop-name=$name")
if (Test-Path $Defaults) {
    # The co-op service address the developer set for this build.
    $lines += Get-Content $Defaults | Where-Object { $_ -match '^\s*coop-server\s*=\s*\S' }
}
Set-Content -Path $Config -Value $lines -Encoding ascii
Write-Host "Saved $Config" -ForegroundColor Green
if (-not ($lines -match '^\s*coop-server')) {
    Write-Host "Note: this build has no co-op service address, so join codes will not work (ip:port joins still do)." -ForegroundColor Yellow
}
