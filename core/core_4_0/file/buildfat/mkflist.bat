@echo off
if "%1%"=="" goto error
if "%2%"=="" goto error
goto continue
:error
echo Usage: mkflist RootFilePath CopyToPath
echo Example: mkflist w:\epgsim\html w:\api_2_5\testapp\code
goto end
:continue
echo Deleting old flist and filelist.c (if present)
del %1\flist
del %1\filelist.c
echo Building %1\flist
dir %1 /s /b /a-d >%1\flist
echo Building %1\filelist.c
buildfat.exe -r %1\ %1\flist %1\filelist.c
if not ERRORLEVEL 1 goto copyfiles
echo.
echo buildfat.exe returned error
goto end
:copyfiles
echo Backing up %2\filelist.c to %2\filelist.old
if "%OS%" == "Windows_NT" goto NTcopy1
rem copy %2\filelist.c %2\filelist.old /y
goto copy2
:NTcopy1
rem copy %2\filelist.c %2\filelist.old
:copy2
echo Copying %1\filelist.c to %2
if "%OS%" == "Windows_NT" goto NTcopy2
copy %1\filelist.c %2 /y
goto copyend
:NTcopy2
copy %1\filelist.c %2
:copyend
echo %0% COMPLETE
:end
echo.
pause

