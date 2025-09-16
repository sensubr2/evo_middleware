cd ..

md libraries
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




