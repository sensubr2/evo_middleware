@echo off
scandeps.exe @w:\bldopt.inc -config jscript.bd -Define API=30 -Define ZEG02MS -Define _ICC w:\iengine\jscript\code\*.c -Output jscript.bd
