$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms
try {
  $src = Join-Path $PSScriptRoot 'rshell.exe'
  $srcJs = Join-Path $PSScriptRoot 'arena-cs2.js'
  if (!(Test-Path -LiteralPath $src) -or !(Test-Path -LiteralPath $srcJs)) { throw 'Extract the whole ZIP first.' }
  $root = Join-Path ${env:ProgramFiles(x86)} 'Runpad Pro Shell'
  if (!(Test-Path -LiteralPath (Join-Path $root 'rshell.exe'))) {
    $d = New-Object System.Windows.Forms.FolderBrowserDialog
    $d.Description = 'Select installed Runpad Pro Shell folder'
    if ($d.ShowDialog() -ne 'OK') { exit 1 }
    $root = $d.SelectedPath
  }
  $exe = Join-Path $root 'rshell.exe'
  $theme = Join-Path $root 'default\themes\01'
  $destJs = Join-Path $theme 'arena-cs2.js'
  $htmlPath = Join-Path $theme 'index.html'
  if (!(Test-Path -LiteralPath $exe) -or !(Test-Path -LiteralPath $destJs) -or !(Test-Path -LiteralPath $htmlPath)) { throw 'Install working ARENA V5 first. Nothing changed.' }
  if (Get-Process -Name rshell,arena-rshell-vc9,arena-rshell-test -ErrorAction SilentlyContinue) { throw 'Close Runpad normally before installing.' }
  $enc = [Text.Encoding]::GetEncoding(28591)
  $html = $enc.GetString([IO.File]::ReadAllBytes($htmlPath))
  if (!$html.Contains('src="arena-cs2.js"') -or !$html.Contains('onclick="return ArenaPrime();"')) { throw 'Existing CS2 tile not recognized. Nothing changed.' }
  foreach ($i in 1..3) {
    $old = 'onclick="return ArenaAccount(' + $i + ');"'
    $new = 'onclick="return ArenaGame(' + $i + ');"'
    $count = [regex]::Matches($html,[regex]::Escape($old)).Count + [regex]::Matches($html,[regex]::Escape($new)).Count
    if ($count -ne 1) { throw "Tile $i not uniquely recognized. Nothing changed. Send index.html and arena-ui.js." }
    $html = $html.Replace($old,$new)
  }
  if ([System.Windows.Forms.MessageBox]::Show('Update ARENA V5? Tile order must be CS2, PUBG, GTA Online, Rust. Update rshell.exe and three click bindings; save a backup.','ARENA V6','YesNo','Question') -ne 'Yes') { exit 1 }
  $backup = Join-Path $root ('ARENA_MULTI_BACKUP_' + (Get-Date -Format yyyyMMdd_HHmmss_fff))
  New-Item -ItemType Directory -Path $backup | Out-Null
  Copy-Item -LiteralPath $exe -Destination (Join-Path $backup 'rshell.exe')
  Copy-Item -LiteralPath $htmlPath -Destination (Join-Path $backup 'index.html')
  Copy-Item -LiteralPath $destJs -Destination (Join-Path $backup 'arena-cs2.js')
  try {
    Copy-Item -LiteralPath $srcJs -Destination $destJs -Force
    [IO.File]::WriteAllBytes($htmlPath,$enc.GetBytes($html))
    Copy-Item -LiteralPath $src -Destination $exe -Force
    if ((Get-FileHash -LiteralPath $src).Hash -ne (Get-FileHash -LiteralPath $exe).Hash -or (Get-FileHash -LiteralPath $srcJs).Hash -ne (Get-FileHash -LiteralPath $destJs).Hash) { throw 'File verification failed.' }
    if ($enc.GetString([IO.File]::ReadAllBytes($htmlPath)) -cne $html) { throw 'HTML verification failed.' }
  } catch {
    Copy-Item -LiteralPath (Join-Path $backup 'rshell.exe') -Destination $exe -Force
    Copy-Item -LiteralPath (Join-Path $backup 'index.html') -Destination $htmlPath -Force
    Copy-Item -LiteralPath (Join-Path $backup 'arena-cs2.js') -Destination $destJs -Force
    throw
  }
  [System.Windows.Forms.MessageBox]::Show("Installed. Test each tile on this PC. Backup: $backup",'ARENA V6') | Out-Null
} catch { [System.Windows.Forms.MessageBox]::Show($_.Exception.Message,'ARENA - error') | Out-Null; exit 1 }
