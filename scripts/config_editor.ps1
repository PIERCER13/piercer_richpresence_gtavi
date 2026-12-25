Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing

$root = Split-Path -Parent $PSScriptRoot
$iniPath = Join-Path $root "piercer_richpresence_gtavi.ini"
$baseTemplate = Join-Path $root "config\piercer_richpresence_gtavi.en.ini"
if (-not (Test-Path -LiteralPath $iniPath)) {
    Copy-Item -LiteralPath $baseTemplate -Destination $iniPath -Force
}

function Read-Ini([string]$path) {
    $map = @{}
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
        $map["$section." + $line.Substring(0, $eq).Trim()] = $line.Substring($eq + 1).Trim()
    }
    return $map
}

function Write-IniUpdates([string]$path, [hashtable]$updates) {
    $lines = [System.IO.File]::ReadAllLines($path, [System.Text.Encoding]::UTF8)
    $section = ""
    $done = @{}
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
        $fk = "$section.$k"
        if ($updates.ContainsKey($fk)) {
            $lines[$i] = "$k = $($updates[$fk])"
            $done[$fk] = $true
        }
    }
    $out = New-Object System.Collections.Generic.List[string]
    $out.AddRange([string[]]$lines)
    $missing = @{}
    foreach ($fk in $updates.Keys) {
        if (-not $done.ContainsKey($fk)) {
            $p = $fk.Split(".", 2)
            if (-not $missing.ContainsKey($p[0])) { $missing[$p[0]] = @() }
            $missing[$p[0]] += "$($p[1]) = $($updates[$fk])"
        }
    }
    foreach ($sec in $missing.Keys) {
        $out.Add("")
        $out.Add("[$sec]")
        foreach ($e in $missing[$sec]) { $out.Add($e) }
    }
    [System.IO.File]::WriteAllLines($path, $out.ToArray(), (New-Object System.Text.UTF8Encoding($false)))
}

$cfg = Read-Ini $iniPath
function Get-Val($k, $def = "") { if ($cfg.ContainsKey($k)) { return $cfg[$k] } else { return $def } }

$form = New-Object System.Windows.Forms.Form
$form.Text = "piercer_richpresence_gtavi — Config Editor"
$form.Size = New-Object System.Drawing.Size(640, 625)
$form.StartPosition = "CenterScreen"
$form.BackColor = [System.Drawing.Color]::FromArgb(24, 24, 28)
$form.ForeColor = [System.Drawing.Color]::White
$form.Font = New-Object System.Drawing.Font("Segoe UI", 9)

function Add-Field($y, $labelText, $value) {
    $lbl = New-Object System.Windows.Forms.Label
    $lbl.Text = $labelText
    $lbl.Location = New-Object System.Drawing.Point(20, ($y + 3))
    $lbl.Size = New-Object System.Drawing.Size(145, 22)
    $lbl.ForeColor = [System.Drawing.Color]::FromArgb(200, 200, 210)
    $form.Controls.Add($lbl)

    $tb = New-Object System.Windows.Forms.TextBox
    $tb.Text = $value
    $tb.Location = New-Object System.Drawing.Point(170, $y)
    $tb.Size = New-Object System.Drawing.Size(430, 24)
    $tb.BackColor = [System.Drawing.Color]::FromArgb(36, 36, 44)
    $tb.ForeColor = [System.Drawing.Color]::White
    $tb.BorderStyle = "FixedSingle"
    $form.Controls.Add($tb)
    return $tb
}

$tbClient = Add-Field 20 "Client ID (optional)" (Get-Val "discord.client_id")
$lblLang = New-Object System.Windows.Forms.Label
$lblLang.Text = "Language"
$lblLang.Location = New-Object System.Drawing.Point(20, 57)
$lblLang.Size = New-Object System.Drawing.Size(145, 22)
$lblLang.ForeColor = [System.Drawing.Color]::FromArgb(200, 200, 210)
$form.Controls.Add($lblLang)
$cbLang = New-Object System.Windows.Forms.ComboBox
$cbLang.DropDownStyle = "DropDownList"
$cbLang.Location = New-Object System.Drawing.Point(170, 54)
$cbLang.Size = New-Object System.Drawing.Size(160, 24)
$cbLang.BackColor = [System.Drawing.Color]::FromArgb(36, 36, 44)
$cbLang.ForeColor = [System.Drawing.Color]::White
[void]$cbLang.Items.AddRange(@("auto", "en", "pt-BR", "es", "fr", "de", "it", "pl", "ru"))
$curLang = Get-Val "general.language" "auto"
if ($cbLang.Items.Contains($curLang)) { $cbLang.SelectedItem = $curLang } else { $cbLang.SelectedIndex = 0 }
$form.Controls.Add($cbLang)

$tbDetails = Add-Field 88 "Details line" (Get-Val "text.details" "{character} · {zone}")
$tbState = Add-Field 122 "State line" (Get-Val "text.state" "{profile} · {wanted}")
$tbHover = Add-Field 156 "Logo hover text" (Get-Val "images.logo_text" "Grand Theft Auto VI")
$tbLogoUrl = Add-Field 190 "Click URL (logo/text)" (Get-Val "images.logo_url" "https://discord.gg/framezerodevelopment")
$tbBtn1L = Add-Field 224 "Button 1 label" (Get-Val "buttons.label_1" "Discord")
$tbBtn1U = Add-Field 258 "Button 1 URL" (Get-Val "buttons.url_1" "https://discord.gg/framezerodevelopment")
$tbBtn2L = Add-Field 292 "Button 2 label" (Get-Val "buttons.label_2" "Site")
$tbBtn2U = Add-Field 326 "Button 2 URL" (Get-Val "buttons.url_2" "https://framezero.store")

$chkZone = New-Object System.Windows.Forms.CheckBox
$chkZone.Text = "Zone"; $chkZone.Location = New-Object System.Drawing.Point(20, 366); $chkZone.Size = New-Object System.Drawing.Size(75, 24)
$chkZone.Checked = (Get-Val "show.zone" "1") -eq "1"; $form.Controls.Add($chkZone)

$chkWanted = New-Object System.Windows.Forms.CheckBox
$chkWanted.Text = "Wanted"; $chkWanted.Location = New-Object System.Drawing.Point(105, 366); $chkWanted.Size = New-Object System.Drawing.Size(85, 24)
$chkWanted.Checked = (Get-Val "show.wanted" "1") -eq "1"; $form.Controls.Add($chkWanted)

$chkProfile = New-Object System.Windows.Forms.CheckBox
$chkProfile.Text = "Profile"; $chkProfile.Location = New-Object System.Drawing.Point(200, 366); $chkProfile.Size = New-Object System.Drawing.Size(80, 24)
$chkProfile.Checked = (Get-Val "show.profile" "1") -eq "1"; $form.Controls.Add($chkProfile)

$chkTime = New-Object System.Windows.Forms.CheckBox
$chkTime.Text = "Clock {time}"; $chkTime.Location = New-Object System.Drawing.Point(290, 366); $chkTime.Size = New-Object System.Drawing.Size(110, 24)
$chkTime.Checked = (Get-Val "show.time" "1") -eq "1"; $form.Controls.Add($chkTime)

$chkElapsed = New-Object System.Windows.Forms.CheckBox
$chkElapsed.Text = "Elapsed timer"; $chkElapsed.Location = New-Object System.Drawing.Point(410, 366); $chkElapsed.Size = New-Object System.Drawing.Size(120, 24)
$chkElapsed.Checked = (Get-Val "show.elapsed" "1") -eq "1"; $form.Controls.Add($chkElapsed)

# Live Discord Card Preview
$previewBox = New-Object System.Windows.Forms.Panel
$previewBox.Location = New-Object System.Drawing.Point(20, 404)
$previewBox.Size = New-Object System.Drawing.Size(580, 118)
$previewBox.BackColor = [System.Drawing.Color]::FromArgb(18, 19, 24)
$previewBox.BorderStyle = "FixedSingle"
$form.Controls.Add($previewBox)

$pvTitle = New-Object System.Windows.Forms.Label
$pvTitle.Text = "Grand Theft Auto VI"
$pvTitle.Font = New-Object System.Drawing.Font("Segoe UI", 10, [System.Drawing.FontStyle]::Bold)
$pvTitle.Location = New-Object System.Drawing.Point(16, 12)
$pvTitle.Size = New-Object System.Drawing.Size(540, 22)
$previewBox.Controls.Add($pvTitle)

$pvDetails = New-Object System.Windows.Forms.Label
$pvDetails.Location = New-Object System.Drawing.Point(16, 36)
$pvDetails.Size = New-Object System.Drawing.Size(540, 20)
$pvDetails.ForeColor = [System.Drawing.Color]::FromArgb(220, 220, 230)
$previewBox.Controls.Add($pvDetails)

$pvState = New-Object System.Windows.Forms.Label
$pvState.Location = New-Object System.Drawing.Point(16, 56)
$pvState.Size = New-Object System.Drawing.Size(540, 20)
$pvState.ForeColor = [System.Drawing.Color]::FromArgb(190, 190, 205)
$previewBox.Controls.Add($pvState)

$pvMeta = New-Object System.Windows.Forms.Label
$pvMeta.Location = New-Object System.Drawing.Point(16, 82)
$pvMeta.Size = New-Object System.Drawing.Size(540, 22)
$pvMeta.ForeColor = [System.Drawing.Color]::FromArgb(130, 190, 130)
$previewBox.Controls.Add($pvMeta)

function Update-Preview {
    $zone = if ($chkZone.Checked) { "Little Cuba, Vice City" } else { "" }
    $wanted = if ($chkWanted.Checked) { "Wanted ★★★☆☆" } else { "" }
    $profile = if ($chkProfile.Checked) { "Violent" } else { "" }
    $time = if ($chkTime.Checked) { "22:40" } else { "" }
    function Fill([string]$t) {
        $t = $t.Replace("{character}", "Lucia").Replace("{zone}", $zone).Replace("{wanted}", $wanted)
        $t = $t.Replace("{profile}", $profile).Replace("{speed}", "92").Replace("{status}", "Evading police")
        $t = $t.Replace("{time}", $time).Replace("{stars}", "★★★☆☆").Replace("{level}", "3")
        $t = $t -replace '\s*·\s*·\s*', ' · '
        $t = $t.Trim().Trim("·", "|", "-", "—").Trim()
        return $t
    }
    $pvDetails.Text = Fill $tbDetails.Text
    $pvState.Text = Fill $tbState.Text
    $btns = @()
    if ($tbBtn1L.Text.Trim()) { $btns += "[$($tbBtn1L.Text.Trim())]" }
    if ($tbBtn2L.Text.Trim()) { $btns += "[$($tbBtn2L.Text.Trim())]" }
    $el = if ($chkElapsed.Checked) { "00:12:40 elapsed" } else { "" }
    $pvMeta.Text = (@($el, ($btns -join "  "), "Hover: $($tbHover.Text.Trim())") | Where-Object { $_ }) -join "   |   "
}

foreach ($ctrl in @($tbDetails, $tbState, $tbHover, $tbBtn1L, $tbBtn2L)) { $ctrl.Add_TextChanged({ Update-Preview }) }
foreach ($chk in @($chkZone, $chkWanted, $chkProfile, $chkTime, $chkElapsed)) { $chk.Add_CheckedChanged({ Update-Preview }) }
Update-Preview

$btnSave = New-Object System.Windows.Forms.Button
$btnSave.Text = "Save .ini (hot-reloads in 3s)"
$btnSave.Location = New-Object System.Drawing.Point(360, 538)
$btnSave.Size = New-Object System.Drawing.Size(240, 34)
$btnSave.BackColor = [System.Drawing.Color]::FromArgb(88, 101, 242)
$btnSave.ForeColor = [System.Drawing.Color]::White
$btnSave.FlatStyle = "Flat"
$btnSave.Add_Click({
    $clickUrl = $tbLogoUrl.Text.Trim()
    $u = @{
        "general.language" = [string]$cbLang.SelectedItem
        "discord.client_id" = $tbClient.Text.Trim()
        "text.details" = $tbDetails.Text
        "text.state" = $tbState.Text
        "text.details_url" = $clickUrl
        "text.state_url" = $clickUrl
        "images.logo_text" = $tbHover.Text.Trim()
        "images.logo_url" = $clickUrl
        "images.small_url" = $clickUrl
        "buttons.label_1" = $tbBtn1L.Text.Trim()
        "buttons.url_1" = $tbBtn1U.Text.Trim()
        "buttons.label_2" = $tbBtn2L.Text.Trim()
        "buttons.url_2" = $tbBtn2U.Text.Trim()
        "show.zone" = if ($chkZone.Checked) { "1" } else { "0" }
        "show.wanted" = if ($chkWanted.Checked) { "1" } else { "0" }
        "show.profile" = if ($chkProfile.Checked) { "1" } else { "0" }
        "show.time" = if ($chkTime.Checked) { "1" } else { "0" }
        "show.elapsed" = if ($chkElapsed.Checked) { "1" } else { "0" }
    }
    Write-IniUpdates $iniPath $u
    [System.Windows.Forms.MessageBox]::Show("Saved! Changes reload automatically in-game and in the simulator.", "Saved", "OK", "Information") | Out-Null
})
$form.Controls.Add($btnSave)

$btnClose = New-Object System.Windows.Forms.Button
$btnClose.Text = "Close"
$btnClose.Location = New-Object System.Drawing.Point(20, 538)
$btnClose.Size = New-Object System.Drawing.Size(110, 34)
$btnClose.BackColor = [System.Drawing.Color]::FromArgb(50, 50, 60)
$btnClose.ForeColor = [System.Drawing.Color]::White
$btnClose.FlatStyle = "Flat"
$btnClose.Add_Click({ $form.Close() })
$form.Controls.Add($btnClose)

$btnDiscord = New-Object System.Windows.Forms.Button
$btnDiscord.Text = "Join Framezero Discord"
$btnDiscord.Location = New-Object System.Drawing.Point(140, 538)
$btnDiscord.Size = New-Object System.Drawing.Size(200, 34)
$btnDiscord.BackColor = [System.Drawing.Color]::FromArgb(60, 69, 165)
$btnDiscord.ForeColor = [System.Drawing.Color]::White
$btnDiscord.FlatStyle = "Flat"
$btnDiscord.Add_Click({ Start-Process "https://discord.gg/framezerodevelopment" })
$form.Controls.Add($btnDiscord)

[void]$form.ShowDialog()
