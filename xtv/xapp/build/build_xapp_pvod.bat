cd test_tools\xapp\gui
cd..
cd gui
NMAKE -f "gui.mak" CFG="gui - Win32 PVOD" clean
cd..
cd exprojects
NMAKE -f "pc_osglue.mak" CFG="pc_osglue - Win32 PVOD" clean
NMAKE -f "xremote_msg.mak" CFG="xremote_msg - Win32 PVOD" clean
NMAKE -f "xrpc.mak" CFG="xrpc - Win32 PVOD" clean
cd..
cd middleware
NMAKE -f "middleware.mak" CFG="middleware - Win32 PVOD" clean
cd..
cd engine
NMAKE -f "xapp.mak" CFG="xapp - Win32 PVOD" clean
cd..
cd scripts
NMAKE -f "scripts.mak" CFG="scripts - Win32 PVOD" clean
cd..
md Libraries
cd gui
call vcvars32.bat
NMAKE -f "gui.mak" CFG="gui - Win32 PVOD"

cd..

del /F /Q  .\XAPP_TOOL\*.*
rd XAPP_TOOL

md XAPP_TOOL
copy .\Libraries\xapp.exe XAPP_TOOL
copy ..\..\inc\xtv1_037.h XAPP_TOOL
copy ..\..\inc\xtv1_037.h gui
copy ..\..\inc\xtv1_037.h libraries

copy ..\..\inc\xsignup.h XAPP_TOOL
copy ..\..\inc\xsignup.h  gui
copy ..\..\inc\xsignup.h  libraries

copy .\gui\channels.txt libraries
copy .\gui\channels.txt XAPP_TOOL

copy .\log_tool\DBNLmsgs.dll XAPP_TOOL
copy .\log_tool\DBNLmsgs.dll libraries

copy .\log_tool\LogTool.exe XAPP_TOOL
copy .\log_tool\LogTool.exe libraries

copy .\VDD.txt libraries
copy .\XTU570_XAPP_User_Manual.doc libraries

cd scripts
mkdir scripts_generated

cd ..




