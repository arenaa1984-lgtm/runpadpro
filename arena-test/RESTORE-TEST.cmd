@echo off
setlocal DisableDelayedExpansion
set "TARGET="
set /p "TARGET=Enter full folder containing installed rshell.exe (without quotes): "
if not defined TARGET exit /b 1
if not exist "%TARGET%\rshell.exe.arena-original" goto bad
tasklist /FI "IMAGENAME eq rshell.exe" /NH | findstr /I /B "rshell.exe" >nul
if not errorlevel 1 goto running
choice /C YN /M "Restore original rshell.exe"
if errorlevel 2 exit /b 1
copy /B /Y "%TARGET%\rshell.exe.arena-original" "%TARGET%\rshell.exe" >nul || goto bad
fc /B "%TARGET%\rshell.exe.arena-original" "%TARGET%\rshell.exe" >nul || goto bad
del "%TARGET%\rshell.exe.arena-original"
echo Original restored. Start Runpad normally.
pause
exit /b 0
:running
echo Close Runpad normally first.
pause
exit /b 1
:bad
echo Restore failed. Backup has not been intentionally removed.
pause
exit /b 1
