@echo off
echo =====================================================
echo  Frank's Special Package - Dead Rising OTR Mod
echo  Build Script v1.1
echo =====================================================
echo.

set VCVARS="C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat"
set SRC=src
set OUT=release
set FLAGS=/nologo /O2 /MT /W3 /EHsc /D_CRT_SECURE_NO_WARNINGS /DWIN32

if not exist %OUT% mkdir %OUT%
call %VCVARS% >nul 2>&1

echo [1/1] Compiling binkw32.dll...
cl %FLAGS% /LD /Fe%OUT%\binkw32.dll %SRC%\dllmain.cpp /link /DEF:%SRC%\binkw32.def xinput.lib psapi.lib d3d9.lib kernel32.lib user32.lib gdi32.lib /SUBSYSTEM:WINDOWS /MACHINE:X86
if %ERRORLEVEL% NEQ 0 ( echo ERROR: binkw32.dll failed! & pause & exit /b 1 )
echo    binkw32.dll OK

echo.
echo =====================================================
echo  BUILD SUCCESSFUL!
echo =====================================================
echo.
echo  IMPORTANT: Keep the ORIGINAL xlive.dll in your game folder!
echo  Do NOT replace xlive.dll - the original works in offline mode.
echo.
echo  Copy to game folder:
echo    release\binkw32.dll  (rename original to binkw32_original.dll first)
echo    release\DROTR_Mod.ini
echo.
pause
