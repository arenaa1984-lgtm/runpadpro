$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Windows.Forms
$caption='ARENA 4.0.55 | Update statistics server'
try {
 $src=Join-Path $PSScriptRoot 'SERVER\ARENA-SYNC.exe'
 $expected='21DAD214585BC135A7C3DD088937BAA6ADE69EE767A4BF5C0E0EA133D5A04144'
 if(!(Test-Path -LiteralPath $src -PathType Leaf) -or (Get-FileHash -LiteralPath $src -Algorithm SHA256).Hash -ne $expected){throw 'Missing or damaged new SERVER\ARENA-SYNC.exe. Extract the complete archive.'}
 $d=New-Object System.Windows.Forms.OpenFileDialog
 $d.Title='Select the CURRENT working ARENA-SYNC.exe on the server (not the new ZIP)'
 $d.Filter='ARENA-SYNC.exe|ARENA-SYNC.exe';$d.CheckFileExists=$true
 if($d.ShowDialog() -ne 'OK'){exit 0}
 $target=[IO.Path]::GetFullPath($d.FileName);$root=Split-Path -Parent $target;$data=Join-Path $root 'data'
 if([string]::Equals($target,[IO.Path]::GetFullPath($src),[StringComparison]::OrdinalIgnoreCase)){throw 'Select the existing live server executable, not the new package file.'}
 foreach($f in @('settings.json','key.txt')){if(!(Test-Path -LiteralPath (Join-Path $data $f) -PathType Leaf)){throw 'This is not the existing ARENA server folder. The data folder and key must already exist.'}}
 $running=@(Get-CimInstance Win32_Process -Filter "Name='ARENA-SYNC.exe'" | Where-Object { $_.ExecutablePath -and [string]::Equals($_.ExecutablePath,$target,[StringComparison]::OrdinalIgnoreCase) })
 if($running.Count){throw 'Close the existing ARENA-SYNC server console normally, then run this updater again. No files changed.'}
 if([System.Windows.Forms.MessageBox]::Show("Update only $target?`r`nExisting advertising, rules, connection key and art in data will not be overwritten. A backup is made. The statistics server will be started.",$caption,'YesNo','Question') -ne 'Yes'){exit 0}
 $backup=$target+'.backup-'+(Get-Date -Format 'yyyyMMdd-HHmmssfff');Copy-Item -LiteralPath $target -Destination $backup
 $started=$null
 try {
  Copy-Item -LiteralPath $src -Destination $target -Force
  if((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -ne $expected){throw 'Copied server verification failed.'}
  $started=Start-Process -FilePath $target -WorkingDirectory $root -ArgumentList ('-mode server -dir "'+$data+'"') -PassThru
  $ready=$false
  for($i=0;$i -lt 10;$i++){Start-Sleep -Seconds 1;if($started.HasExited){break};try{$stats=Invoke-RestMethod -Uri 'http://127.0.0.1:8761/api/game-stats' -TimeoutSec 2;if($stats.days -eq 7){$ready=$true;break}}catch{}}
  if(!$ready){throw 'The updated server did not respond on port 8761. Check for a second server instance.'}
 } catch {
  if($started -and !$started.HasExited){Stop-Process -Id $started.Id -Force -ErrorAction SilentlyContinue;Start-Sleep -Seconds 1}
  Copy-Item -LiteralPath $backup -Destination $target -Force
  throw "Update failed; previous executable restored. Start the previous server normally. Details: $($_.Exception.Message)"
 }
 Start-Process 'http://127.0.0.1:8761/'
 [System.Windows.Forms.MessageBox]::Show("Statistics server is running. Existing data preserved. Backup: $backup`r`nNow publish the full 4.0.55 release and reboot one free PC.",$caption) | Out-Null
 exit 0
}catch{[System.Windows.Forms.MessageBox]::Show($_.Exception.Message,$caption) | Out-Null;exit 1}
