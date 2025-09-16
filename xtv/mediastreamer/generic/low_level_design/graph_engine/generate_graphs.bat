@echo on


cd ..\..\
if exist graph_engine_code_gen.exe del -q graph_engine_code_gen.exe
set VC6_INSTALL_DIR=c:\Program Files\Microsoft Visual Studio
if exist "%VC6_INSTALL_DIR%\VC98\Bin\VCVARS32.Bat" call "%VC6_INSTALL_DIR%\VC98\Bin\VCVARS32.Bat"
set VC6_INSTALL_DIR=c:\Program Files\Microsoft Visual Studio 10.0
if exist "%VC6_INSTALL_DIR%\VC\Bin\VCVARS32.Bat" call "%VC6_INSTALL_DIR%\VC\Bin\VCVARS32.Bat"
set VC6_INSTALL_DIR=c:\Program Files (x86)\Microsoft Visual Studio 10.0
if exist "%VC6_INSTALL_DIR%\VC\Bin\VCVARS32.Bat" call "%VC6_INSTALL_DIR%\VC\Bin\VCVARS32.Bat"
set VC6_INSTALL_DIR=c:\Program Files\Microsoft Visual Studio 9.0
if exist "%VC6_INSTALL_DIR%\VC\Bin\VCVARS32.Bat" call "%VC6_INSTALL_DIR%\VC\Bin\VCVARS32.Bat"
set VC6_INSTALL_DIR=C:\Program Files (x86)\Microsoft Visual Studio 9.0
if exist "%VC6_INSTALL_DIR%\VC\Bin\VCVARS32.Bat" call "%VC6_INSTALL_DIR%\VC\Bin\VCVARS32.Bat"

::  Visual Studio Community 2022 Edition
set VC6_INSTALL_DIR=C:\Program Files\Microsoft Visual Studio\2022\Community
if exist "%VC6_INSTALL_DIR%\VC\Auxiliary\Build\VCVARS32.Bat" call "%VC6_INSTALL_DIR%\VC\Auxiliary\Build\VCVARS32.Bat"

cl /DWIN32 tools\graph_engine_code_gen\src\graph_engine_code_gen.c -o graph_engine_code_gen.exe
echo Generating code...
echo.
graph_engine_code_gen.exe MS low_level_design/graph_engine/GRAPHS.XML inc/graphs.h  src/graphs.c inc/graphs_definitions.h
if %ERRORLEVEL% NEQ 0 goto CODE_GEN_ERROR
del graph_engine_code_gen*

set ERRCODE=0
goto EOF

:VC_ERROR
echo Could not find Visual Studio 6 installation at %VC6_INSTALL_DIR%
echo Please install Visual Studio 6 at this directory
pause
set ERRCODE=45
goto EOF

:CODE_GEN_ERROR
echo Failed to generate files
del graph_engine_code_gen*
pause
set ERRCODE=13
goto EOF

:EOF

pause
exit /B %ERRCODE%