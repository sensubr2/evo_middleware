# Microsoft Developer Studio Project File - Name="scripts" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=scripts - Win32 XTV6
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "scripts.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "scripts.mak" CFG="scripts - Win32 XTV6"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "scripts - Win32 PVOD" (based on "Win32 (x86) Static Library")
!MESSAGE "scripts - Win32 PVOD FOXTEL" (based on "Win32 (x86) Static Library")
!MESSAGE "scripts - Win32 XTV6" (based on "Win32 (x86) Static Library")
!MESSAGE "scripts - Win32 XTV6 FOXTEL" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "scripts - Win32 PVOD"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "scripts___Win32_PVOD"
# PROP BASE Intermediate_Dir "scripts___Win32_PVOD"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "scripts___Win32_PVOD"
# PROP Intermediate_Dir "scripts___Win32_PVOD"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\XRPC\inc" /I "..\XRPC\sky\inc" /I "..\..\..\inc" /I "..\..\..\xrpc\general\inc" /I "..\xrpc\sky\inc" /I "..\..\..\xremotemsg\inc" /I "..\..\..\..\include" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /FR /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\xrpc\inc" /I "..\xprc\sky\inc" /I "..\..\..\inc" /I "..\..\..\xrpc\general\inc" /I "..\xrpc\sky\inc" /I "..\..\..\..\include" /I "..\engine\inc" /I "..\middleware\inc" /I "..\gui\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /FR /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "scripts - Win32 PVOD FOXTEL"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "scripts___Win32_PVOD_FOXTEL"
# PROP BASE Intermediate_Dir "scripts___Win32_PVOD_FOXTEL"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "scripts___Win32_PVOD_FOXTEL"
# PROP Intermediate_Dir "scripts___Win32_PVOD_FOXTEL"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\xrpc\inc" /I "..\xprc\sky\inc" /I "..\..\..\inc" /I "..\..\..\xrpc\general\inc" /I "..\xrpc\sky\inc" /I "..\..\..\..\include" /I "..\engine\inc" /I "..\middleware\inc" /I "..\gui\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /FR /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\xrpc\inc" /I "..\xprc\foxtel\inc" /I "..\..\..\inc" /I "..\..\..\xrpc\general\inc" /I "..\xrpc\foxtel\inc" /I "..\..\..\..\include" /I "..\engine\inc" /I "..\middleware\inc" /I "..\gui\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "SCRIPTS_FOXTEL" /FR /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "scripts - Win32 XTV6"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "scripts___Win32_XTV6"
# PROP BASE Intermediate_Dir "scripts___Win32_XTV6"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "scripts___Win32_XTV6"
# PROP Intermediate_Dir "scripts___Win32_XTV6"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\xrpc\inc" /I "..\xprc\sky\inc" /I "..\..\..\inc" /I "..\..\..\xrpc\general\inc" /I "..\xrpc\sky\inc" /I "..\..\..\..\include" /I "..\engine\inc" /I "..\middleware\inc" /I "..\gui\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /FR /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\xrpc\inc" /I "..\xprc\skyplus\inc" /I "..\..\..\inc" /I "..\..\xrpc\general\inc" /I "..\..\..\rcm\plugins_repository\generic\inc" /I "..\..\..\rcm\framework\rcm_utils\inc" /I "..\..\..\xpvr\inc" /I "..\xrpc\skyplus\inc" /I "..\..\..\..\include" /I "..\engine\inc" /I "..\middleware\inc" /I "..\gui\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XAPP_PROJECT_XTV6" /D "XTVSER_CONFIG_XTV_ROADMAP_5" /FR /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "scripts - Win32 XTV6 FOXTEL"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "scripts___Win32_XTV6_FOXTEL"
# PROP BASE Intermediate_Dir "scripts___Win32_XTV6_FOXTEL"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "scripts___Win32_XTV6_FOXTEL"
# PROP Intermediate_Dir "scripts___Win32_XTV6_FOXTEL"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\xrpc\inc" /I "..\xprc\foxtel\inc" /I "..\..\..\inc" /I "..\..\..\xrpc\general\inc" /I "..\xrpc\foxtel\inc" /I "..\..\..\..\include" /I "..\engine\inc" /I "..\middleware\inc" /I "..\gui\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XTVSER_CONFIG_PROJECT_FOXTEL_SCRIPT" /FR /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\xrpc\inc" /I "..\xprc\foxtel\inc" /I "..\..\..\inc" /I "..\..\..\xrpc\general\inc" /I "..\..\..\rcm\plugins_repository\generic\inc" /I "..\..\..\rcm\framework\rcm_utils\inc" /I "..\..\..\xpvr\inc" /I "..\xrpc\foxtel\inc" /I "..\..\..\..\include" /I "..\engine\inc" /I "..\middleware\inc" /I "..\gui\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D "SCRIPTS_FOXTEL" /D "XAPP_PROJECT_XTV6" /FR /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ENDIF 

# Begin Target

# Name "scripts - Win32 PVOD"
# Name "scripts - Win32 PVOD FOXTEL"
# Name "scripts - Win32 XTV6"
# Name "scripts - Win32 XTV6 FOXTEL"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\src\scripts_report.c
# End Source File
# Begin Source File

SOURCE=.\src\scripts_services.c
# End Source File
# Begin Source File

SOURCE=.\src\scripts_xapp.c
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=.\inc\scripts_xapp.h
# End Source File
# End Group
# End Target
# End Project
