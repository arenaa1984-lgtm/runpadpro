param([string]$RunpadRoot,[string]$Connection,[switch]$Quiet)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Windows.Forms
$taskName='ARENA40-AdvertSync'
$old=$null
$taskSuspended=$false
$registered=$false
$oldEnabled=$false
$oldRunning=$false
try {
 $id=[Security.Principal.WindowsIdentity]::GetCurrent()
 $principal=New-Object Security.Principal.WindowsPrincipal($id)
 if(!$principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)){throw 'Run CONNECT-CLIENT.cmd as administrator.'}
 if(!$RunpadRoot -and $Quiet){throw 'Explicit RunpadRoot required for quiet connection.'}
 if(!$RunpadRoot){
  $roots=@(@(${env:ProgramFiles(x86)},$env:ProgramFiles,'C:\') | Where-Object {$_} | ForEach-Object {Join-Path $_ 'Runpad Pro Shell'} | Select-Object -Unique | Where-Object {Test-Path -LiteralPath (Join-Path $_ 'default\themes\01\a32-promo.js') -PathType Leaf})
  if($roots.Count -eq 1){$RunpadRoot=$roots[0]}else{
   $dialog=New-Object System.Windows.Forms.FolderBrowserDialog
   $dialog.Description='Select installed ARENA 4.0 Runpad Pro Shell folder'
   if($dialog.ShowDialog() -ne 'OK'){throw 'Connection cancelled.'};$RunpadRoot=$dialog.SelectedPath
  }
 }
 $theme=Join-Path $RunpadRoot 'default\themes\01'
 $promo=Join-Path $theme 'a32-promo.js'
 if(!(Test-Path -LiteralPath $promo -PathType Leaf) -or !(Select-String -LiteralPath $promo -SimpleMatch 'ARENA 4.0' -Quiet)){throw 'Install ARENA 4.0.54 FULL first.'}
 # Restrict the low-privilege Local Service task to a normal Program Files installation.
 $full=[IO.Path]::GetFullPath($RunpadRoot).TrimEnd('\')+'\'
 $approved=$false
 foreach($base in @(${env:ProgramFiles(x86)},$env:ProgramFiles)){if($base -and $full.StartsWith(([IO.Path]::GetFullPath($base).TrimEnd('\')+'\'),[StringComparison]::OrdinalIgnoreCase)){$approved=$true}}
 if(!$approved){throw 'Automatic sync requires Runpad installed in Program Files or Program Files (x86). No synchronization task was created.'}
 foreach($dir in @($RunpadRoot,(Join-Path $RunpadRoot 'default'),(Join-Path $RunpadRoot 'default\themes'),$theme)){
  if((Get-Item -LiteralPath $dir -Force).Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Runpad folder must not be a junction or symlink.'}
 }
 if(!$Connection){$Connection=Join-Path $PSScriptRoot 'ARENA-CONNECTION.json'}
 if($Quiet -and !(Test-Path -LiteralPath $Connection -PathType Leaf)){throw 'Connection file missing.'}
 if(!(Test-Path -LiteralPath $Connection -PathType Leaf)){
  $d=New-Object System.Windows.Forms.OpenFileDialog;$d.Filter='ARENA connection (*.json)|*.json';$d.Title='Select ARENA-CONNECTION.json downloaded from the server'
  if($d.ShowDialog() -ne 'OK'){throw 'Connection file not selected.'};$Connection=$d.FileName
 }
 $c=Get-Content -LiteralPath $Connection -Raw -Encoding UTF8 | ConvertFrom-Json
 if($c.url -notmatch '^http://(?:\d{1,3}\.){3}\d{1,3}:8760$' -or $c.key -notmatch '^[a-f0-9]{64}$'){throw 'Invalid connection file.'}
 $address=([Uri]$c.url).Host
 $ip=[Net.IPAddress]::Parse($address).GetAddressBytes()
 if($ip.Length -ne 4 -or !($ip[0] -eq 10 -or ($ip[0] -eq 172 -and $ip[1] -ge 16 -and $ip[1] -le 31) -or ($ip[0] -eq 192 -and $ip[1] -eq 168))){throw 'Connection must use a private LAN IP.'}
 $binary=Join-Path $PSScriptRoot 'ARENA-CLIENT.exe'
 if(!(Test-Path -LiteralPath $binary -PathType Leaf) -or (Get-FileHash -LiteralPath $binary -Algorithm SHA256).Hash -ne '92C4680A7092C34AE3901CFF2B8C38A1EA111BF7B9FFC5080E405FF15715A453'){throw 'Missing or damaged client executable.'}
 $agent=Join-Path $env:ProgramFiles 'ARENA40-Client'
 New-Item -ItemType Directory -Path $agent -Force | Out-Null
 if((Get-Item -LiteralPath $agent -Force).Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Client installation folder is a junction or symlink.'}
 & icacls.exe $agent /inheritance:r /grant:r '*S-1-5-18:(OI)(CI)F' '*S-1-5-32-544:(OI)(CI)F' '*S-1-5-19:(OI)(CI)RX' | Out-Null
 if($LASTEXITCODE -ne 0){throw 'Unable to protect client connection folder.'}
 & icacls.exe $theme /grant '*S-1-5-19:(OI)(CI)M' | Out-Null
 if($LASTEXITCODE -ne 0){throw 'Unable to grant Local Service write access to the theme folder.'}
 # 4.0.1: stop the automatic restart before touching the installed client.
 $exe=Join-Path $agent 'ARENA-CLIENT.exe';$conf=Join-Path $agent 'ARENA-CONNECTION.json'
 $old=Get-ScheduledTask -TaskName $taskName -ErrorAction SilentlyContinue
 if($old){
  $oldEnabled=($old.State -ne 'Disabled');$oldRunning=($old.State -eq 'Running')
  Disable-ScheduledTask -TaskName $taskName | Out-Null
  $taskSuspended=$true
  Stop-ScheduledTask -TaskName $taskName -ErrorAction SilentlyContinue
 }
 function Get-ArenaInstalledProcess {
  @(Get-CimInstance -ClassName Win32_Process -Filter "Name='ARENA-CLIENT.exe'" | Where-Object { $_.ExecutablePath -and [string]::Equals($_.ExecutablePath,$exe,[StringComparison]::OrdinalIgnoreCase) })
 }
 # Only stop processes running the exact installed ARENA client executable.
 for($attempt=0;$attempt -lt 40;$attempt++){
  $running=@(Get-ArenaInstalledProcess)
  if(!$running.Count){break}
  if($attempt -ge 4){foreach($proc in $running){Stop-Process -Id $proc.ProcessId -Force -ErrorAction SilentlyContinue}}
  Start-Sleep -Milliseconds 500
 }
 if(@(Get-ArenaInstalledProcess).Count){throw 'ARENA client did not stop. Restart Windows and run CONNECT-CLIENT.cmd as administrator.'}
 $expectedHash=(Get-FileHash -LiteralPath $binary -Algorithm SHA256).Hash
 $same=$false
 if(Test-Path -LiteralPath $exe -PathType Leaf){
  try {$same=((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -eq $expectedHash)}catch{}
 }
 # Do not replace an identical executable. On upgrades allow time for file handles to close.
 if(!$same){
  for($attempt=0;$attempt -lt 20;$attempt++){
   try {Copy-Item -LiteralPath $binary -Destination $exe -Force;break}
   catch {if($attempt -eq 19){throw};Start-Sleep -Milliseconds 500}
  }
 }
 if((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -ne $expectedHash){throw 'Installed client verification failed.'}
 $json=ConvertTo-Json -InputObject ([ordered]@{url=[string]$c.url;key=[string]$c.key}) -Compress
 [IO.File]::WriteAllText($conf,$json,(New-Object Text.UTF8Encoding($false)))
 # Remove stale snapshot; the agent will publish a fresh heartbeat and server clock.
 $live=Join-Path $theme 'a40-live.json';if(Test-Path -LiteralPath $live -PathType Leaf){Remove-Item -LiteralPath $live -Force}
 $arguments='-mode client -dir "'+$theme+'" -connection "'+$conf+'"'
 $action=New-ScheduledTaskAction -Execute $exe -Argument $arguments -WorkingDirectory $agent
 $trigger=New-ScheduledTaskTrigger -AtStartup
 $principalTask=New-ScheduledTaskPrincipal -UserId 'S-1-5-19' -LogonType ServiceAccount -RunLevel Limited
 $settings=New-ScheduledTaskSettingsSet -ExecutionTimeLimit ([TimeSpan]::Zero) -RestartCount 5 -RestartInterval (New-TimeSpan -Minutes 1) -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -StartWhenAvailable -MultipleInstances IgnoreNew
 Register-ScheduledTask -TaskName $taskName -Action $action -Trigger $trigger -Principal $principalTask -Settings $settings -Description 'ARENA read-only local advertisement and clock synchronization' -Force | Out-Null
 $registered=$true
 Enable-ScheduledTask -TaskName $taskName | Out-Null
 Start-ScheduledTask -TaskName $taskName
 if(!$Quiet){[System.Windows.Forms.MessageBox]::Show("Client configured for $($c.url). It starts automatically with Windows. Actual server synchronization will appear in Runpad; if no connection, check the server and firewall.",'ARENA 4.0.54') | Out-Null}
}catch{
 $failure=$_
 if($taskSuspended -and !$registered -and $oldEnabled){
  try {Enable-ScheduledTask -TaskName $taskName | Out-Null;if($oldRunning){Start-ScheduledTask -TaskName $taskName}}catch{}
 }
 if($Quiet){throw $failure}else{[System.Windows.Forms.MessageBox]::Show($failure.Exception.Message,'ARENA 4.0.54 connection error') | Out-Null;exit 1}
}
