# Microsoft Developer Studio Project File - Name="TunerBookingTest" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Console Application" 0x0103

CFG=TunerBookingTest - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "TunerBookingTest.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "TunerBookingTest.mak" CFG="TunerBookingTest - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "TunerBookingTest - Win32 Release" (based on "Win32 (x86) Console Application")
!MESSAGE "TunerBookingTest - Win32 Debug" (based on "Win32 (x86) Console Application")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName "TunerBookingTest"
# PROP Scc_LocalPath "."
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "TunerBookingTest - Win32 Release"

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
# ADD BASE CPP /nologo /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_CONSOLE" /D "_MBCS" /YX /FD /c
# ADD CPP /nologo /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_CONSOLE" /D "_MBCS" /YX /FD /c
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /subsystem:console /machine:I386
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /subsystem:console /machine:I386

!ELSEIF  "$(CFG)" == "TunerBookingTest - Win32 Debug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Debug"
# PROP BASE Intermediate_Dir "Debug"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug"
# PROP Intermediate_Dir "Debug"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_CONSOLE" /D "_MBCS" /YX /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "..\xtvser_stubs" /I "..\..\rcm_utils\inc" /I "..\..\..\inc" /I "..\..\..\..\include" /I "..\..\..\..\..\opentv\include" /I "..\..\framework\inc" /I "..\..\projects\DualTV\inc" /I "..\..\shared_plugins\conflict_related\inc" /I "..\..\shared_plugins\job_related\inc" /I "..\..\shared_plugins\rm_related\inc" /I "..\..\..\pscser\inc" /D "WIN32" /D "_DEBUG" /D "_CONSOLE" /D "_MBCS" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_XTV_ROADMAP_4" /D "PC_TEST" /D "RCM_TEMP_DEADLOCK_FIX" /YX /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /subsystem:console /debug /machine:I386 /pdbtype:sept
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib portingLayer.lib xdebug.lib /nologo /subsystem:console /debug /machine:I386 /pdbtype:sept /libpath:"..\..\..\..\xtvser_build\debug"
# SUBTRACT LINK32 /pdb:none

!ENDIF 

# Begin Target

# Name "TunerBookingTest - Win32 Release"
# Name "TunerBookingTest - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=..\src\array_list.c
# End Source File
# Begin Source File

SOURCE=..\..\framework\src\assigner.c
# End Source File
# Begin Source File

SOURCE=..\..\projects\DualTV\src\assignment_policy.c
# End Source File
# Begin Source File

SOURCE=..\..\framework\src\cm_api.c
# End Source File
# Begin Source File

SOURCE=..\..\projects\DualTV\src\configurator.c
# End Source File
# Begin Source File

SOURCE=..\..\framework\src\conflict.c
# End Source File
# Begin Source File

SOURCE=..\..\projects\DualTV\src\conflict_policy.c
# End Source File
# Begin Source File

SOURCE=..\..\framework\src\conflict_query.c
# End Source File
# Begin Source File

SOURCE=..\..\framework\src\conflict_session.c
# End Source File
# Begin Source File

SOURCE=..\..\framework\src\coordinator.c
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\conflict_related\src\disk_imm_conf.c
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\conflict_related\src\disk_imm_factory.c
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\rm_related\src\disk_resource_factory.c
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\rm_related\src\disk_resource_instance.c
# End Source File
# Begin Source File

SOURCE=..\..\framework\src\job.c
# End Source File
# Begin Source File

SOURCE=..\..\framework\src\job_factory.c
# End Source File
# Begin Source File

SOURCE=..\..\framework\src\job_private.c
# End Source File
# Begin Source File

SOURCE=..\..\framework\src\job_resources.c
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\job_related\src\job_resources_private.c
# End Source File
# Begin Source File

SOURCE=..\..\framework\src\jobs_api.c
# End Source File
# Begin Source File

SOURCE=.\TunerBookingTest\levelCalcTest.c
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\job_related\src\live_factory.c
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\job_related\src\live_job.c
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\job_related\src\live_job_resources.c
# End Source File
# Begin Source File

SOURCE=..\..\projects\DualTV\src\obc_specific_views.c
# End Source File
# Begin Source File

SOURCE=..\src\observed_container.c
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\job_related\src\rb_factory.c
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\job_related\src\rb_job.c
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\job_related\src\rb_job_resources.c
# End Source File
# Begin Source File

SOURCE=..\..\framework\src\rcm_cfg.c
# End Source File
# Begin Source File

SOURCE=..\..\projects\DualTV\src\rcm_proj_defs.c
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\job_related\src\recording_factory.c
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\job_related\src\recording_job.c
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\job_related\src\recording_job_resources.c
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\conflict_related\src\resolve_instructions.c
# End Source File
# Begin Source File

SOURCE=..\..\framework\src\resource_factory.c
# End Source File
# Begin Source File

SOURCE=..\..\framework\src\resource_instance.c
# End Source File
# Begin Source File

SOURCE=..\..\framework\src\rm_api.c
# End Source File
# Begin Source File

SOURCE=.\TunerBookingTest\test.txt
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\conflict_related\src\tuner_book_conf.c
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\conflict_related\src\tuner_book_factory.c
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\conflict_related\src\tuner_disk_imm_conf.c
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\conflict_related\src\tuner_disk_imm_factory.c
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\conflict_related\src\tuner_imm_conf.c
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\conflict_related\src\tuner_imm_factory.c
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\rm_related\src\tuner_resource_factory.c
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\rm_related\src\tuner_resource_instance.c
# End Source File
# Begin Source File

SOURCE=.\xtvser_stubs\xcatalog_stubs.c
# End Source File
# Begin Source File

SOURCE=.\xtvser_stubs\xclient_stubs.c
# End Source File
# Begin Source File

SOURCE=.\xtvser_stubs\xtvser_stubs.c
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=..\inc\array_list.h
# End Source File
# Begin Source File

SOURCE=..\..\framework\inc\assigner.h
# End Source File
# Begin Source File

SOURCE=..\..\framework\inc\assignment_policy.h
# End Source File
# Begin Source File

SOURCE=..\..\framework\inc\cm_api.h
# End Source File
# Begin Source File

SOURCE=..\..\framework\inc\configurator.h
# End Source File
# Begin Source File

SOURCE=..\..\projects\DualTV\inc\configurator_internal.h
# End Source File
# Begin Source File

SOURCE=..\..\framework\inc\conflict.h
# End Source File
# Begin Source File

SOURCE=..\..\framework\inc\conflict_factory.h
# End Source File
# Begin Source File

SOURCE=..\..\framework\inc\conflict_policy.h
# End Source File
# Begin Source File

SOURCE=..\..\framework\inc\conflict_query.h
# End Source File
# Begin Source File

SOURCE=..\..\framework\inc\conflict_session.h
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\conflict_related\inc\disk_imm_conf.h
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\conflict_related\inc\disk_imm_factory.h
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\rm_related\inc\disk_resource_factory.h
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\rm_related\inc\disk_resource_instance.h
# End Source File
# Begin Source File

SOURCE=..\..\framework\inc\job.h
# End Source File
# Begin Source File

SOURCE=..\..\framework\inc\job_factory.h
# End Source File
# Begin Source File

SOURCE=..\..\framework\inc\job_private.h
# End Source File
# Begin Source File

SOURCE=..\..\framework\inc\job_prop_def.h
# End Source File
# Begin Source File

SOURCE=..\..\framework\inc\job_resources.h
# End Source File
# Begin Source File

SOURCE=..\..\framework\inc\job_resources_private.h
# End Source File
# Begin Source File

SOURCE=..\..\framework\inc\jobs_api.h
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\job_related\inc\live_job.h
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\job_related\inc\live_prop_def.h
# End Source File
# Begin Source File

SOURCE=..\..\framework\inc\obc_specific_views.h
# End Source File
# Begin Source File

SOURCE=..\inc\observed_container.h
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\job_related\inc\rb_job.h
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\job_related\inc\rb_private.h
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\job_related\inc\rb_prop_def.h
# End Source File
# Begin Source File

SOURCE=..\..\framework\inc\rcm_cfg.h
# End Source File
# Begin Source File

SOURCE=..\..\framework\inc\rcm_common.h
# End Source File
# Begin Source File

SOURCE=..\..\projects\DualTV\inc\rcm_non_fw_files.h
# End Source File
# Begin Source File

SOURCE=..\..\projects\DualTV\inc\rcm_proj_defs.h
# End Source File
# Begin Source File

SOURCE=..\inc\rcm_utils_common.h
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\job_related\inc\recording_job.h
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\conflict_related\inc\resolve_instructions.h
# End Source File
# Begin Source File

SOURCE=..\..\framework\inc\resource_factory.h
# End Source File
# Begin Source File

SOURCE=..\..\framework\inc\resource_instance.h
# End Source File
# Begin Source File

SOURCE=..\..\framework\inc\rm_api.h
# End Source File
# Begin Source File

SOURCE=..\..\framework\inc\rm_common.h
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\conflict_related\inc\tuner_book_conf.h
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\conflict_related\inc\tuner_book_factory.h
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\conflict_related\inc\tuner_imm_conf.h
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\conflict_related\inc\tuner_imm_factory.h
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\rm_related\inc\tuner_resource_factory.h
# End Source File
# Begin Source File

SOURCE=..\..\shared_plugins\rm_related\inc\tuner_resource_instance.h
# End Source File
# Begin Source File

SOURCE=".\xtvser stubs\xcatalog_stubs.h"
# End Source File
# End Group
# Begin Group "Resource Files"

# PROP Default_Filter "ico;cur;bmp;dlg;rc2;rct;bin;rgs;gif;jpg;jpeg;jpe"
# End Group
# End Target
# End Project
