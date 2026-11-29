@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build

set "CC64=gcc.exe"
set "WR64=windres.exe"
if exist "C:\msys64\ucrt64\bin\gcc.exe" (
    set "CC64=C:\msys64\ucrt64\bin\gcc.exe"
    set "WR64=C:\msys64\ucrt64\bin\windres.exe"
) else (
    where gcc.exe >nul 2>nul || (
        echo 64-bit gcc.exe not found.
        exit /b 1
    )
)

echo Building 64-bit Miso.exe...
"%WR64%" src\Miso.rc -O coff -o build\Miso-x64.res || exit /b 1
"%CC64%" -std=c11 -O2 -Wall -Wextra -Werror -s -fno-ident -static-libgcc -Isrc src\main.c src\reactions.c src\render.c src\sound.c build\Miso-x64.res -mwindows -municode -Wl,--dynamicbase,--high-entropy-va,--nxcompat,--major-subsystem-version,6,--minor-subsystem-version,1 -luser32 -lgdi32 -ladvapi32 -lwinmm -lm -o build\Miso.exe || exit /b 1
copy /y build\Miso.exe ..\Miso.exe >nul

if exist "C:\msys64\mingw32\bin\gcc.exe" (
    echo Building 32-bit Miso-x86.exe...
    set "PATH=C:\msys64\mingw32\bin;%PATH%"
    "C:\msys64\mingw32\bin\windres.exe" src\Miso.rc -O coff -o build\Miso-x86.res || exit /b 1
    "C:\msys64\mingw32\bin\gcc.exe" -std=c11 -O2 -Wall -Wextra -Werror -s -fno-ident -static -static-libgcc -Isrc src\main.c src\reactions.c src\render.c src\sound.c build\Miso-x86.res -mwindows -municode -Wl,--dynamicbase,--nxcompat,--major-subsystem-version,6,--minor-subsystem-version,1 -luser32 -lgdi32 -ladvapi32 -lwinmm -lm -o build\Miso-x86.exe || exit /b 1
    copy /y build\Miso-x86.exe ..\Miso-x86.exe >nul
) else (
    echo Note: C:\msys64\mingw32\bin\gcc.exe not found; skipped 32-bit Miso-x86.exe.
)

echo Done.
