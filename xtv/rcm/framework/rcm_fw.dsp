# Microsoft Developer Studio Project File - Name="rcm_fw" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=rcm_fw - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "rcm_fw.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "rcm_fw.mak" CFG="rcm_fw - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "rcm_fw - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE "rcm_fw - Win32 Debug" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName "rcm_fw"
# PROP Scc_LocalPath ".."
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "rcm_fw - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "Release"
# PROP Intermediate_Dir "Release"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_MBCS" /D "_LIB" /YX /FD /c
# ADD CPP /nologo /W3 /GX /O2 /I "..\..\inc" /I "..\..\..\include" /I "..\..\..\..\opentv\include" /I "..\framework\inc" /I "..\projects\2SR\inc" /I "..\..\pscser\inc" /I ".\rcm_utils\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_XTV_ROADMAP_4" /D "RCM_TEMP_DEADLOCK_FIX" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_TRACE1 /YX /FD /c
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "rcm_fw - Win32 Debug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Debug"
# PROP BASE Intermediate_Dir "Debug"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug"
# PROP Intermediate_Dir "Debug"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /YX /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "..\shared_plugins\general\inc" /I "..\..\inc" /I "..\..\..\include" /I "..\tests\tuner_conflict\inc" /I "..\framework\inc" /I "..\projects\2SR\inc" /I "..\..\pscser\inc" /I ".\rcm_utils\inc" /D "XDEBUG_LAB_COMPILE_LEVEL" /D "RCM_PATCHES" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_XTV_ROADMAP_4" /D "DEBUG" /D "TEST_TIME" /FR /YX /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo
# Begin Special Build Tool
SOURCE="$(InputPath)"
PostBuild_Desc=copy library
PostBuild_Cmds=copy debug\rcm_fw.lib ..\tests\tuner_conflict\lib
# End Special Build Tool

!ENDIF 

# Begin Target

# Name "rcm_fw - Win32 Release"
# Name "rcm_fw - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\rcm_utils\src\array_list.c
# End Source File
# Begin Source File

SOURCE=.\src\assigner.c
# End Source File
# Begin Source File

SOURCE=.\src\cm_api.c
# End Source File
# Begin Source File

SOURCE=.\src\conflict.c
# End Source File
# Begin Source File

SOURCE=.\src\conflict_factory.c
# End Source File
# Begin Source File

SOURCE=.\src\conflict_private.c
# End Source File
# Begin Source File

SOURCE=.\src\conflict_query.c
# End Source File
# Begin Source File

SOURCE=.\src\conflict_session.c
# End Source File
# Begin Source File

SOURCE=.\src\contexts_manager.c
# End Source File
# Begin Source File

SOURCE=.\src\coordinator.c
# End Source File
# Begin Source File

SOURCE=.\src\fw_obc_views.c
# End Source File
# Begin Source File

SOURCE=.\src\job.c
# End Source File
# Begin Source File

SOURCE=.\src\job_factory.c
# End Source File
# Begin Source File

SOURCE=.\src\job_private.c
# End Source File
# Begin Source File

SOURCE=.\src\job_resources.c
# End Source File
# Begin Source File

SOURCE=.\src\jobs_api.c
# End Source File
# Begin Source File

SOURCE=.\rcm_utils\src\observed_container.c
# End Source File
# Begin Source File

SOURCE=.\src\rcm_cfg.c
# End Source File
# Begin Source File

SOURCE=.\rcm_utils\src\rcm_descriptor.c
# End Source File
# Begin Source File

SOURCE=.\src\resource_factory.c
# End Source File
# Begin Source File

SOURCE=.\src\resource_uses.c
# End Source File
# Begin Source File

SOURCE=.\src\rm_api.c
# End Source File
# Begin Source File

SOURCE=.\src\views_manager.c
# End Source File
# Begin Source File

SOURCE=.\src\watcher.c
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=.\rcm_utils\inc\array_list.h
# End Source File
# Begin Source File

SOURCE=.\inc\assigner.h
# End Source File
# Begin Source File

SOURCE=.\inc\assignment_policy.h
# End Source File
# Begin Source File

SOURCE=.\inc\cm_api.h
# End Source File
# Begin Source File

SOURCE=.\inc\configurator.h
# End Source File
# Begin Source File

SOURCE=.\inc\conflict.h
# End Source File
# Begin Source File

SOURCE=.\inc\conflict_factory.h
# End Source File
# Begin Source File

SOURCE=.\inc\conflict_policy.h
# End Source File
# Begin Source File

SOURCE=.\inc\conflict_private.h
# End Source File
# Begin Source File

SOURCE=.\inc\conflict_query.h
# End Source File
# Begin Source File

SOURCE=.\inc\conflict_session.h
# End Source File
# Begin Source File

SOURCE=.\inc\contexts_manager.h
# End Source File
# Begin Source File

SOURCE=.\inc\job.h
# End Source File
# Begin Source File

SOURCE=.\inc\job_factory.h
# End Source File
# Begin Source File

SOURCE=.\inc\job_private.h
# End Source File
# Begin Source File

SOURCE=.\inc\job_prop_def.h
# End Source File
# Begin Source File

SOURCE=.\inc\job_resources.h
# End Source File
# Begin Source File

SOURCE=.\inc\job_resources_private.h
# End Source File
# Begin Source File

SOURCE=.\inc\jobs_api.h
# End Source File
# Begin Source File

SOURCE=.\inc\obc_views.h
# End Source File
# Begin Source File

SOURCE=.\rcm_utils\inc\observed_container.h
# End Source File
# Begin Source File

SOURCE=..\export\rcm.h
# End Source File
# Begin Source File

SOURCE=.\inc\rcm_cfg.h
# End Source File
# Begin Source File

SOURCE=.\inc\rcm_common.h
# End Source File
# Begin Source File

SOURCE=.\rcm_utils\inc\rcm_descriptor.h
# End Source File
# Begin Source File

SOURCE=.\inc\rcm_proj_funcs.h
# End Source File
# Begin Source File

SOURCE=.\inc\resource_factory.h
# End Source File
# Begin Source File

SOURCE=.\inc\resource_instance.h
# End Source File
# Begin Source File

SOURCE=.\inc\resource_uses.h
# End Source File
# Begin Source File

SOURCE=.\inc\rm_api.h
# End Source File
# Begin Source File

SOURCE=.\inc\rm_common.h
# End Source File
# Begin Source File

SOURCE=.\inc\views_manager.h
# End Source File
# Begin Source File

SOURCE=.\inc\watcher.h
# End Source File
# End Group
# End Target
# End Project
