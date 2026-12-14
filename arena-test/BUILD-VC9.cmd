@echo off
setlocal
rem Build only in a source checkout, never in an installed Runpad folder.
rem Optional argument: path to another source checkout (e.g. baseline).
if "%~1"=="" (set "ROOT=%~dp0..") else (set "ROOT=%~1")
if not exist "%ROOT%\client\rshell\make.bat" (
  echo Runpad source checkout not found.
  exit /b 1
)
if defined VS90COMNTOOLS (
  set "VC9=%VS90COMNTOOLS%..\..\VC\vcvarsall.bat"
) else (
  set "VC9=%ProgramFiles(x86)%\Microsoft Visual Studio 9.0\VC\vcvarsall.bat"
)
if not exist "%VC9%" set "VC9=%ProgramFiles%\Microsoft Visual Studio 9.0\VC\vcvarsall.bat"
if not exist "%VC9%" (
  echo Visual C++ 2008 toolchain not installed. Use a licensed isolated build VM.
  exit /b 1
)
call "%VC9%" x86
if errorlevel 1 exit /b 1
pushd "%ROOT%\client\rshell" || exit /b 1
set "CL="
set "_CL_="
set "LINK="
set "_LINK_="
if not exist arena-vc9-out mkdir arena-vc9-out
if errorlevel 1 goto fail
if exist arena-vc9-out\arena-rshell-vc9.exe del arena-vc9-out\arena-rshell-vc9.exe
>arena-vc9-out\verify.cpp echo #if _MSC_VER != 1500 ^|^| !defined^(_M_IX86^)
>>arena-vc9-out\verify.cpp echo #error Expected VC9 x86 compiler
>>arena-vc9-out\verify.cpp echo #endif
cl /nologo /c /Foarena-vc9-out\verify.obj arena-vc9-out\verify.cpp
if errorlevel 1 goto fail
rc /nologo /fo arena-vc9-out\resource.res resource.rc
if errorlevel 1 goto fail
cl -Fearena-vc9-out\arena-rshell-vc9.exe -nologo -DNDEBUG /O2t /EHsc /MT /MP /Foarena-vc9-out\ *.cpp -link /MACHINE:X86 /BASE:0x01000000 /TSAWARE /SUBSYSTEM:WINDOWS,5.00 /VERSION:0.0 kernel32.lib user32.lib gdi32.lib winmm.lib shlwapi.lib shell32.lib comdlg32.lib advapi32.lib ole32.lib oleaut32.lib ws2_32.lib comctl32.lib imm32.lib wininet.lib opengl32.lib glu32.lib vfw32.lib msimg32.lib userenv.lib winspool.lib gdiplus.lib strmiids.lib wtsapi32.lib psapi.lib setupapi.lib .\hook\rshelper.lib ..\rp_shared\rp_shared.lib nvidia\nvapi.lib arena-vc9-out\resource.res
if errorlevel 1 goto fail
if not exist arena-vc9-out\arena-rshell-vc9.exe goto fail
dumpbin /headers /dependents arena-vc9-out\arena-rshell-vc9.exe >arena-vc9-out\build-info.txt
if errorlevel 1 goto fail
echo Build output: %CD%\arena-vc9-out\arena-rshell-vc9.exe
echo Unsigned test binary. Do NOT install on a production client.
popd
exit /b 0
:fail
echo Legacy build failed. No installed files changed.
popd
exit /b 1
