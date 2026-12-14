$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms
try {
  $root = Join-Path ${env:ProgramFiles(x86)} 'Runpad Pro Shell'
  if (!(Test-Path -LiteralPath (Join-Path $root 'rshell.exe'))) {
    $d=New-Object System.Windows.Forms.FolderBrowserDialog
    $d.Description='Select installed Runpad Pro Shell'
    if ($d.ShowDialog() -ne 'OK') { exit 1 }
    $root=$d.SelectedPath
  }
  $theme=Join-Path $root 'default\themes\01'
  $exe=Join-Path $root 'rshell.exe'
  $html=Join-Path $theme 'index.html'
  if (!(Test-Path -LiteralPath $exe) -or !(Test-Path -LiteralPath $html) -or !(Test-Path -LiteralPath (Join-Path $theme 'arena-cs2.js'))) { throw 'Existing ARENA V7 theme not found. No files changed.' }
  if (Get-Process -Name rshell,arena-rshell-vc9,arena-rshell-test -ErrorAction SilentlyContinue) { throw 'Close Runpad normally before installation.' }
  $src=Join-Path $PSScriptRoot 'rshell.exe'
  $assets=@('index.html','arena2.css','arena2.js')
  foreach($n in @('cs2','pubg','gta','rust')) {
    $f="arena2-$n.jpg"
    if(Test-Path -LiteralPath (Join-Path $PSScriptRoot $f)){$assets += $f}
  }
  foreach($f in $assets){if(!(Test-Path -LiteralPath (Join-Path $PSScriptRoot $f))){throw "Missing $f. Extract whole archive."}}
  if(!(Test-Path -LiteralPath $src)){throw 'Missing rshell.exe.'}
  if([System.Windows.Forms.MessageBox]::Show('Install ARENA 2.0 TEST on this PC? Existing V7 will be backed up. Network live status is not connected yet.','ARENA 2.0','YesNo','Question') -ne 'Yes'){exit 1}
  $backup=Join-Path $root ('ARENA2_BACKUP_'+(Get-Date -Format yyyyMMdd_HHmmss_fff))
  New-Item -ItemType Directory -Path $backup | Out-Null
  Copy-Item -LiteralPath $exe -Destination (Join-Path $backup 'rshell.exe')
  foreach($f in $assets){$dest=Join-Path $theme $f;if(Test-Path -LiteralPath $dest){Copy-Item -LiteralPath $dest -Destination (Join-Path $backup $f)}}
  $assets | Set-Content -LiteralPath (Join-Path $backup 'assets.txt') -Encoding ASCII
  $rollback=@'
$ErrorActionPreference='Stop'
if(Get-Process -Name rshell,arena-rshell-vc9,arena-rshell-test -ErrorAction SilentlyContinue){throw 'Close Runpad first.'}
$root=Split-Path -Parent $PSScriptRoot
$theme=Join-Path $root 'default\themes\01'
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'rshell.exe') -Destination (Join-Path $root 'rshell.exe') -Force
foreach($f in (Get-Content -LiteralPath (Join-Path $PSScriptRoot 'assets.txt'))){
 $old=Join-Path $PSScriptRoot $f
 $dest=Join-Path $theme $f
 if(Test-Path -LiteralPath $old){Copy-Item -LiteralPath $old -Destination $dest -Force}else{Remove-Item -LiteralPath $dest -Force -ErrorAction SilentlyContinue}
}
Write-Host 'Previous ARENA restored.'
'@
  $rollback | Set-Content -LiteralPath (Join-Path $backup 'RESTORE.ps1') -Encoding UTF8
  '@echo off' + [Environment]::NewLine + 'powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0RESTORE.ps1"' + [Environment]::NewLine + 'pause' | Set-Content -LiteralPath (Join-Path $backup 'RESTORE.cmd') -Encoding ASCII
  try{
    foreach($f in $assets){
      $from=Join-Path $PSScriptRoot $f;$to=Join-Path $theme $f
      Copy-Item -LiteralPath $from -Destination $to -Force
      if((Get-FileHash -LiteralPath $from).Hash -ne (Get-FileHash -LiteralPath $to).Hash){throw "Verify failed: $f"}
    }
    Copy-Item -LiteralPath $src -Destination $exe -Force
    if((Get-FileHash -LiteralPath $src).Hash -ne (Get-FileHash -LiteralPath $exe).Hash){throw 'EXE verify failed.'}
  }catch{& (Join-Path $backup 'RESTORE.ps1');throw}
  [System.Windows.Forms.MessageBox]::Show("Installed. Start Runpad. Backup and RESTORE.cmd: $backup",'ARENA 2.0') | Out-Null
}catch{[System.Windows.Forms.MessageBox]::Show($_.Exception.Message,'ARENA 2.0 error') | Out-Null;exit 1}
