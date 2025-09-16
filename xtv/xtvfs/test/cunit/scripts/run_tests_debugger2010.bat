@echo off
SETLOCAL ENABLEDELAYEDEXPANSION

set total=
for /F "tokens=1" %%a IN (tests.cfg) DO (
    set total=!total! %%a
)

"C:\Program Files (x86)\Microsoft Visual Studio 10.0\Common7\IDE\devenv.exe" /debugexe xtvfs_process.exe %1 %total%