$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Windows.Forms
try {
  $root=Join-Path ${env:ProgramFiles(x86)} 'Runpad Pro Shell'
  if(!(Test-Path -LiteralPath (Join-Path $root 'rshell.exe'))){
    $d=New-Object System.Windows.Forms.FolderBrowserDialog
    $d.Description='Select installed Runpad Pro Shell'
    if($d.ShowDialog() -ne 'OK'){exit 1}
    $root=$d.SelectedPath
  }
  $exe=Join-Path $root 'rshell.exe'
  $src=Join-Path $PSScriptRoot 'rshell.exe'
  $theme=Join-Path $root 'default\themes\01'
  if(!(Test-Path -LiteralPath $exe) -or !(Test-Path -LiteralPath $src) -or !(Test-Path -LiteralPath (Join-Path $theme 'a22.js'))){throw 'Install working ARENA 2.2 first. Nothing changed.'}
  if(Get-Process -Name rshell,arena-rshell-vc9,arena-rshell-test -ErrorAction SilentlyContinue){throw 'Close Runpad normally before installing.'}
  if([System.Windows.Forms.MessageBox]::Show('Update ARENA 2.2 Internet bridge only? Theme will not change.','ARENA 2.2','YesNo','Question') -ne 'Yes'){exit 1}
  $backup=Join-Path $root ('ARENA22_NET_BACKUP_'+(Get-Date -Format yyyyMMdd_HHmmss_fff))
  New-Item -ItemType Directory -Path $backup | Out-Null
  Copy-Item -LiteralPath $exe -Destination (Join-Path $backup 'rshell.exe')
  try{
    Copy-Item -LiteralPath $src -Destination $exe -Force
    if((Get-FileHash -LiteralPath $src).Hash -ne (Get-FileHash -LiteralPath $exe).Hash){throw 'EXE verification failed.'}
  }catch{Copy-Item -LiteralPath (Join-Path $backup 'rshell.exe') -Destination $exe -Force;throw}
  [System.Windows.Forms.MessageBox]::Show("Installed. Start Runpad. Backup: $backup",'ARENA 2.2') | Out-Null
}catch{[System.Windows.Forms.MessageBox]::Show($_.Exception.Message,'ARENA 2.2 error') | Out-Null;exit 1}
