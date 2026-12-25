param(
    [ValidateSet("toggle", "on", "off", "status")]
    [string]$Action = "toggle"
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$exe = Join-Path $root "build\simulator.exe"
$ini = Join-Path $root "piercer_richpresence_gtavi.ini"
$startupDir = [Environment]::GetFolderPath("Startup")
$lnkPath = Join-Path $startupDir "piercer_richpresence_gtavi.lnk"
$exists = Test-Path -LiteralPath $lnkPath

function Set-StartupOn {
    if (-not (Test-Path -LiteralPath $exe)) {
        Write-Host "[ERROR] build\simulator.exe not found. Run scripts\build.bat first." -ForegroundColor Red
        exit 1
    }
    $ws = New-Object -ComObject WScript.Shell
    $sc = $ws.CreateShortcut($lnkPath)
    $sc.TargetPath = $exe
    $sc.Arguments = "`"$ini`" --tray"
    $sc.WorkingDirectory = $root
    $sc.Description = "GTA VI Discord Rich Presence (Simulator - System Tray)"
    $sc.Save()
    Write-Host "[OK] Auto-start enabled (starts in System Tray with Windows)." -ForegroundColor Green
}

function Set-StartupOff {
    if (Test-Path -LiteralPath $lnkPath) {
        Remove-Item -LiteralPath $lnkPath -Force
    }
    Write-Host "[OK] Auto-start disabled." -ForegroundColor Yellow
}

switch ($Action) {
    "status" {
        if ($exists) { Write-Host "[INFO] Auto-start: ON ($lnkPath)" -ForegroundColor Green }
        else { Write-Host "[INFO] Auto-start: OFF" -ForegroundColor Gray }
    }
    "on" { Set-StartupOn }
    "off" { Set-StartupOff }
    "toggle" {
        if ($exists) { Set-StartupOff } else { Set-StartupOn }
    }
}
