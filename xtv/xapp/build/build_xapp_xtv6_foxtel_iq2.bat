@echo off
cd ..

md libraries
md XAPP_TOOL

copy .\Libraries\xapp.exe XAPP_TOOL
copy ..\..\inc\xtv1_037.h XAPP_TOOL
copy ..\..\inc\xtv1_037.h gui
copy ..\..\inc\xtv1_037.h libraries

copy ..\..\inc\x37_gen.h XAPP_TOOL
copy ..\..\inc\x37_gen.h gui
copy ..\..\inc\x37_gen.h libraries

copy ..\..\inc\x37_proj.h XAPP_TOOL
copy ..\..\inc\x37_proj.h gui
copy ..\..\inc\x37_proj.h libraries

copy ..\..\inc\xsignup.h XAPP_TOOL
copy ..\..\inc\xsignup.h  gui
copy ..\..\inc\xsignup.h  libraries

copy .\gui\channels_foxtel.txt .\gui\channels.txt

copy .\gui\channels.txt libraries
copy .\gui\channels.txt XAPP_TOOL

copy .\log_tool\DBNLmsgs.dll XAPP_TOOL
copy .\log_tool\DBNLmsgs.dll libraries

copy .\log_tool\LogTool.exe XAPP_TOOL
copy .\log_tool\LogTool.exe libraries

copy .\gui\x37filter_foxtel.txt .\gui\x37filter.txt
copy .\gui\x37sort_foxtel.txt .\gui\x37sort.txt
copy .\gui\x37props_foxtel.txt .\gui\x37props.txt

copy .\gui\x37filter.txt libraries
copy .\gui\x37filter.txt XAPP_TOOL

copy .\gui\x37sort.txt libraries
copy .\gui\x37sort.txt XAPP_TOOL

copy .\gui\x37props.txt libraries
copy .\gui\x37props.txt XAPP_TOOL

copy .\VDD.txt libraries
copy .\XTU570_XAPP_User_Manual.doc libraries

cd .\libraries
mkdir report
copy ..\x-Auto_Report\xsl_file.xsl report
copy ..\x-Auto_Report\XTV.jpg report

cd ..\scripts
mkdir scripts_generated

cd ..

%WINDIR%\Microsoft.NET\Framework\v2.0.50727\msbuild.exe xapp_plus.sln /v:m %1 /p:Configuration="XTV6 FOXTEL" /p:DefineConstants="WIN32;_DEBUG;_LIB;XTVSER_CONFIG_PLATFORM_PC;XTVSER_CONFIG_PROJECT_SKY_PLUS;XAPP_PROJECT_PVOD;XTVSER_CONFIG_XTV_ROADMAP_5;XDEBUG_FLD_COMPILE_LEVEL;XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE;XREMOTEMSG_UDP;XAPP_PROJECT_XTV6;EzLogTool;XAPP_FOXTEL;XTVSER_SUPPORT_OLD_IP_NAMES;SCRIPTS_FOXTEL;FOXTEL_XLOC_PARSER;"


