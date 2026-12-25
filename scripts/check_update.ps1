param(
    [string]$CurrentVersion = "1.0.0",
    [string]$Repo = "PIERCER13/piercer_richpresence_gtavi"
)

try {
    $url = "https://api.github.com/repos/$Repo/releases/latest"
    $rel = Invoke-RestMethod -Uri $url -Headers @{ "User-Agent" = "piercer_richpresence_gtavi" } -TimeoutSec 6
    $latest = ($rel.tag_name -replace '^v', '').Trim()
    if (-not $latest) {
        Write-Host "[INFO] No releases published yet for $Repo." -ForegroundColor Gray
        exit 0
    }
    if ($latest -ne $CurrentVersion) {
        Write-Host "[UPDATE] New version available: v$latest (you have v$CurrentVersion)" -ForegroundColor Yellow
        Write-Host "         $($rel.html_url)" -ForegroundColor Cyan
    } else {
        Write-Host "[OK] Up to date (v$CurrentVersion)." -ForegroundColor Green
    }
} catch {
    Write-Host "[INFO] Could not check updates right now ($($_.Exception.Message))." -ForegroundColor Gray
}
