@echo off

rem Modify MODULENAME for each sii module
rem Modify lib id in bakefile.bkl as the same as MODULENAME
set MODULENAME=base_headers

rem call main bat file
..\..\..\build_essentials\bakefile.bat %*
