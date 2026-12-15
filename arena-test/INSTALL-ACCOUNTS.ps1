$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Windows.Forms
try{
 $root=Join-Path ${env:ProgramFiles(x86)} 'Runpad Pro Shell'
 if(!(Test-Path (Join-Path $root 'rshell.exe'))){
  $d=New-Object System.Windows.Forms.FolderBrowserDialog
  $d.Description='Select installed Runpad Pro Shell'
  if($d.ShowDialog() -ne 'OK'){exit 1}
  $root=$d.SelectedPath
 }
 if(Get-Process -Name rshell,arena-rshell-vc9,arena-rshell-test -ErrorAction SilentlyContinue){throw 'Close Runpad normally first.'}
 $theme=Join-Path $root 'default\themes\01'
 foreach($f in @('a30.html','a30.js','a31-catalog.js')){if(!(Test-Path (Join-Path $theme $f))){throw "Install working ARENA 3.1 or 3.2 first: missing $f"}}
 foreach($f in @('rshell.exe','dock-motion.css')){if(!(Test-Path (Join-Path $PSScriptRoot $f))){throw "Extract full archive: missing $f"}}
 $cssRel='default\themes\01\a30-extra.css'
 $cssPath=Join-Path $root $cssRel
 if(!(Test-Path -LiteralPath $cssPath -PathType Leaf)){throw 'Installed ARENA theme CSS missing. No changes made.'}
 if(!([IO.File]::ReadAllText((Join-Path $theme 'a30.html'))).Contains('a30-extra.css')){throw 'Unexpected theme. No changes made.'}
 $patch=[IO.File]::ReadAllText((Join-Path $PSScriptRoot 'dock-motion.css'))
 if(!$patch.Contains('ARENA36_DOCK_MOTION')){throw 'Invalid dock motion patch.'}
 if([System.Windows.Forms.MessageBox]::Show('Install ARENA 3.6 Live Motion? Existing theme and promo are preserved. Test on one PC.','ARENA 3.6','YesNo','Question') -ne 'Yes'){exit 1}
 $backup=Join-Path $root ('ARENA360_BACKUP_'+(Get-Date -Format yyyyMMdd_HHmmss_fff))
 New-Item -ItemType Directory -Path $backup | Out-Null
 $files=@('rshell.exe',$cssRel)
 foreach($f in $files){$p=Join-Path $root $f;if(Test-Path -LiteralPath $p){Copy-Item -LiteralPath $p -Destination (Join-Path $backup ([IO.Path]::GetFileName($f)))}}
 $files | Set-Content (Join-Path $backup 'files.txt') -Encoding ASCII
 $restore=@'
$ErrorActionPreference='Stop'
if(Get-Process -Name rshell,arena-rshell-vc9,arena-rshell-test -ErrorAction SilentlyContinue){throw 'Close Runpad first.'}
$root=Split-Path -Parent $PSScriptRoot
foreach($f in (Get-Content (Join-Path $PSScriptRoot 'files.txt'))){
 $dest=Join-Path $root $f
 $old=Join-Path $PSScriptRoot ([IO.Path]::GetFileName($f))
 if(Test-Path -LiteralPath $old){Copy-Item -LiteralPath $old -Destination $dest -Force}else{Remove-Item -LiteralPath $dest -Force -ErrorAction SilentlyContinue}
}
Write-Host 'Previous version restored.'
'@
 $restore | Set-Content (Join-Path $backup 'RESTORE.ps1') -Encoding UTF8
 '@echo off','powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0RESTORE.ps1"','pause' | Set-Content (Join-Path $backup 'RESTORE.cmd') -Encoding ASCII
 try{
  foreach($f in $files){
   if($f -eq $cssRel){
    $old=[IO.File]::ReadAllText($cssPath)
    if(!$old.Contains('ARENA36_DOCK_MOTION')){
     [IO.File]::AppendAllText($cssPath,([Environment]::NewLine+$patch),[Text.Encoding]::ASCII)
    }
    if(!([IO.File]::ReadAllText($cssPath)).Contains('ARENA36_DOCK_MOTION')){throw 'CSS verification failed'}
   }else{
    Copy-Item (Join-Path $PSScriptRoot $f) (Join-Path $root $f) -Force
    if((Get-FileHash (Join-Path $PSScriptRoot $f)).Hash -ne (Get-FileHash (Join-Path $root $f)).Hash){throw "Verification failed: $f"}
   }
  }
 }catch{& (Join-Path $backup 'RESTORE.ps1');throw}
 [System.Windows.Forms.MessageBox]::Show("Installed. Start Runpad and open manual club account selection. Existing promo unchanged. Backup: $backup",'ARENA 3.6') | Out-Null
}catch{[System.Windows.Forms.MessageBox]::Show($_.Exception.Message,'ARENA 3.6 error') | Out-Null;exit 1}
