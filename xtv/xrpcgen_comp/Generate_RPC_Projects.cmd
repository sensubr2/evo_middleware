:::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
:                                                                 :
: (C) 2005 NDS Technologies -- a subsidiary of News Corporation   :
:                                                                 :
: file name: Generate_RPC_project.cmd                             :
: author:    Dooby Harvey                                         :
: purpose:  For platforms with multiple XRPC projects, generates  :
:           code for all of them.                                 :
:                                                                 :
:::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
IF NOT "%1" == "" SET DIR=%1
SET DIR=%DIR:/=\%

cd ..\..
cd %DIR%
if %ERRORLEVEL% NEQ 0 GOTO END
:
: Run the config file to set all environment variables needed by Generator.
: The target %2 is the project name (PROJ_NAME) for example: skyplus
:
CALL XRPCGEN_config.cmd %2

:
: Clean the .mk file
:
del .\rpcdirs.mk


:
: Call the generator for each project.  Note that there are two cases:
: 1. Generate for all projects
: 2. Generate only for specified projects
:
IF "%XRPC_PROJECTS_TO_GENERATE%"=="all" (
	FOR %%f IN (.\input\*.txt) DO CALL Generate_RPC_Code.cmd %%~nf 
) ELSE (
	FOR %%f IN (%XRPC_PROJECTS_TO_GENERATE%) DO CALL Generate_RPC_Code.cmd %%f %TEST_TOOL%
)


:
: Generate a .mk file with a list of the generated directories.
: Note: assume that these are the directories that begin with 'XRPCGEN_'
:
ECHO:|SET /p=RPCDIRS :=>.\rpcdirs.mk
IF "%XRPC_PROJECTS_TO_GENERATE%"=="all" (
	FOR %%f IN (.\input\*.txt) DO ECHO:|SET /p=XRPCGEN_%%~nf>>.\rpcdirs.mk
) ELSE (
	FOR %%f IN (%XRPC_PROJECTS_TO_GENERATE%) DO ECHO:|SET /p=XRPCGEN_%%f>>.\rpcdirs.mk
)


ECHO.>>.\rpcdirs.mk

:END
echo XRPC Generation failed
exit 1

