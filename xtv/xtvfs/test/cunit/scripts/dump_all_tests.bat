:: dump_all_tests.bat
@echo off
SETLOCAL ENABLEDELAYEDEXPANSION
for /f %%f in ('dir /b groups\*.grp') do xtvfs_process.exe groups\%%f dump

 
