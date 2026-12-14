@echo off
setlocal DisableDelayedExpansion
echo ARENA CS2 Prime - TEST PC ONLY
echo Close Runpad normally before proceeding. Do not use on a live client.
set "TARGET="
set /p "TARGET=Enter full folder containing installed rshell.exe (without quotes): "
if not defined TARGET exit /b 1
if not exist "%TARGET%\rshell.exe" goto bad
if not exist "%TARGET%\rshelper.dll" goto bad
if not exist "%TARGET%\rp_shared.dll" goto bad
if exist "%TARGET%\rshell.exe.arena-original" goto backup
tasklist /FI "IMAGENAME eq rshell.exe" /NH | findstr /I /B "rshell.exe" >nul
if not errorlevel 1 goto running
tasklist /FI "IMAGENAME eq arena-rshell-test.exe" /NH | findstr /I /B "arena-rshell-test.exe" >nul
if not errorlevel 1 goto running
if not exist "%~dp0rshell.exe" goto bad
choice /C YN /M "Back up and replace ONLY rshell.exe in this test installation"
if errorlevel 2 exit /b 1
copy /B /Y "%TARGET%\rshell.exe" "%TARGET%\rshell.exe.arena-original" >nul || goto bad
copy /B /Y "%~dp0rshell.exe" "%TARGET%\rshell.exe" >nul || goto failed
echo Done. Start Runpad using its usual method.
pause
exit /b 0
:running
echo Runpad is running. Close it normally and try again.
pause
exit /b 1
:backup
echo Backup already exists. Restore first or inspect it manually.
pause
exit /b 1
:failed
copy /B /Y "%TARGET%\rshell.exe.arena-original" "%TARGET%\rshell.exe" >nul
echo Replacement failed. Restore attempted. Verify original file.
pause
exit /b 1
:bad
echo Invalid folder or file operation failed. Check path and permissions.
pause
exit /b 1
