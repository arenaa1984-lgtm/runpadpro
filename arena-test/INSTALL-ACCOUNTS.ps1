$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms
try {
  $src = Join-Path $PSScriptRoot 'rshell.exe'
  if (!(Test-Path -LiteralPath $src)) { throw 'Extract the whole ZIP first.' }
  $root = Join-Path ${env:ProgramFiles(x86)} 'Runpad Pro Shell'
  if (!(Test-Path -LiteralPath (Join-Path $root 'rshell.exe'))) {
    $d = New-Object System.Windows.Forms.FolderBrowserDialog
    $d.Description = 'Select installed Runpad Pro Shell folder'
    if ($d.ShowDialog() -ne 'OK') { exit 1 }
    $root = $d.SelectedPath
  }
  $exe = Join-Path $root 'rshell.exe'
  $theme = Join-Path $root 'default\themes\01\arena-cs2.js'
  if (!(Test-Path -LiteralPath $exe) -or !(Test-Path -LiteralPath $theme)) { throw 'Install the previously working ARENA PRIME tile version first. Nothing changed.' }
  if (Get-Process -Name rshell,arena-rshell-vc9,arena-rshell-test -ErrorAction SilentlyContinue) { throw 'Close Runpad normally before installing.' }
  if ([System.Windows.Forms.MessageBox]::Show('Update only rshell.exe on this test PC? A backup will be saved.','ARENA CS2 ACCOUNTS','YesNo','Question') -ne 'Yes') { exit 1 }
  $backup = Join-Path $root ('ARENA_ACCOUNTS_BACKUP_' + (Get-Date -Format yyyyMMdd_HHmmss_fff))
  New-Item -ItemType Directory -Path $backup | Out-Null
  Copy-Item -LiteralPath $exe -Destination (Join-Path $backup 'rshell.exe')
  try {
    Copy-Item -LiteralPath $src -Destination $exe -Force
    if ((Get-FileHash -LiteralPath $src).Hash -ne (Get-FileHash -LiteralPath $exe).Hash) { throw 'EXE verification failed.' }
  } catch {
    Copy-Item -LiteralPath (Join-Path $backup 'rshell.exe') -Destination $exe -Force
    throw
  }
  [System.Windows.Forms.MessageBox]::Show("Installed. Start Runpad and press CS2 PRIME. Backup: $backup",'ARENA CS2 ACCOUNTS') | Out-Null
} catch { [System.Windows.Forms.MessageBox]::Show($_.Exception.Message,'ARENA - error') | Out-Null; exit 1 }
