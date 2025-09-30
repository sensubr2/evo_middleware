@REM set the path to find dos2unix.exe
set PATH=.\putty;.\tools\cots\cygwin_win32\usr\bin;%PATH%;

@REM get the linux host name:
@rem IF DEFINED %1 SET LINUX_HOST=%1 ELSE SET LINUX_HOST=rambo.il.nds.com
SET LINUX_HOST=rambo.il.nds.com

@REM get view tag:
@FOR /F "tokens=*" %%A in ('"cleartool pwv -short -wdview"') DO SET VIEW_TAG=%%A
set PRIVATE_SESSION_FILE_NAME=linuxbuild_%VIEW_TAG%.session
set PRIVATE_SESSION_FILE_PATH=.\putty\sessions\%PRIVATE_SESSION_FILE_NAME%

IF EXIST %PRIVATE_SESSION_FILE_PATH% GOTO run_putty
@REM write the startup script into the putty session file:
set REMOTE_COMMAND=/usr/atria/bin/cleartool%%^20startview%%^20%VIEW_TAG%;cd%%^20/view/%VIEW_TAG%/vobs/FUSIONOS_2/HOTPLUG_HELPER/build;exec%%^20bash
set SESSION_FILE_PATH=.\putty\sessions\linuxbuild.session

FOR /F "tokens=*" %%A IN (%SESSION_FILE_PATH%) DO @(
IF "%%A"=="RemoteCommand\\" (ECHO RemoteCommand\%REMOTE_COMMAND%\>>%PRIVATE_SESSION_FILE_PATH%) ELSE (ECHO %%A>>%PRIVATE_SESSION_FILE_PATH%)
)

@REM convert the file to unix format:
dos2unix -U %PRIVATE_SESSION_FILE_PATH%

:run_putty
start .\putty\putty.exe -ssh -agent -load "%PRIVATE_SESSION_FILE_NAME%" %USERNAME%@%LINUX_HOST%
