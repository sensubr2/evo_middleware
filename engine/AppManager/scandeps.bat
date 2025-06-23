@echo off
scandeps.exe @w:\bldopt.inc -config appmgr.bd -Define API=30 -Define _ICC w:\iengine\appmgr\code\*.c -Output appmgr_30.dep
