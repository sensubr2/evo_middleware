@echo off
scandeps.exe @w:\bldopt.inc -Define API=30 -Define ZEG02MS -Define _ICC w:\iengine\browser\code\*.c -Output b_30.dep
