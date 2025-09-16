# Microsoft Developer Studio Project File - Name="gui" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Application" 0x0101

CFG=gui - Win32 XTV6
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "gui.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "gui.mak" CFG="gui - Win32 XTV6"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "gui - Win32 PVOD" (based on "Win32 (x86) Application")
!MESSAGE "gui - Win32 PVOD FOXTEL" (based on "Win32 (x86) Application")
!MESSAGE "gui - Win32 XTV6" (based on "Win32 (x86) Application")
!MESSAGE "gui - Win32 XTV6 FOXTEL" (based on "Win32 (x86) Application")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
MTL=midl.exe
RSC=rc.exe

!IF  "$(CFG)" == "gui - Win32 PVOD"

# PROP BASE Use_MFC 6
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "gui___Win32_PVOD"
# PROP BASE Intermediate_Dir "gui___Win32_PVOD"
# PROP BASE Ignore_Export_Lib 0
# PROP BASE Target_Dir ""
# PROP Use_MFC 6
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "gui___Win32_PVOD"
# PROP Intermediate_Dir "gui___Win32_PVOD"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MDd /W3 /Gm /GX /ZI /Od /I ".\\" /I ".\Inc" /I "..\Inc" /I "..\xrpc\sky\inc" /I ".\X37_APIs\src" /I ".\X37_APIs\inc" /I "..\..\..\xremote_msg\inc" /I "..\MWWrapper\Inc" /I "..\XRPC\Inc" /I "..\..\..\inc" /I "..\..\..\pscser\inc" /I "..\..\..\..\include" /I "..\..\..\xrpc\inc" /I "..\..\..\coreporting\opentv\inc" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_AFXDLL" /D "_MBCS" /D "WIN32_NO_STATUS" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XAPP_PROJECT_RCM_ON_2SR" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XTVSER_CONFIG_XTV_ROADMAP_5" /FR /FD /GZ /c
# ADD CPP /nologo /MDd /W3 /Gm /GX /ZI /Od /I ".\\" /I ".\Inc" /I "..\Inc" /I "..\xrpc\sky\inc" /I ".\x37_apis\src" /I ".\x37_apis\inc" /I ".\x37_props\src" /I ".\x37_props\inc" /I "..\..\..\xremote_msg\inc" /I "..\middleware\inc" /I "..\xrpc\inc" /I "..\..\..\inc" /I "..\..\..\pscser\inc" /I "..\..\..\xpsched\inc" /I "..\..\..\xpvr\inc" /I "..\..\..\..\include" /I "..\..\..\xrpc\inc" /I "..\..\..\coreporting\opentv\inc" /I "..\engine\inc" /I "..\scripts\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_AFXDLL" /D "_MBCS" /D "WIN32_NO_STATUS" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XAPP_PROJECT_PVOD" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D "XAPP_PROJECT_USE_RCM" /FR /FD /GZ /c
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x409 /d "_DEBUG" /d "_AFXDLL"
# ADD RSC /l 0x409 /d "_DEBUG" /d "_AFXDLL"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 ws2_32.lib /nologo /subsystem:windows /debug /machine:I386 /out:"..\Libraries/xapp.exe" /pdbtype:sept /libpath:"..\Libraries"
# ADD LINK32 DBNLmsgs.lib /nologo /subsystem:windows /debug /machine:I386 /nodefaultlib:"RemiderDialogPopUp.obj" /out:"..\Libraries/xapp.exe" /pdbtype:sept /libpath:"..\log_tool"
# SUBTRACT LINK32 /nodefaultlib

!ELSEIF  "$(CFG)" == "gui - Win32 PVOD FOXTEL"

# PROP BASE Use_MFC 6
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "gui___Win32_PVOD_FOXTEL"
# PROP BASE Intermediate_Dir "gui___Win32_PVOD_FOXTEL"
# PROP BASE Ignore_Export_Lib 0
# PROP BASE Target_Dir ""
# PROP Use_MFC 6
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "gui___Win32_PVOD_FOXTEL"
# PROP Intermediate_Dir "gui___Win32_PVOD_FOXTEL"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MDd /W3 /Gm /GX /ZI /Od /I ".\\" /I ".\Inc" /I "..\Inc" /I "..\xrpc\sky\inc" /I ".\x37_apis\src" /I ".\x37_apis\inc" /I ".\x37_props\src" /I ".\x37_props\inc" /I "..\..\..\xremote_msg\inc" /I "..\middleware\inc" /I "..\xrpc\inc" /I "..\..\..\inc" /I "..\..\..\pscser\inc" /I "..\..\..\..\include" /I "..\..\..\xrpc\inc" /I "..\..\..\coreporting\opentv\inc" /I "..\engine\inc" /I "..\scripts\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_AFXDLL" /D "_MBCS" /D "WIN32_NO_STATUS" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XAPP_PROJECT_PVOD" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D "XAPP_PROJECT_USE_RCM" /FR /FD /GZ /c
# ADD CPP /nologo /MDd /W3 /Gm /GX /ZI /Od /I ".\\" /I ".\Inc" /I "..\Inc" /I "..\xrpc\foxtel\inc" /I ".\x37_apis\src" /I ".\x37_apis\inc" /I ".\x37_props\src" /I ".\x37_props\inc" /I "..\..\..\xremote_msg\inc" /I "..\middleware\inc" /I "..\xrpc\inc" /I "..\..\..\inc" /I "..\..\..\xpsched\inc" /I "..\..\..\pscser\inc" /I "..\..\..\..\include" /I "..\..\..\xrpc\inc" /I "..\..\..\coreporting\opentv\inc" /I "..\engine\inc" /I "..\scripts\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_AFXDLL" /D "_MBCS" /D "WIN32_NO_STATUS" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XAPP_PROJECT_PVOD" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D "XAPP_PROJECT_USE_RCM" /FR /FD /I /GZ "..\..\..\pscser\inc" /c
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x409 /d "_DEBUG" /d "_AFXDLL"
# ADD RSC /l 0x409 /d "_DEBUG" /d "_AFXDLL"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 DBNLmsgs.lib /nologo /subsystem:windows /debug /machine:I386 /out:"..\Libraries/xapp.exe" /pdbtype:sept /libpath:"..\log_tool"
# ADD LINK32 DBNLmsgs.lib /nologo /subsystem:windows /debug /machine:I386 /out:"..\Libraries/xapp.exe" /pdbtype:sept /libpath:"..\log_tool"

!ELSEIF  "$(CFG)" == "gui - Win32 XTV6"

# PROP BASE Use_MFC 6
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "gui___Win32_XTV6"
# PROP BASE Intermediate_Dir "gui___Win32_XTV6"
# PROP BASE Ignore_Export_Lib 0
# PROP BASE Target_Dir ""
# PROP Use_MFC 6
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "gui___Win32_XTV6"
# PROP Intermediate_Dir "gui___Win32_XTV6"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MDd /W3 /Gm /GX /ZI /Od /I ".\\" /I ".\Inc" /I "..\Inc" /I "..\xrpc\sky\inc" /I ".\x37_apis\src" /I ".\x37_apis\inc" /I ".\x37_props\src" /I ".\x37_props\inc" /I "..\..\..\xremote_msg\inc" /I "..\middleware\inc" /I "..\xrpc\inc" /I "..\..\..\inc" /I "..\..\..\pscser\inc" /I "..\..\..\xpsched\inc" /I "..\..\..\xpvr\inc" /I "..\..\..\..\include" /I "..\..\..\xrpc\inc" /I "..\..\..\coreporting\opentv\inc" /I "..\engine\inc" /I "..\scripts\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_AFXDLL" /D "_MBCS" /D "WIN32_NO_STATUS" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XAPP_PROJECT_PVOD" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D "XAPP_PROJECT_USE_RCM" /FR /FD /GZ /c
# ADD CPP /nologo /MDd /W3 /Gm /GX /ZI /Od /I ".\\" /I ".\Inc" /I "..\Inc" /I "..\xrpc\skyplus\inc" /I ".\x37_apis\src" /I ".\x37_apis\inc" /I ".\x37_props\src" /I ".\x37_props\inc" /I "..\..\..\rcm\plugins_repository\generic\inc" /I "..\..\..\rcm\framework\rcm_utils\inc" /I "..\..\xremote_msg\inc" /I "..\middleware\inc" /I "..\xrpc\inc" /I "..\..\..\inc" /I "..\..\..\pscser\inc" /I "..\..\..\xpsched\inc" /I "..\..\..\xpvr\inc" /I "..\..\..\..\include" /I "..\..\xrpc\inc" /I "..\..\..\coreporting\opentv\inc" /I "..\engine\inc" /I "..\scripts\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_AFXDLL" /D "_MBCS" /D "WIN32_NO_STATUS" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XAPP_PROJECT_PVOD" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D "XAPP_PROJECT_USE_RCM" /D "XAPP_PROJECT_XTV6" /FR /FD /GZ /c
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x409 /d "_DEBUG" /d "_AFXDLL"
# ADD RSC /l 0x409 /d "_DEBUG" /d "_AFXDLL"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 DBNLmsgs.lib /nologo /subsystem:windows /debug /machine:I386 /nodefaultlib:"RemiderDialogPopUp.obj" /out:"..\Libraries/xapp.exe" /pdbtype:sept /libpath:"..\log_tool"
# SUBTRACT BASE LINK32 /nodefaultlib
# ADD LINK32 DBNLmsgs.lib wsock32.lib /nologo /subsystem:windows /debug /machine:I386 /nodefaultlib:"RemiderDialogPopUp.obj" /out:"..\Libraries/xapp.exe" /pdbtype:sept /libpath:"..\log_tool"
# SUBTRACT LINK32 /nodefaultlib

!ELSEIF  "$(CFG)" == "gui - Win32 XTV6 FOXTEL"

# PROP BASE Use_MFC 6
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "gui___Win32_XTV6_FOXTEL"
# PROP BASE Intermediate_Dir "gui___Win32_XTV6_FOXTEL"
# PROP BASE Ignore_Export_Lib 0
# PROP BASE Target_Dir ""
# PROP Use_MFC 6
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "gui___Win32_XTV6_FOXTEL"
# PROP Intermediate_Dir "gui___Win32_XTV6_FOXTEL"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MDd /W3 /Gm /GX /ZI /Od /I ".\\" /I ".\Inc" /I "..\Inc" /I "..\xrpc\foxtel\inc" /I ".\x37_apis\src" /I ".\x37_apis\inc" /I ".\x37_props\src" /I ".\x37_props\inc" /I "..\..\..\xremote_msg\inc" /I "..\middleware\inc" /I "..\xrpc\inc" /I "..\..\..\inc" /I "..\..\..\xpsched\inc" /I "..\..\..\pscser\inc" /I "..\..\..\..\include" /I "..\..\..\xrpc\inc" /I "..\..\..\coreporting\opentv\inc" /I "..\engine\inc" /I "..\scripts\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_AFXDLL" /D "_MBCS" /D "WIN32_NO_STATUS" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XAPP_PROJECT_PVOD" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D "XAPP_PROJECT_USE_RCM" /FR /FD /I /GZ "..\..\..\pscser\inc" /c
# ADD CPP /nologo /MDd /W3 /Gm /GX /ZI /Od /I ".\\" /I ".\Inc" /I "..\Inc" /I "..\xrpc\foxtel\inc" /I ".\x37_apis\src" /I ".\x37_apis\inc" /I ".\x37_props\src" /I ".\x37_props\inc" /I "..\..\..\rcm\plugins_repository\generic\inc" /I "..\..\..\rcm\framework\rcm_utils\inc" /I "..\..\..\xremote_msg\inc" /I "..\middleware\inc" /I "..\xrpc\inc" /I "..\..\..\inc" /I "..\..\..\xpsched\inc" /I "..\..\..\pscser\inc" /I "..\..\..\xpvr\inc" /I "..\..\..\..\include" /I "..\..\..\xrpc\inc" /I "..\..\..\coreporting\opentv\inc" /I "..\engine\inc" /I "..\scripts\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_AFXDLL" /D "_MBCS" /D "WIN32_NO_STATUS" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XAPP_PROJECT_PVOD" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D "XAPP_PROJECT_USE_RCM" /D "XAPP_PROJECT_XTV6" /FR /FD /I /GZ "..\..\..\pscser\inc" /c
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x409 /d "_DEBUG" /d "_AFXDLL"
# ADD RSC /l 0x409 /d "_DEBUG" /d "_AFXDLL"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 DBNLmsgs.lib /nologo /subsystem:windows /debug /machine:I386 /out:"..\Libraries/xapp.exe" /pdbtype:sept /libpath:"..\log_tool"
# ADD LINK32 DBNLmsgs.lib /nologo /subsystem:windows /debug /machine:I386 /out:"..\Libraries/xapp.exe" /pdbtype:sept /libpath:"..\log_tool"

!ENDIF 

# Begin Target

# Name "gui - Win32 PVOD"
# Name "gui - Win32 PVOD FOXTEL"
# Name "gui - Win32 XTV6"
# Name "gui - Win32 XTV6 FOXTEL"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\src\add_crid.cpp
# End Source File
# Begin Source File

SOURCE=.\src\catalog_page.cpp
# End Source File
# Begin Source File

SOURCE=.\Src\catalog_props_list.cpp
# End Source File
# Begin Source File

SOURCE=.\src\color_edit.cpp
# End Source File
# Begin Source File

SOURCE=.\src\color_static_st.cpp
# End Source File
# Begin Source File

SOURCE=.\src\com_port.cpp
# End Source File
# Begin Source File

SOURCE=.\src\conflict_dlg.cpp
# End Source File
# Begin Source File

SOURCE=.\src\delete_confirm.cpp
# End Source File
# Begin Source File

SOURCE=.\src\edit_crids.cpp
# End Source File
# Begin Source File

SOURCE=.\src\event_data.cpp
# End Source File
# Begin Source File

SOURCE=.\src\event_display_page.cpp
# End Source File
# Begin Source File

SOURCE=.\src\hscroll_list_box.cpp
# End Source File
# Begin Source File

SOURCE=.\src\init_signup_crids.cpp
# End Source File
# Begin Source File

SOURCE=.\Src\log.cpp
# ADD CPP /I ".."
# End Source File
# Begin Source File

SOURCE=.\src\manual_recording.cpp
# End Source File
# Begin Source File

SOURCE=.\src\mylist_ctrl.cpp
# End Source File
# Begin Source File

SOURCE=.\src\notify.cpp
# End Source File
# Begin Source File

SOURCE=.\src\props_parser.cpp
# End Source File
# Begin Source File

SOURCE=.\src\pvr_functions.cpp
# End Source File
# Begin Source File

SOURCE=.\src\quota.cpp
# End Source File
# Begin Source File

SOURCE=.\src\rb_info.cpp
# End Source File
# Begin Source File

SOURCE=.\src\RB_OSD.cpp
# End Source File
# Begin Source File

SOURCE=.\src\RemiderDialogPopUp.cpp
# End Source File
# Begin Source File

SOURCE=.\src\sched_page.cpp
# End Source File
# Begin Source File

SOURCE=.\src\script_config.cpp
# End Source File
# Begin Source File

SOURCE=.\src\scripts.cpp
# End Source File
# Begin Source File

SOURCE=.\src\segmentation.cpp
# End Source File
# Begin Source File

SOURCE=.\Src\setup.cpp
# End Source File
# Begin Source File

SOURCE=.\src\signup_add_dlg.cpp
# End Source File
# Begin Source File

SOURCE=.\src\signup_check_secondary_props_dlg.cpp
# End Source File
# Begin Source File

SOURCE=.\src\signup_crid_list.cpp
# End Source File
# Begin Source File

SOURCE=.\src\signup_hdr_props.cpp
# End Source File
# Begin Source File

SOURCE=.\src\signup_update_dlg.cpp
# End Source File
# Begin Source File

SOURCE=.\src\startScriptgen.cpp
# End Source File
# Begin Source File

SOURCE=.\StdAfx.cpp
# ADD CPP /Yc"stdafx.h"
# End Source File
# Begin Source File

SOURCE=.\src\testappl.cpp
# End Source File
# Begin Source File

SOURCE=.\testAppl.rc
# End Source File
# Begin Source File

SOURCE=.\src\testappl_dlg.cpp
# End Source File
# Begin Source File

SOURCE=.\src\tuning_options.cpp
# End Source File
# Begin Source File

SOURCE=.\src\x37apis.cpp
# End Source File
# Begin Source File

SOURCE=.\src\x37props.cpp
# End Source File
# Begin Source File

SOURCE=..\engine\src\xapp_live.c
# End Source File
# Begin Source File

SOURCE=.\src\xpush_page.cpp
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=.\ets_ipc.h
# End Source File
# Begin Source File

SOURCE=.\RemiderDialogPopUp.h
# End Source File
# Begin Source File

SOURCE=.\Resource.h
# End Source File
# Begin Source File

SOURCE=.\script_config.h
# End Source File
# End Group
# Begin Group "Resource Files"

# PROP Default_Filter "ico;cur;bmp;dlg;rc2;rct;bin;rgs;gif;jpg;jpeg;jpe"
# Begin Source File

SOURCE=.\res\BlankIcon.ico
# End Source File
# Begin Source File

SOURCE=.\res\cursor1.cur
# End Source File
# Begin Source File

SOURCE=.\res\cursor2.cur
# End Source File
# Begin Source File

SOURCE=.\res\gui.ico
# End Source File
# Begin Source File

SOURCE=.\res\KeepIcon.ico
# End Source File
# Begin Source File

SOURCE=.\res\Nds.ico
# End Source File
# Begin Source File

SOURCE=.\res\RecordIcon.ico
# End Source File
# Begin Source File

SOURCE=.\res\ReminderIcon.ico
# End Source File
# Begin Source File

SOURCE=.\res\TestAppl.ico
# End Source File
# End Group
# Begin Source File

SOURCE=..\engine\channels.txt
# End Source File
# Begin Source File

SOURCE=.\src\coronys_test.asp
# End Source File
# Begin Source File

SOURCE=.\ReadMe.txt
# End Source File
# End Target
# End Project
# Section gui : {7BF80981-BF32-101A-8BBB-00AA00300CAB}
# 	2:5:Class:CPicture
# 	2:10:HeaderFile:picture.h
# 	2:8:ImplFile:picture.cpp
# End Section
# Section gui : {00028C00-0000-0000-0000-000000000046}
# 	2:21:DefaultSinkHeaderFile:msdgridctrl.h
# 	2:16:DefaultSinkClass:CMsDgridCtrl
# End Section
# Section gui : {62527ED1-3B11-4D68-A9AA-A3A01D7C2852}
# 	2:21:DefaultSinkHeaderFile:ets_ipc.h
# 	2:16:DefaultSinkClass:CETS_IPC
# End Section
# Section gui : {F4392540-0CFE-101B-B22E-00AA0037B2FC}
# 	2:5:Class:CGridCtrl
# 	2:10:HeaderFile:gridctrl.h
# 	2:8:ImplFile:gridctrl.cpp
# End Section
# Section gui : {A8C3B720-0B5A-101B-B22E-00AA0037B2FC}
# 	2:21:DefaultSinkHeaderFile:gridctrl.h
# 	2:16:DefaultSinkClass:CGridCtrl
# End Section
# Section gui : {BEF6E003-A874-101A-8BBA-00AA00300CAB}
# 	2:5:Class:COleFont
# 	2:10:HeaderFile:font.h
# 	2:8:ImplFile:font.cpp
# End Section
# Section gui : {882A02EB-8CB9-468C-84E1-15796CD7264C}
# 	2:5:Class:CETS_IPC
# 	2:10:HeaderFile:ets_ipc.h
# 	2:8:ImplFile:ets_ipc.cpp
# End Section
# Section gui : {00028C02-0000-0000-0000-000000000046}
# 	2:5:Class:CMsDgridCtrl
# 	2:10:HeaderFile:msdgridctrl.h
# 	2:8:ImplFile:msdgridctrl.cpp
# End Section
