@echo off
SETLOCAL ENABLEDELAYEDEXPANSION

set total=
for /F "tokens=1" %%a IN (tests.cfg) DO (
    set total=!total! %%a 
)

xtvfs_process.exe %1 %total%
 
