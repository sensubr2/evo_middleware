# Microsoft Developer Studio Project File - Name="engine" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=engine - Win32 XTV6
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "engine.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "engine.mak" CFG="engine - Win32 XTV6"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "engine - Win32 PVOD" (based on "Win32 (x86) Static Library")
!MESSAGE "engine - Win32 PVOD FOXTEL" (based on "Win32 (x86) Static Library")
!MESSAGE "engine - Win32 XTV6" (based on "Win32 (x86) Static Library")
!MESSAGE "engine - Win32 XTV6 FOXTEL" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "engine - Win32 PVOD"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "engine___Win32_PVOD"
# PROP BASE Intermediate_Dir "engine___Win32_PVOD"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "engine___Win32_PVOD"
# PROP Intermediate_Dir "engine___Win32_PVOD"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\XRPC\inc" /I "..\XRPC\sky\inc" /I "..\..\..\inc" /I "..\..\..\xrpc\general\inc" /I "..\xrpc\sky\inc" /I "..\..\..\xremotemsg\inc" /I "..\..\..\..\include" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /FR /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\xrpc\inc" /I "..\xrpc\sky\inc" /I "..\..\..\inc" /I "..\..\..\xrpc\general\inc" /I "..\..\..\xrpc\inc" /I "..\..\..\xremote_msg\inc" /I "..\..\..\..\include" /I "..\middleware\inc" /I "..\gui\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XAPP_PROJECT_PVOD" /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D "XDEBUG_FLD_COMPILE_LEVEL" /FR /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "engine - Win32 PVOD FOXTEL"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "engine___Win32_PVOD_FOXTEL"
# PROP BASE Intermediate_Dir "engine___Win32_PVOD_FOXTEL"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "engine___Win32_PVOD_FOXTEL"
# PROP Intermediate_Dir "engine___Win32_PVOD_FOXTEL"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\xrpc\inc" /I "..\xrpc\sky\inc" /I "..\..\..\inc" /I "..\..\..\xrpc\general\inc" /I "..\..\..\xrpc\inc" /I "..\..\..\xremote_msg\inc" /I "..\..\..\..\include" /I "..\middleware\inc" /I "..\gui\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XAPP_PROJECT_PVOD" /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D "XDEBUG_FLD_COMPILE_LEVEL" /FR /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\xrpc\inc" /I "..\xrpc\foxtel\inc" /I "..\..\..\inc" /I "..\..\..\xrpc\general\inc" /I "..\..\xrpc\general\inc" /I "..\..\..\xrpc\inc" /I "..\..\xrpc\inc" /I "..\..\..\xremote_msg\inc" /I "..\..\xremote_msg\inc" /I "..\..\..\..\include" /I "..\middleware\inc" /I "..\gui\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XAPP_PROJECT_PVOD" /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D "XDEBUG_FLD_COMPILE_LEVEL" /FR /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "engine___Win32_XTV6"
# PROP BASE Intermediate_Dir "engine___Win32_XTV6"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "engine___Win32_XTV6"
# PROP Intermediate_Dir "engine___Win32_XTV6"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\xrpc\inc" /I "..\xrpc\sky\inc" /I "..\..\..\inc" /I "..\..\..\xrpc\general\inc" /I "..\..\..\xrpc\inc" /I "..\..\..\xremote_msg\inc" /I "..\..\..\..\include" /I "..\middleware\inc" /I "..\gui\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XAPP_PROJECT_PVOD" /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D "XDEBUG_FLD_COMPILE_LEVEL" /FR /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\xrpc\inc" /I "..\xrpc\skyplus\inc" /I "..\..\..\inc" /I "..\..\xrpc\general\inc" /I "..\..\..\rcm\plugins_repository\generic\inc" /I "..\..\..\rcm\framework\rcm_utils\inc" /I "..\..\..\xpvr\inc" /I "..\..\xrpc\inc" /I "..\..\xremote_msg\inc" /I "..\..\..\..\include" /I "..\middleware\inc" /I "..\gui\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XAPP_PROJECT_PVOD" /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D "XDEBUG_FLD_COMPILE_LEVEL" /D "XAPP_PROJECT_XTV6" /FR /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6 FOXTEL"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "engine___Win32_XTV6_FOXTEL"
# PROP BASE Intermediate_Dir "engine___Win32_XTV6_FOXTEL"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "engine___Win32_XTV6_FOXTEL"
# PROP Intermediate_Dir "engine___Win32_XTV6_FOXTEL"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\xrpc\inc" /I "..\xrpc\foxtel\inc" /I "..\..\..\inc" /I "..\..\..\xrpc\general\inc" /I "..\..\xrpc\general\inc" /I "..\..\..\xrpc\inc" /I "..\..\xrpc\inc" /I "..\..\..\xremote_msg\inc" /I "..\..\xremote_msg\inc" /I "..\..\..\..\include" /I "..\middleware\inc" /I "..\gui\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XAPP_PROJECT_PVOD" /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D "XDEBUG_FLD_COMPILE_LEVEL" /FR /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\xrpc\inc" /I "..\xrpc\foxtel\inc" /I "..\..\..\inc" /I "..\..\..\xrpc\general\inc" /I "..\..\xrpc\general\inc" /I "..\..\..\rcm\plugins_repository\generic\inc" /I "..\..\..\rcm\framework\rcm_utils\inc" /I "..\..\..\xpvr\inc" /I "..\..\..\xrpc\inc" /I "..\..\xrpc\inc" /I "..\..\..\xremote_msg\inc" /I "..\..\xremote_msg\inc" /I "..\..\..\..\include" /I "..\middleware\inc" /I "..\gui\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XAPP_PROJECT_PVOD" /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D "XDEBUG_FLD_COMPILE_LEVEL" /D "XREMOTEMSG_LEGACY" /D "XAPP_PROJECT_XTV6" /FR /FD /GZ /c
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

# Name "engine - Win32 PVOD"
# Name "engine - Win32 PVOD FOXTEL"
# Name "engine - Win32 XTV6"
# Name "engine - Win32 XTV6 FOXTEL"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\src\utilities.c

!IF  "$(CFG)" == "engine - Win32 PVOD"

!ELSEIF  "$(CFG)" == "engine - Win32 PVOD FOXTEL"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6 FOXTEL"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=.\src\xapp_auto.c

!IF  "$(CFG)" == "engine - Win32 PVOD"

!ELSEIF  "$(CFG)" == "engine - Win32 PVOD FOXTEL"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6 FOXTEL"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=.\src\xapp_ctlg.c

!IF  "$(CFG)" == "engine - Win32 PVOD"

!ELSEIF  "$(CFG)" == "engine - Win32 PVOD FOXTEL"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6 FOXTEL"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=.\src\xapp_general.c

!IF  "$(CFG)" == "engine - Win32 PVOD"

!ELSEIF  "$(CFG)" == "engine - Win32 PVOD FOXTEL"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6 FOXTEL"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=.\src\xapp_live.c

!IF  "$(CFG)" == "engine - Win32 PVOD"

!ELSEIF  "$(CFG)" == "engine - Win32 PVOD FOXTEL"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6 FOXTEL"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=.\src\xapp_play.c

!IF  "$(CFG)" == "engine - Win32 PVOD"

!ELSEIF  "$(CFG)" == "engine - Win32 PVOD FOXTEL"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6 FOXTEL"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=.\src\xapp_push.c

!IF  "$(CFG)" == "engine - Win32 PVOD"

!ELSEIF  "$(CFG)" == "engine - Win32 PVOD FOXTEL"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6 FOXTEL"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=.\src\xapp_pvr.c

!IF  "$(CFG)" == "engine - Win32 PVOD"

!ELSEIF  "$(CFG)" == "engine - Win32 PVOD FOXTEL"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6 FOXTEL"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=.\src\xapp_rb.c

!IF  "$(CFG)" == "engine - Win32 PVOD"

!ELSEIF  "$(CFG)" == "engine - Win32 PVOD FOXTEL"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6 FOXTEL"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=.\src\xapp_rcm.c

!IF  "$(CFG)" == "engine - Win32 PVOD"

!ELSEIF  "$(CFG)" == "engine - Win32 PVOD FOXTEL"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6 FOXTEL"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=.\src\xapp_sched.c

!IF  "$(CFG)" == "engine - Win32 PVOD"

!ELSEIF  "$(CFG)" == "engine - Win32 PVOD FOXTEL"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6 FOXTEL"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=.\src\xapp_scriptgen.c

!IF  "$(CFG)" == "engine - Win32 PVOD"

!ELSEIF  "$(CFG)" == "engine - Win32 PVOD FOXTEL"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6 FOXTEL"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=.\src\xapp_setup.c

!IF  "$(CFG)" == "engine - Win32 PVOD"

!ELSEIF  "$(CFG)" == "engine - Win32 PVOD FOXTEL"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6 FOXTEL"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=.\src\xapp_util.c

!IF  "$(CFG)" == "engine - Win32 PVOD"

!ELSEIF  "$(CFG)" == "engine - Win32 PVOD FOXTEL"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6 FOXTEL"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=.\src\xapp_xquota.c

!IF  "$(CFG)" == "engine - Win32 PVOD"

!ELSEIF  "$(CFG)" == "engine - Win32 PVOD FOXTEL"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6"

!ELSEIF  "$(CFG)" == "engine - Win32 XTV6 FOXTEL"

!ENDIF 

# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=.\inc\utilities.h
# End Source File
# Begin Source File

SOURCE=.\inc\xapp.h
# End Source File
# Begin Source File

SOURCE=.\inc\xapp_scriptgen.h
# End Source File
# End Group
# End Target
# End Project
