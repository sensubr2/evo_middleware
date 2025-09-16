@echo off
SETLOCAL ENABLEDELAYEDEXPANSION

set total=
for /F "tokens=1" %%a IN (tests.cfg) DO (
    set total=!total! %%a
)

"C:\Program Files\Microsoft Visual Studio\COMMON\MSDev98\Bin\MSDEV.EXE" xtvfs_process.exe %1 %total%