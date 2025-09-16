:::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
:                                                                 :
: (C) 2005 NDS Technologies -- a subsidiary of News Corporation   :
:                                                                 :
: file name: Generate_XTV6_XRPC.cmd                                :
: author:    Mike Miller                                         :
: purpose:   Script which runs the XRPC generator and copies the  :
:            generated files, and some existing files into place. :
:                                                                 :
:::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::


: Directory of XRPC files
SET XRPCDIR=..
SET XRPC_TEMPDIR=C:\xrpc

: No Default. If things aren't defined... tough
IF NOT "%1" == "" SET DIR="%1"
IF NOT "%2" == "" SET PROJNAME=%2
IF NOT "%3" == "" SET TEST_TOOL=%3
IF NOT "%4" == "" SET COMPONENT=_%4
SET DIR=%DIR:/=\%
cd \
: When using forward slashes, we need to start from the root (and have quotes)
cd %DIR%
if %ERRORLEVEL% NEQ 0 GOTO END 

: Load the defaults for this project
CALL XRPCGEN_project_defs %TEST_TOOL%_%PROJNAME%

: Output directory
SET OUTPUTDIR=XRPCGEN_%TEST_TOOL%

: clean the workspace
rd /Q /S .\RPC_temp1
rd /Q /S .\RPC_temp2
rd /Q /S .\%OUTPUTDIR%

: Create the work directories
md .\RPC_temp1
md .\RPC_temp2
md .\%OUTPUTDIR%
md .\%OUTPUTDIR%\inc
md .\%OUTPUTDIR%\client
md .\%OUTPUTDIR%\client\src
md .\%OUTPUTDIR%\server
md .\%OUTPUTDIR%\server\src
md .\%OUTPUTDIR%\general
md .\%OUTPUTDIR%\general\src
md .\%OUTPUTDIR%\ExtInc

IF %PROJNAME% == astro SET PROJNAME=mor

: Copy the file names (sans path) from Tool_Proj.txt to new file h_list.txt
: Note: make sure to ignore commented lines beginning with '#'
FOR /F "eol=#" %%f IN (.\input\%TEST_TOOL%_%PROJNAME%%COMPONENT%.txt) DO ECHO %%~nxf >> .\RPC_temp1\h_list.txt
IF %ERRORLEVEL% NEQ 0 GOTO END

:
: Copy the input APIs listed in txt file to temporary directory.
: Note: make sure to ignore commented lines beginning with '#'
:
FOR /F "eol=#" %%f IN (.\input\%TEST_TOOL%_%PROJNAME%%COMPONENT%.txt) DO copy %%f RPC_temp1
IF %ERRORLEVEL% NEQ 0 GOTO END

:
: Copy the files of the RPC generator to temp2 directory
:
xcopy .\inc\NDSCodeGenerator.h .\RPC_temp2
IF %ERRORLEVEL% NEQ 0 GOTO END
xcopy .\src\NDSCodeGenerator.cpp .\RPC_temp2
IF %ERRORLEVEL% NEQ 0 GOTO END
xcopy .\src\XRPCfunctionsGenerator.cpp .\RPC_temp2
IF %ERRORLEVEL% NEQ 0 GOTO END
xcopy .\src\XOBJECTgenerator.cpp .\RPC_temp2
IF %ERRORLEVEL% NEQ 0 GOTO END

:
: Copy the scripts which do the comments parsing (a.k.a The Mike Miller scripts) to temp1 directory.
:
xcopy .\awk\indent.exe .\RPC_temp1
IF %ERRORLEVEL% NEQ 0 GOTO END
xcopy .\awk\awk.exe .\RPC_temp1
IF %ERRORLEVEL% NEQ 0 GOTO END
xcopy .\awk\rpccomments.awk .\RPC_temp1
IF %ERRORLEVEL% NEQ 0 GOTO END
xcopy .\awk\pre-comments.awk .\RPC_temp1
IF %ERRORLEVEL% NEQ 0 GOTO END
xcopy .\awk\cleanafterindent.awk .\RPC_temp1
IF %ERRORLEVEL% NEQ 0 GOTO END

:
: Run indent program on files to ensure uniform indentation
:
cd RPC_temp1
indent -br -di16 -bc -brs -cp30 -sob -npsl -l130 *.h
IF %ERRORLEVEL% NEQ 0 GOTO END

:
: Parse the RPC comments.  Also run the script that cleans side effects caused by indent.
: Place the result files in temp2 directory
:
FOR %%f IN (*.h) DO awk -f pre-comments.awk < %%f | awk -f rpccomments.awk | indent -br -di16 -bc -brs -cp30 -sob -npsl -l130 | awk -f cleanafterindent.awk > ..\RPC_temp2\%%f
IF %ERRORLEVEL% NEQ 0 GOTO END
cd ..

:
: Run the XRPC Generator
:
cd RPC_temp2
C:\CINT\cint -p %XRPC_PROJECT_DEFS% .\NDScodeGenerator.cpp ..\RPC_temp1\h_list.txt ..\%OUTPUTDIR% XRPCfunctionsGenerator.cpp XOBJECTgenerator.cpp
IF %ERRORLEVEL% NEQ 0 GOTO DYNAMIC_VIEW

:CONT_PRO
cd ..

:
: Remove the unneeded temp directories.
:
rd /Q /S .\RPC_temp1
rd /Q /S .\RPC_temp2

:
: move generated h files to inc directory.
:
move .\%OUTPUTDIR%\*.h .\%OUTPUTDIR%\inc
IF %ERRORLEVEL% NEQ 0 GOTO END

:
: Move client's generated files to client.
:
move .\%OUTPUTDIR%\rpc_client_files.mk .\%OUTPUTDIR%\client
IF %ERRORLEVEL% NEQ 0 GOTO END
move .\%OUTPUTDIR%\XRPC_client*.c .\%OUTPUTDIR%\Client\src
IF %ERRORLEVEL% NEQ 0 GOTO END

:
: Move server's generated files to server
:
move .\%OUTPUTDIR%\rpc_server_files.mk .\%OUTPUTDIR%\Server
IF %ERRORLEVEL% NEQ 0 GOTO END
move .\%OUTPUTDIR%\XRPC_Server*.c .\%OUTPUTDIR%\Server\src
IF %ERRORLEVEL% NEQ 0 GOTO END

:
: Move general generated files to general.
:
move .\%OUTPUTDIR%\XOBJECT_structs.c .\%OUTPUTDIR%\general\src
IF %ERRORLEVEL% NEQ 0 GOTO END

:
: Copy existing c files to general.
:
xcopy %XRPCDIR%\src\XOBJECT_basic.c .\%OUTPUTDIR%\general\src
IF %ERRORLEVEL% NEQ 0 GOTO END
xcopy %XRPCDIR%\src\XRPC.c .\%OUTPUTDIR%\general\src
IF %ERRORLEVEL% NEQ 0 GOTO END
xcopy %XRPCDIR%\src\XRPC_modules_main.c .\%OUTPUTDIR%\general\src
IF %ERRORLEVEL% NEQ 0 GOTO END

:
: Copy existing XRPC H files to inc directory.
:
xcopy %XRPCDIR%\inc\XOBJECT_basic.h .\%OUTPUTDIR%\inc
IF %ERRORLEVEL% NEQ 0 GOTO END
xcopy %XRPCDIR%\inc\XRPC.h .\%OUTPUTDIR%\inc
IF %ERRORLEVEL% NEQ 0 GOTO END
xcopy %XRPCDIR%\inc\XRPCgen.h .\%OUTPUTDIR%\inc
IF %ERRORLEVEL% NEQ 0 GOTO END

:
: Copy the original input H files to ExtInc directory.
: Note: ignore lines in <proj.txt> that begin with '#'.
:
FOR /F "eol=#" %%f IN (.\input\%TEST_TOOL%_%PROJNAME%%COMPONENT%.txt) DO copy %%f .\%OUTPUTDIR%\ExtInc
IF %ERRORLEVEL% NEQ 0 GOTO END

:
: pause to allow the user to read the log prints from the generator!
:
echo pause was removed from generate_xtv6_xrpc.cmd
: pause
echo XRPC Generation passed
exit 0


:::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
:                           THE END                               :
:::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
:END
echo XRPC Generation failed
exit 1


:
: Run the XRPC Generator in DYNAMIC VIEW
:

:DYNAMIC_VIEW
echo Copying XRPC to TEMP Directory %XRPC_TEMPDIR% (for Dynamic View)
:cp -v -r ..\..\..\xrpc %XRPC_TEMPDIR%
xcopy ..\..\..\xrpc %XRPC_TEMPDIR% /i /e /f /y
cd /D %XRPC_TEMPDIR%\xrpcgen\RPC_temp2
C:\CINT\cint.exe -p %XRPC_PROJECT_DEFS% ./NDScodeGenerator.cpp ../RPC_temp1/h_list.txt ../%OUTPUTDIR% XRPCfunctionsGenerator.cpp XOBJECTgenerator.cpp
IF %ERRORLEVEL% NEQ 0 GOTO END

echo Copying back XRPC from TEMP Directory %XRPC_TEMPDIR% (for Dynamic View)
cd /D %DIR%
:cp -v -r %XRPC_TEMPDIR%\xrpcgen\XRPCGEN_xapp .\
xcopy %XRPC_TEMPDIR%\xrpcgen\XRPCGEN_xapp .\XRPCGEN_xapp /s /i /e /f /y
echo Deleting TEMP Folder: %XRPC_TEMPDIR%(for Dynamic View)
rd /Q /S %XRPC_TEMPDIR%
cd RPC_temp2
GOTO CONT_PRO


