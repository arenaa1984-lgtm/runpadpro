$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms
try {
  $src = Join-Path $PSScriptRoot 'rshell.exe'
  if (!(Test-Path -LiteralPath $src)) { throw 'Extract the whole ZIP first.' }
  $dllsrc = Join-Path $PSScriptRoot 'ArenaWebSelector.dll'
  if (!(Test-Path -LiteralPath $dllsrc)) { throw 'Missing WebView2 DLL. Nothing changed.' }
  $root = Join-Path ${env:ProgramFiles(x86)} 'Runpad Pro Shell'
  if (!(Test-Path -LiteralPath (Join-Path $root 'rshell.exe'))) {
    $d = New-Object System.Windows.Forms.FolderBrowserDialog
    $d.Description = 'Select installed Runpad Pro Shell folder'
    if ($d.ShowDialog() -ne 'OK') { exit 1 }
    $root = $d.SelectedPath
  }
  $exe = Join-Path $root 'rshell.exe'
  $dll = Join-Path $root 'ArenaWebSelector.dll'
  $theme = Join-Path $root 'default\themes\01\arena-cs2.js'
  if (!(Test-Path -LiteralPath $exe) -or !(Test-Path -LiteralPath $theme)) { throw 'Install the previously working ARENA PRIME tile version first. Nothing changed.' }
  if (Get-Process -Name rshell,arena-rshell-vc9,arena-rshell-test -ErrorAction SilentlyContinue) { throw 'Close Runpad normally before installing.' }
  if ([System.Windows.Forms.MessageBox]::Show('Install experimental WebView2 selector on this test PC? A backup will be saved.','ARENA CS2 ACCOUNTS','YesNo','Question') -ne 'Yes') { exit 1 }
  $backup = Join-Path $root ('ARENA_ACCOUNTS_BACKUP_' + (Get-Date -Format yyyyMMdd_HHmmss_fff))
  New-Item -ItemType Directory -Path $backup | Out-Null
  Copy-Item -LiteralPath $exe -Destination (Join-Path $backup 'rshell.exe')
  $hadDll = Test-Path -LiteralPath $dll
  if ($hadDll) { Copy-Item -LiteralPath $dll -Destination (Join-Path $backup 'ArenaWebSelector.dll') }
  try {
    Copy-Item -LiteralPath $dllsrc -Destination $dll -Force
    if ((Get-FileHash -LiteralPath $dllsrc).Hash -ne (Get-FileHash -LiteralPath $dll).Hash) { throw 'DLL verification failed.' }
    Copy-Item -LiteralPath $src -Destination $exe -Force
    if ((Get-FileHash -LiteralPath $src).Hash -ne (Get-FileHash -LiteralPath $exe).Hash) { throw 'EXE verification failed.' }
  } catch {
    Copy-Item -LiteralPath (Join-Path $backup 'rshell.exe') -Destination $exe -Force
    if ($hadDll) { Copy-Item -LiteralPath (Join-Path $backup 'ArenaWebSelector.dll') -Destination $dll -Force } else { Remove-Item -LiteralPath $dll -Force -ErrorAction SilentlyContinue }
    throw
  }
  [System.Windows.Forms.MessageBox]::Show("Installed. Start Runpad and press CS2 PRIME. Backup: $backup",'ARENA CS2 ACCOUNTS') | Out-Null
} catch { [System.Windows.Forms.MessageBox]::Show($_.Exception.Message,'ARENA - error') | Out-Null; exit 1 }
