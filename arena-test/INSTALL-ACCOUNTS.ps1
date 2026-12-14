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
 foreach($f in @('index.html','a22.js','a22.css','a22-social.js')){if(!(Test-Path (Join-Path $theme $f))){throw "Install working ARENA 2.2 and Social first: missing $f"}}
 foreach($f in @('rshell.exe','arena-webview2.dll','a30-extra.css','a31-catalog.js')){if(!(Test-Path (Join-Path $PSScriptRoot $f))){throw "Extract full archive: missing $f"}}
 if([System.Windows.Forms.MessageBox]::Show('Install experimental ARENA 3.0 on one spare PC? 2.2 remains the automatic fallback. WebView2 Runtime required.','ARENA 3.0','YesNo','Question') -ne 'Yes'){exit 1}
 $backup=Join-Path $root ('ARENA30_BACKUP_'+(Get-Date -Format yyyyMMdd_HHmmss_fff))
 New-Item -ItemType Directory -Path $backup | Out-Null
 $files=@('rshell.exe','arena-webview2.dll','default\themes\01\a30.html','default\themes\01\a30.js','default\themes\01\a30-extra.css','default\themes\01\a31-catalog.js')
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
  $html=[IO.File]::ReadAllText((Join-Path $theme 'index.html'))
  $js=[IO.File]::ReadAllText((Join-Path $theme 'a22.js'))
  if(!$html.Contains('a22.js') -or !$js.Contains('window.external')){throw 'Unexpected theme format. Nothing installed.'}
  $html=$html.Replace('a22.js','a30.js').Replace('<head>','<head><meta http-equiv="Content-Security-Policy" content="default-src ''self''; script-src ''self'' ''unsafe-inline''; style-src ''self'' ''unsafe-inline''; img-src ''self'' data:; object-src ''none''; frame-src ''none''; connect-src ''none''; base-uri ''none''">').Replace('</head>','<link rel="stylesheet" href="a30-extra.css"><script src="a31-catalog.js"></script></head>').Replace('ARENA 2.2','ARENA 3.1 / WebView2')
  $js=$js.Replace('window.external','window.arenaBridge')
  $js += [Environment]::NewLine + 'function hoverCard(el,on){}' + [Environment]::NewLine
  $enc=New-Object System.Text.UTF8Encoding($false)
  [IO.File]::WriteAllText((Join-Path $theme 'a30.html'),$html,$enc)
  [IO.File]::WriteAllText((Join-Path $theme 'a30.js'),$js,$enc)
  Copy-Item (Join-Path $PSScriptRoot 'a30-extra.css') (Join-Path $theme 'a30-extra.css') -Force
  Copy-Item (Join-Path $PSScriptRoot 'a31-catalog.js') (Join-Path $theme 'a31-catalog.js') -Force
  foreach($f in @('arena-webview2.dll','rshell.exe')){
   Copy-Item (Join-Path $PSScriptRoot $f) (Join-Path $root $f) -Force
   if((Get-FileHash (Join-Path $PSScriptRoot $f)).Hash -ne (Get-FileHash (Join-Path $root $f)).Hash){throw "Verification failed: $f"}
  }
 }catch{& (Join-Path $backup 'RESTORE.ps1');throw}
 [System.Windows.Forms.MessageBox]::Show("Installed. Start Runpad. If the footer says ARENA 2.2, WebView2 fallback is active. Backup: $backup",'ARENA 3.0') | Out-Null
}catch{[System.Windows.Forms.MessageBox]::Show($_.Exception.Message,'ARENA 3.0 error') | Out-Null;exit 1}
