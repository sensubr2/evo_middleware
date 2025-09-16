@echo off
SETLOCAL ENABLEDELAYEDEXPANSION

set total=
for /F "tokens=1" %%a IN (tests.cfg) DO (
    @set total=!total! %%a
)


if defined ProgramFiles(x86) (
@echo 64-bit work
"C:\Program Files (x86)\Microsoft Visual Studio 11.0\Common7\IDE\devenv.exe" mdi_process.exe %1 %total%
) else (
@echo 32-bit work
"C:\Program Files\Microsoft Visual Studio\COMMON\MSDev98\Bin\MSDEV.EXE" mdi_process.exe %1 %total%
)
