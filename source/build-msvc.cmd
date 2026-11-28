@echo off
setlocal
cd /d "%~dp0"
where cl.exe >nul 2>nul || (
    echo Open an x64 or x86 Native Tools Command Prompt for Visual Studio and run this script again.
    exit /b 1
)
if not exist build mkdir build
set "ARCH=%VSCMD_ARG_TGT_ARCH%"
if "%ARCH%"=="" set "ARCH=x64"
set "OUT=build\Miso.exe"
if /i "%ARCH%"=="x86" set "OUT=build\Miso-x86.exe"
rc /nologo /fo build\Miso-%ARCH%.res src\Miso.rc || exit /b 1
cl /nologo /std:c11 /W4 /O2 /MT /Isrc /Fo:build\ /Fe:%OUT% src\main.c src\reactions.c src\render.c src\sound.c build\Miso-%ARCH%.res /link /SUBSYSTEM:WINDOWS,6.01 /MANIFEST:NO user32.lib gdi32.lib advapi32.lib ole32.lib oleaut32.lib uuid.lib winmm.lib || exit /b 1
echo Built %OUT%
