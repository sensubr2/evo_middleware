:::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
:                                                                 :
: (C) 2005 NDS Technologies -- a subsidiary of News Corporation   :
:                                                                 :
: file name: Generate_RPC_Code.cmd                                :
: author:    Dooby Harvey                                         :
: purpose:   Script which runs the XRPC generator and copies the  :
:            generated files, and some existing files into place. :
:                                                                 :
:::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::

:
: Directory of XRPC files
:
SET XRPCDIR=..

:
: Set current project name from first command line parameter.
: If there is no parameter, default name is "files"
:
SET PROJNAME=files
SET TEST_TOOL=xapp
IF NOT "%1" == "" SET PROJNAME=%1
IF NOT "%2" == "" SET TEST_TOOL=%2

:
: Set the definitions in XRPCGEN_project_defs
:
CALL XRPCGEN_project_defs %PROJNAME%

:
: Set name of output directory.
: If there is no project name, default name is "XRPCGEN_files"
:
:SET OUTPUTDIR=XRPCGEN_%PROJNAME%

SET OUTPUTDIR=XRPCGEN_%TEST_TOOL%

:
: clean the workspace
:
rd /Q /S .\RPC_temp1
rd /Q /S .\RPC_temp2
rd /Q /S .\%OUTPUTDIR%

:
: Create the work directories
:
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

:
: Copy the file names (sans path) from <proj>.txt to new file h_list.txt
: Note: make sure to ignore commented lines beginning with '#'
:
FOR /F "eol=#" %%f IN (.\input\%PROJNAME%.txt) DO ECHO %%~nxf >> .\RPC_temp1\h_list.txt

:
: Copy the input APIs listed in txt file to temporary directory.
: Note: make sure to ignore commented lines beginning with '#'
:
FOR /F "eol=#" %%f IN (.\input\%PROJNAME%.txt) DO copy %%f RPC_temp1

:
: Copy the files of the RPC generator to temp2 directory
:
xcopy .\inc\NDSCodeGenerator.h .\RPC_temp2
xcopy .\src\NDSCodeGenerator.cpp .\RPC_temp2
xcopy .\src\XRPCfunctionsGenerator.cpp .\RPC_temp2
xcopy .\src\XOBJECTgenerator.cpp .\RPC_temp2

:
: Copy the scripts which do the comments parsing (a.k.a The Mike Miller scripts) to temp1 directory.
:
xcopy .\awk\indent.exe .\RPC_temp1
xcopy .\awk\awk.exe .\RPC_temp1
xcopy .\awk\rpccomments.awk .\RPC_temp1
xcopy .\awk\pre-comments.awk .\RPC_temp1
xcopy .\awk\cleanafterindent.awk .\RPC_temp1

:
: Run indent program on files to ensure uniform indentation
:
cd RPC_temp1
indent -br -di16 -bc -brs -cp30 -sob -npsl -l130 *.h

:
: Parse the RPC comments.  Also run the script that cleans side effects caused by indent.
: Place the result files in temp2 directory
:
FOR %%f IN (*.h) DO awk -f pre-comments.awk < %%f | awk -f rpccomments.awk | indent -br -di16 -bc -brs -cp30 -sob -npsl -l130 | awk -f cleanafterindent.awk > ..\RPC_temp2\%%f
cd ..

:
: Run the XRPC Generator
:
cd RPC_temp2
C:\CINT\cint -p %XRPC_PROJECT_DEFS% .\NDScodeGenerator.cpp ..\RPC_temp1\h_list.txt ..\%OUTPUTDIR% XRPCfunctionsGenerator.cpp XOBJECTgenerator.cpp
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

:
: Move client's generated files to client.
:
move .\%OUTPUTDIR%\rpc_client_files.mk .\%OUTPUTDIR%\client
move .\%OUTPUTDIR%\XRPC_client*.c .\%OUTPUTDIR%\Client\src

:
: Move server's generated files to server
:
move .\%OUTPUTDIR%\rpc_server_files.mk .\%OUTPUTDIR%\Server
move .\%OUTPUTDIR%\XRPC_Server*.c .\%OUTPUTDIR%\Server\src

:
: Move general generated files to general.
:
move .\%OUTPUTDIR%\XOBJECT_structs.c .\%OUTPUTDIR%\general\src

:
: Copy existing c files to general.
:
xcopy %XRPCDIR%\src\XOBJECT_basic.c .\%OUTPUTDIR%\general\src
xcopy %XRPCDIR%\src\XRPC.c .\%OUTPUTDIR%\general\src
xcopy %XRPCDIR%\src\XRPC_modules_main.c .\%OUTPUTDIR%\general\src

:
: Copy existing XRPC H files to inc directory.
:
xcopy %XRPCDIR%\inc\XOBJECT_basic.h .\%OUTPUTDIR%\inc
xcopy %XRPCDIR%\inc\XRPC.h .\%OUTPUTDIR%\inc
xcopy %XRPCDIR%\inc\XRPCgen.h .\%OUTPUTDIR%\inc

:
: Copy the original input H files to ExtInc directory.
: Note: ignore lines in <proj.txt> that begin with '#'.
:
FOR /F "eol=#" %%f IN (.\input\%PROJNAME%.txt) DO copy %%f .\%OUTPUTDIR%\ExtInc

:
: pause to allow the user to read the log prints from the generator!
:
echo remove pause from generate_rpc_code.cmd
:pause


:::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
:                           THE END                               :
:::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
