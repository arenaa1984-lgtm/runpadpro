$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms
function Notify([string]$message) { [System.Windows.Forms.MessageBox]::Show($message,'ARENA 4.0.59 FULL') | Out-Null }
function Assert-Closed {
 if (Get-Process -Name rshell,arena-rshell-vc9,arena-rshell-test,bodymouse,ARENA-MOUSE -ErrorAction SilentlyContinue) { throw 'Close Runpad normally first, then run the installer again.' }
}
function Get-PEMachine([string]$file) {
 $b = [IO.File]::ReadAllBytes($file)
 if ($b.Length -lt 64 -or $b[0] -ne 77 -or $b[1] -ne 90) { throw "Not a valid executable: $file" }
 $off = [BitConverter]::ToInt32($b,60)
 if ($off -lt 0 -or $off -gt ($b.Length-6) -or [BitConverter]::ToUInt32($b,$off) -ne 0x4550) { throw "Invalid PE file: $file" }
 return [BitConverter]::ToUInt16($b,$off+4)
}
try {
 $identity = [Security.Principal.WindowsIdentity]::GetCurrent()
 $principal = New-Object Security.Principal.WindowsPrincipal($identity)
 if (!$principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) { throw 'Run INSTALL-ACCOUNTS.cmd as administrator.' }
 $agentBinary=Join-Path $PSScriptRoot 'ARENA-CLIENT.exe'
 if (!(Test-Path -LiteralPath $agentBinary -PathType Leaf) -or (Get-FileHash -LiteralPath $agentBinary -Algorithm SHA256).Hash -ne '21DAD214585BC135A7C3DD088937BAA6ADE69EE767A4BF5C0E0EA133D5A04144') { throw 'Missing or damaged client executable. No shell files changed.' }
 $source = Join-Path $PSScriptRoot 'payload'
 $manifest = Join-Path $PSScriptRoot 'MANIFEST.sha256'
 $entries = @(Get-Content -LiteralPath $manifest | ForEach-Object {
  if ($_ -notmatch '^([A-F0-9]{64})  ((?:default\\themes\\01\\)?[A-Za-z0-9_.-]+)$') { throw 'Invalid package manifest.' }
  [pscustomobject]@{Hash=$matches[1];Rel=$matches[2]}
 })
 if ($entries.Count -ne 370 -or @($entries.Rel | Select-Object -Unique).Count -ne $entries.Count) { throw 'Incomplete package manifest.' }
 foreach ($e in $entries) {
  $p=Join-Path $source $e.Rel
  if (!(Test-Path -LiteralPath $p -PathType Leaf) -or (Get-FileHash -LiteralPath $p -Algorithm SHA256).Hash -ne $e.Hash) { throw "Missing or damaged package file: $($e.Rel). Extract the entire ZIP again." }
 }
 Assert-Closed
 $candidates = @()
 foreach ($dir in @(${env:ProgramFiles(x86)},$env:ProgramFiles,'C:\')) {
  if ($dir) { $candidates += (Join-Path $dir 'Runpad Pro Shell') }
 }
 $found = @($candidates | Select-Object -Unique | Where-Object { Test-Path -LiteralPath (Join-Path $_ 'rshell.exe') -PathType Leaf })
 $root = $null
 if ($found.Count -eq 1) { $root = $found[0] }
 if (!$root) {
  $d = New-Object System.Windows.Forms.FolderBrowserDialog
  $d.Description = 'Select the installed Runpad Pro Shell folder (rshell.exe)'
  if ($found.Count -gt 0) { $d.SelectedPath = $found[0] }
  if ($d.ShowDialog() -ne 'OK') { exit 1 }
  $root = $d.SelectedPath
 }
 foreach ($f in @('rshell.exe','rshelper.dll','rp_shared.dll','default\themes\01')) {
  if (!(Test-Path -LiteralPath (Join-Path $root $f))) { throw "Missing original Runpad component: $f. Select the correct installed Runpad folder." }
 }
 if ((Get-PEMachine (Join-Path $root 'rshell.exe')) -ne (Get-PEMachine (Join-Path $source 'rshell.exe'))) { throw 'Runpad architecture is incompatible with this x86 package. No files changed.' }
 $runtime=$false
 foreach ($key in @('HKLM:\SOFTWARE\WOW6432Node\Microsoft\EdgeUpdate\Clients','HKLM:\SOFTWARE\Microsoft\EdgeUpdate\Clients','HKCU:\SOFTWARE\Microsoft\EdgeUpdate\Clients')) {
  if (Test-Path $key) { foreach ($k in (Get-ChildItem $key -ErrorAction SilentlyContinue)) {
   $v=Get-ItemProperty $k.PSPath -ErrorAction SilentlyContinue
   if ($v.name -match 'WebView2' -and $v.pv -and $v.pv -ne '0.0.0.0') { $runtime=$true }
  } }
 }
 foreach ($dir in @(${env:ProgramFiles(x86)},$env:ProgramFiles,$env:LOCALAPPDATA)) {
  if ($dir) { $p=Join-Path $dir 'Microsoft\EdgeWebView\Application'; if (Test-Path -LiteralPath $p) { if (Get-ChildItem -LiteralPath $p -Directory -ErrorAction SilentlyContinue | Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName 'msedgewebview2.exe') } | Select-Object -First 1) { $runtime=$true } } }
 }
 if (!$runtime) { throw 'Microsoft Edge WebView2 Runtime was not found. Install it from the official WebView2 link in this package, then run the installer again. No files changed.' }
 if ([System.Windows.Forms.MessageBox]::Show("Install all ARENA 4.0.59 components into:`r`n$root`r`n`r`nExisting shortcuts, license configuration and social URLs are kept. Local PC hardware will be collected. A rollback backup is created. Test on one PC first.",'ARENA 4.0.59 FULL','YesNo','Question') -ne 'Yes') { exit 1 }
 # Replace the native mouse tool only where Runpad already installed it.
 $entries=@($entries | Where-Object { $_.Rel -ne 'bodymouse.exe' -or (Test-Path -LiteralPath (Join-Path $root 'bodymouse.exe') -PathType Leaf) })
 # Keep site-specific social URLs when already configured.
 $entries=@($entries | Where-Object { $_.Rel -ne 'default\themes\01\a22-social.js' -or !(Test-Path -LiteralPath (Join-Path $root $_.Rel) -PathType Leaf) })
 # Collect hardware on this PC before modifying its installation.
 $helper=Join-Path $PSScriptRoot 'GET-HARDWARE.ps1'
 if (!(Test-Path -LiteralPath $helper -PathType Leaf) -or (Get-FileHash -LiteralPath $helper -Algorithm SHA256).Hash -ne '238FBCAF030ECAD29FEC981FA57B2E3705C1A97C505E1D2EFAA23B15089A1DBD') { throw 'Missing or damaged hardware inventory helper. Extract entire ZIP.' }
 . $helper
 $data=Get-ArenaHardware
 $json=ConvertTo-Json -InputObject $data -Depth 5 -Compress
 $json=$json.Replace([string][char]0x2028,'\u2028').Replace([string][char]0x2029,'\u2029').Replace('<','\u003c').Replace('>','\u003e')
 $hardwareJs='window.ArenaHardware='+$json+';'
 $dataRel='default\themes\01\a38-hardware-data.js'
 $backupRels=@($entries | ForEach-Object { $_.Rel })+@($dataRel)
 Assert-Closed
 $backup=Join-Path $root ('ARENA40_FULL_BACKUP_'+(Get-Date -Format yyyyMMdd_HHmmss_fff))
 New-Item -ItemType Directory -Path $backup | Out-Null
 $saved=Join-Path $backup 'original'
 New-Item -ItemType Directory -Path $saved | Out-Null
 foreach ($rel in $backupRels) {
  $old=Join-Path $root $rel
  if (Test-Path -LiteralPath $old) {
   if (!(Test-Path -LiteralPath $old -PathType Leaf)) { throw "Unexpected folder in place of file: $old" }
   $dest=Join-Path $saved $rel
   New-Item -ItemType Directory -Path (Split-Path -Parent $dest) -Force | Out-Null
   Copy-Item -LiteralPath $old -Destination $dest -Force
   if ((Get-FileHash -LiteralPath $old).Hash -ne (Get-FileHash -LiteralPath $dest).Hash) { throw "Backup verification failed: $old" }
  }
 }
 $backupRels | Set-Content -LiteralPath (Join-Path $backup 'files.txt') -Encoding ASCII
 Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'RESTORE.ps1') -Destination $backup
 Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'RESTORE.cmd') -Destination $backup
 try {
  # Install theme first, then the native DLL and EXE last.
  $ordered=@($entries | Where-Object {$_.Rel -like 'default\*'}) + @($entries | Where-Object {$_.Rel -like 'arena-banner-*.jpg'}) + @($entries | Where-Object {$_.Rel -eq 'arena-startup-428.bmp'}) + @($entries | Where-Object {$_.Rel -in @('ARENA-MOUSE.exe','bodymouse.exe')}) + @($entries | Where-Object {$_.Rel -eq 'arena-webview2.dll'}) + @($entries | Where-Object {$_.Rel -eq 'rshell.exe'})
  foreach ($e in $ordered) {
   Assert-Closed
   $dest=Join-Path $root $e.Rel
   New-Item -ItemType Directory -Path (Split-Path -Parent $dest) -Force | Out-Null
   Copy-Item -LiteralPath (Join-Path $source $e.Rel) -Destination $dest -Force
   if ((Get-FileHash -LiteralPath $dest -Algorithm SHA256).Hash -ne $e.Hash) { throw "Installation verification failed: $($e.Rel)" }
  }
  Assert-Closed
  $dataPath=Join-Path $root $dataRel
  [IO.File]::WriteAllText($dataPath,$hardwareJs,(New-Object Text.UTF8Encoding($false)))
  if ([IO.File]::ReadAllText($dataPath) -cne $hardwareJs) { throw 'Hardware data verification failed.' }
 } catch {
  $installError=$_.Exception.Message
  try { & (Join-Path $backup 'RESTORE.ps1') -Quiet } catch { throw "Installation failed: $installError. Automatic rollback failed: $($_.Exception.Message). Backup: $backup" }
  throw "Installation failed; original files restored. $installError"
 }
 $connection=Join-Path $PSScriptRoot 'ARENA-CONNECTION.json'
 if(!(Test-Path -LiteralPath $connection -PathType Leaf)){
  $existing=Join-Path $env:ProgramFiles 'ARENA40-Client\ARENA-CONNECTION.json'
  if(Test-Path -LiteralPath $existing -PathType Leaf){$connection=$existing}
 }
 if(Test-Path -LiteralPath $connection -PathType Leaf){
  try { & (Join-Path $PSScriptRoot 'CONNECT-CLIENT.ps1') -RunpadRoot $root -Connection $connection -Quiet }
  catch { Notify "ARENA 4.0.59 FULL installed, but connection setup failed: $($_.Exception.Message). Run CONNECT-CLIENT.cmd after fixing the problem. Backup: $backup"; exit 1 }
  Notify "ARENA 4.0.59 FULL installed and client configured. Start Runpad normally. Actual server connection will be checked in the shell. Backup: $backup"
 } else { Notify "ARENA 4.0.59 FULL installed. No server connection file found: neutral banner and no server clock until connected. Run CONNECT-CLIENT.cmd with ARENA-CONNECTION.json. Backup: $backup" }
 exit 0
} catch { Notify $_.Exception.Message; exit 1 }
