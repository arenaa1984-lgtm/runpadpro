$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms
try {
    $src = Join-Path $PSScriptRoot 'rshell.exe'
    $js = Join-Path $PSScriptRoot 'arena-cs2.js'
    if (!(Test-Path -LiteralPath $src) -or !(Test-Path -LiteralPath $js)) { throw 'Extract all files from the new build ZIP first.' }
    $root = Join-Path ${env:ProgramFiles(x86)} 'Runpad Pro Shell'
    $theme = Join-Path $root 'default\themes\01'
    if (!(Test-Path -LiteralPath (Join-Path $theme 'arena-ui.js'))) {
        $dlg = New-Object System.Windows.Forms.FolderBrowserDialog
        $dlg.Description = 'Select the installed Runpad Pro Shell folder'
        if ($dlg.ShowDialog() -ne 'OK') { exit 1 }
        $root = $dlg.SelectedPath
        $theme = Join-Path $root 'default\themes\01'
    }
    $exe = Join-Path $root 'rshell.exe'
    $htmlPath = Join-Path $theme 'index.html'
    if (!(Test-Path -LiteralPath $exe) -or !(Test-Path -LiteralPath $htmlPath) -or !(Test-Path -LiteralPath (Join-Path $theme 'arena-ui.js'))) { throw 'The existing ARENA theme or rshell.exe was not found. Nothing changed.' }
    if (Get-Process -Name rshell,arena-rshell-vc9,arena-rshell-test -ErrorAction SilentlyContinue) { throw 'Close Runpad normally before installing. Nothing changed.' }
    # Preserve the installed HTML bytes except the exact existing tile binding.
    $enc = [Text.Encoding]::GetEncoding(28591)
    $html = $enc.GetString([IO.File]::ReadAllBytes($htmlPath))
    $old = 'onclick="return ArenaAccount(0);"'
    $new = 'onclick="return ArenaPrime();"'
    $count = [regex]::Matches($html,[regex]::Escape($old)).Count + [regex]::Matches($html,[regex]::Escape($new)).Count
    if ($count -ne 1) { throw 'The exact existing CS2 PRIME tile is not unique. Nothing changed.' }
    $html = $html.Replace($old,$new)
    if (!$html.Contains('src="arena-cs2.js"')) {
        $matches = [regex]::Matches($html,'(?i)</head\s*>')
        if ($matches.Count -ne 1) { throw 'No unique HTML head. Nothing changed.' }
        $html = $html.Insert($matches[0].Index,'<script type="text/javascript" src="arena-cs2.js"></script>' + [Environment]::NewLine)
    }
    # Old clicker configuration is no longer needed. Do not touch account scripts.
    $html = [regex]::Replace($html,'(?i)<script\b[^>]*\bsrc\s*=\s*["'']arena-native-config\.js["''][^>]*>\s*</script>','')
    $confirm = [System.Windows.Forms.MessageBox]::Show('Install the new native CS2 PRIME tile on this isolated test PC? A backup will be created.','ARENA PRIME','YesNo','Question')
    if ($confirm -ne 'Yes') { exit 1 }
    $backup = Join-Path $root ('ARENA_PRIME_BACKUP_' + (Get-Date -Format yyyyMMdd_HHmmss_fff))
    New-Item -ItemType Directory -Path $backup | Out-Null
    Copy-Item -LiteralPath $exe -Destination (Join-Path $backup 'rshell.exe')
    Copy-Item -LiteralPath $htmlPath -Destination (Join-Path $backup 'index.html')
    $destJs = Join-Path $theme 'arena-cs2.js'
    $hadJs = Test-Path -LiteralPath $destJs
    if ($hadJs) { Copy-Item -LiteralPath $destJs -Destination (Join-Path $backup 'arena-cs2.js') }
    try {
        Copy-Item -LiteralPath $js -Destination $destJs -Force
        [IO.File]::WriteAllBytes($htmlPath,$enc.GetBytes($html))
        Copy-Item -LiteralPath $src -Destination $exe -Force
        if ((Get-FileHash -LiteralPath $src).Hash -ne (Get-FileHash -LiteralPath $exe).Hash) { throw 'EXE verification failed.' }
    } catch {
        Copy-Item -LiteralPath (Join-Path $backup 'rshell.exe') -Destination $exe -Force
        Copy-Item -LiteralPath (Join-Path $backup 'index.html') -Destination $htmlPath -Force
        if ($hadJs) { Copy-Item -LiteralPath (Join-Path $backup 'arena-cs2.js') -Destination $destJs -Force }
        else { Remove-Item -LiteralPath $destJs -ErrorAction SilentlyContinue }
        throw
    }
    [System.Windows.Forms.MessageBox]::Show("Installed. Start Runpad normally and press the large CS2 PRIME tile. Backup: $backup",'ARENA PRIME') | Out-Null
} catch { [System.Windows.Forms.MessageBox]::Show($_.Exception.Message,'ARENA PRIME - error') | Out-Null; exit 1 }
