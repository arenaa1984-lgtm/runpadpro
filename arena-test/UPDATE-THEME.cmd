@echo off
setlocal
powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%~dp0UPDATE-THEME.ps1"
set "RC=%ERRORLEVEL%"
if not "%RC%"=="0" echo No confirmed theme update. Exit code: %RC%
pause
exit /b %RC%
