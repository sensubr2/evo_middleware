# Microsoft Developer Studio Project File - Name="xdebug" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=xdebug - Win32 nondebug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "xdebug.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "xdebug.mak" CFG="xdebug - Win32 nondebug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "xdebug - Win32 D2S" (based on "Win32 (x86) Static Library")
!MESSAGE "xdebug - Win32 nondebug" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName "xdebug"
# PROP Scc_LocalPath "."
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "xdebug - Win32 D2S"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "xdebug___Win32_D2S"
# PROP BASE Intermediate_Dir "xdebug___Win32_D2S"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "xdebug___Win32_D2S"
# PROP Intermediate_Dir "xdebug___Win32_D2S"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MTd /W1 /Gm /GX /ZI /Od /I "..\inc" /I "..\..\inc" /I "..\..\..\include" /I "..\..\..\..\opentv\include" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XTVSER_CONFIG_XTV_ROADMAP_6" /D "XDEBUG_LAB_COMPILE_LEVEL" /D "XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT" /YX /FD /GZ /c
# ADD CPP /nologo /MTd /W1 /Gm /GX /ZI /Od /I "..\inc" /I "..\..\inc" /I "..\..\..\include" /I "..\..\..\..\opentv\include" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XTVSER_CONFIG_XTV_ROADMAP_6" /D "XDEBUG_LAB_COMPILE_LEVEL" /D "XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT" /D "XDEBUG_STANDALONE" /D "NO_SUPPORT_FOR_POST_MORTEM_BUFFER" /YX /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo
# Begin Special Build Tool
OutDir=.\xdebug___Win32_D2S
SOURCE="$(InputPath)"
PostBuild_Desc=copy lib
PostBuild_Cmds=copy  $(OutDir)\xdebug.lib  ..\..\..\xtvser_build\debug\xdebug_d2s_debug.lib
# End Special Build Tool

!ELSEIF  "$(CFG)" == "xdebug - Win32 nondebug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "xdebug___Win32_nondebug"
# PROP BASE Intermediate_Dir "xdebug___Win32_nondebug"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "xdebug___Win32_nondebug"
# PROP Intermediate_Dir "xdebug___Win32_nondebug"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MTd /W1 /Gm /GX /ZI /Od /I "..\inc" /I "..\..\inc" /I "..\..\..\include" /I "..\..\..\..\opentv\include" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XTVSER_CONFIG_XTV_ROADMAP_6" /YX /FD /GZ /c
# ADD CPP /nologo /MTd /W1 /Gm /GX /ZI /Od /I "..\inc" /I "..\..\inc" /I "..\..\..\include" /I "..\..\..\..\opentv\include" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XTVSER_CONFIG_XTV_ROADMAP_6" /YX /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo
# Begin Special Build Tool
OutDir=.\xdebug___Win32_nondebug
SOURCE="$(InputPath)"
PostBuild_Desc=copy lib
PostBuild_Cmds=copy $(OutDir)\xdebug.lib ..\..\..\xtvser_build\nondebug\xdebug_nondebug.lib
# End Special Build Tool

!ENDIF 

# Begin Target

# Name "xdebug - Win32 D2S"
# Name "xdebug - Win32 nondebug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\diskprint.c
# End Source File
# Begin Source File

SOURCE=.\mil_log.c
# End Source File
# Begin Source File

SOURCE=.\runtime.c
# End Source File
# Begin Source File

SOURCE=.\serialprint.c
# End Source File
# Begin Source File

SOURCE=.\skyplus_epg.c
# End Source File
# Begin Source File

SOURCE=.\xdebug.c
# End Source File
# Begin Source File

SOURCE=.\xsnprintf.c
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=..\inc\diskprint.h
# End Source File
# Begin Source File

SOURCE=..\inc\general.h
# End Source File
# Begin Source File

SOURCE=..\inc\local_config.h
# End Source File
# Begin Source File

SOURCE=..\inc\menu_keycodes.h
# End Source File
# Begin Source File

SOURCE=..\inc\serialprint.h
# End Source File
# Begin Source File

SOURCE=..\inc\xdebug_runtime.h
# End Source File
# Begin Source File

SOURCE=..\inc\xdebug_version.h
# End Source File
# Begin Source File

SOURCE=..\inc\xsnprintf.h
# End Source File
# End Group
# Begin Group "API Files"

# PROP Default_Filter "*.h"
# Begin Source File

SOURCE=..\export\mil_components.h
# End Source File
# Begin Source File

SOURCE=..\export\mil_debug_api.h
# End Source File
# Begin Source File

SOURCE=..\export\mil_epg_api.h
# End Source File
# Begin Source File

SOURCE=..\export\mil_ver_api.h
# End Source File
# Begin Source File

SOURCE=..\export\mil_xtv_component_ids.h
# End Source File
# Begin Source File

SOURCE=..\export\mil_xtv_sub_components.h
# End Source File
# Begin Source File

SOURCE=..\export\xdebug.h
# End Source File
# Begin Source File

SOURCE=..\export\xdebug_api.h
# End Source File
# Begin Source File

SOURCE=..\export\xdebug_external.h
# End Source File
# Begin Source File

SOURCE=..\export\xdebugxcore.h
# End Source File
# End Group
# End Target
# End Project
