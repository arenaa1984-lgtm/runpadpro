@echo off
cd /d "%~dp0"
echo ARENA 4.0.58 - local game detection
echo Start one game and keep it running. This check does not send any data.
"%~dp0ARENA-CLIENT.exe" -mode identify
pause
