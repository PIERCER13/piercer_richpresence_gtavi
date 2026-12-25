param(
    [Parameter(Mandatory = $true)]
    [ValidateSet("clean", "roleplay", "full")]
    [string]$Preset
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$presetFile = Join-Path $root "config\presets\$Preset.ini"
$iniFile = Join-Path $root "piercer_richpresence_gtavi.ini"
$baseTemplate = Join-Path $root "config\piercer_richpresence_gtavi.en.ini"

if (-not (Test-Path -LiteralPath $presetFile)) {
    Write-Host "[ERROR] Preset not found: $presetFile" -ForegroundColor Red
    exit 1
}

if (-not (Test-Path -LiteralPath $iniFile)) {
    Copy-Item -LiteralPath $baseTemplate -Destination $iniFile -Force
}

function Read-IniMap([string]$path) {
    $map = [ordered]@{}
    $section = ""
    foreach ($raw in [System.IO.File]::ReadAllLines($path, [System.Text.Encoding]::UTF8)) {
        $line = $raw.Trim()
        if ($line -eq "" -or $line.StartsWith(";") -or $line.StartsWith("#")) { continue }
        if ($line.StartsWith("[") -and $line.EndsWith("]")) {
            $section = $line.Substring(1, $line.Length - 2).Trim()
            continue
        }
        $eq = $line.IndexOf("=")
        if ($eq -lt 0) { continue }
        $k = $line.Substring(0, $eq).Trim()
        $v = $line.Substring($eq + 1).Trim()
        $map["$section.$k"] = $v
    }
    return $map
}

$overrides = Read-IniMap $presetFile
$lines = [System.IO.File]::ReadAllLines($iniFile, [System.Text.Encoding]::UTF8)
$section = ""
$applied = @{}

for ($i = 0; $i -lt $lines.Count; $i++) {
    $trim = $lines[$i].Trim()
    if ($trim.StartsWith("[") -and $trim.EndsWith("]")) {
        $section = $trim.Substring(1, $trim.Length - 2).Trim()
        continue
    }
    if ($trim -eq "" -or $trim.StartsWith(";") -or $trim.StartsWith("#")) { continue }
    $eq = $lines[$i].IndexOf("=")
    if ($eq -lt 0) { continue }
    $k = $lines[$i].Substring(0, $eq).Trim()
    $fullKey = "$section.$k"
    if ($overrides.Contains($fullKey)) {
        $lines[$i] = "$k = $($overrides[$fullKey])"
        $applied[$fullKey] = $true
    }
}

# Append any missing keys from preset
$missingBySection = [ordered]@{}
foreach ($fk in $overrides.Keys) {
    if (-not $applied.ContainsKey($fk)) {
        $parts = $fk.Split(".", 2)
        if (-not $missingBySection.Contains($parts[0])) { $missingBySection[$parts[0]] = @() }
        $missingBySection[$parts[0]] += "$($parts[1]) = $($overrides[$fk])"
    }
}
$outList = New-Object System.Collections.Generic.List[string]
$outList.AddRange([string[]]$lines)
foreach ($sec in $missingBySection.Keys) {
    $outList.Add("")
    $outList.Add("[$sec]")
    foreach ($entry in $missingBySection[$sec]) { $outList.Add($entry) }
}

[System.IO.File]::WriteAllLines($iniFile, $outList.ToArray(), (New-Object System.Text.UTF8Encoding($false)))
Write-Host "[OK] Applied preset '$Preset' to piercer_richpresence_gtavi.ini (client_id preserved)." -ForegroundColor Green
