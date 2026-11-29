#!/usr/bin/env python3
"""Build 64-bit and 32-bit Miso Desktop binaries on Windows or Linux."""

import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
SRC = ROOT / 'src'
BUILD = ROOT / 'build'
SOURCES = [SRC / 'main.c', SRC / 'reactions.c', SRC / 'render.c', SRC / 'sound.c']
LIBS = ['-mwindows', '-municode', '-luser32', '-lgdi32', '-ladvapi32', '-lwinmm', '-lm']


def compile_target(gcc, windres, res_name, exe_name, extra_env=None, static_all=False, is_x64=True):
    env = os.environ.copy()
    if extra_env:
        env.update(extra_env)
    res = BUILD / res_name
    exe = BUILD / exe_name
    subprocess.run([windres, str(SRC / 'Miso.rc'), '-O', 'coff', '-o', str(res)], cwd=ROOT, env=env, check=True)
    ld_sec = '-Wl,--dynamicbase,--high-entropy-va,--nxcompat,--major-subsystem-version,6,--minor-subsystem-version,1' if is_x64 else '-Wl,--dynamicbase,--nxcompat,--major-subsystem-version,6,--minor-subsystem-version,1'
    flags = ['-std=c11', '-O2', '-Wall', '-Wextra', '-Werror', '-s', '-fno-ident', ld_sec]
    flags.extend(['-static', '-static-libgcc'] if static_all else ['-static-libgcc'])
    subprocess.run(
        [gcc, *flags, '-I', str(SRC), *(str(s) for s in SOURCES), str(res), *LIBS, '-o', str(exe)],
        cwd=ROOT, env=env, check=True
    )
    print(f'Built {exe}')


def main():
    BUILD.mkdir(exist_ok=True)
    if sys.platform == 'win32':
        gcc64 = r'C:\msys64\ucrt64\bin\gcc.exe' if Path(r'C:\msys64\ucrt64\bin\gcc.exe').exists() else shutil.which('gcc')
        wr64 = r'C:\msys64\ucrt64\bin\windres.exe' if Path(r'C:\msys64\ucrt64\bin\windres.exe').exists() else shutil.which('windres')
        if not gcc64 or not wr64:
            raise SystemExit('MSYS2/MinGW 64-bit gcc and windres are required.')
        compile_target(gcc64, wr64, 'Miso-x64.res', 'Miso.exe', is_x64=True)

        gcc32 = Path(r'C:\msys64\mingw32\bin\gcc.exe')
        wr32 = Path(r'C:\msys64\mingw32\bin\windres.exe')
        if gcc32.exists() and wr32.exists():
            compile_target(str(gcc32), str(wr32), 'Miso-x86.res', 'Miso-x86.exe',
                           extra_env={'PATH': r'C:\msys64\mingw32\bin;' + os.environ.get('PATH', '')},
                           static_all=True, is_x64=False)
    else:
        for arch, prefix, res, out in (
            ('x64', 'x86_64-w64-mingw32', 'Miso-x64.res', 'Miso.exe'),
            ('x86', 'i686-w64-mingw32', 'Miso-x86.res', 'Miso-x86.exe'),
        ):
            gcc = shutil.which(f'{prefix}-gcc')
            wr = shutil.which(f'{prefix}-windres')
            if gcc and wr:
                compile_target(gcc, wr, res, out, static_all=True, is_x64=(arch == 'x64'))


if __name__ == '__main__':
    main()
