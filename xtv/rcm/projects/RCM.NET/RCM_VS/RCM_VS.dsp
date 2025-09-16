# Microsoft Developer Studio Project File - Name="RCM_VS" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=RCM_VS - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "RCM_VS.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "RCM_VS.mak" CFG="RCM_VS - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "RCM_VS - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE "RCM_VS - Win32 Debug" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName "RCM_VS"
# PROP Scc_LocalPath "."
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "RCM_VS - Win32 Release"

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
# ADD CPP /nologo /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_MBCS" /D "_LIB" /YX /FD /c
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "RCM_VS - Win32 Debug"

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
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /YX /FD /GZ /c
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

# Name "RCM_VS - Win32 Release"
# Name "RCM_VS - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# End Group
# Begin Group "framework"

# PROP Default_Filter ""
# Begin Group "src"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\..\..\framework\rcm_utils\src\array_list.c
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\src\assigner.c
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\src\cm_api.c
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\src\configurator_wrapper.c
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\src\conflict.c
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\src\conflict_factory.c
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\src\conflict_private.c
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\src\conflict_query.c
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\src\conflict_session.c
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\src\contexts_manager.c
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\src\coordinator.c
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\src\fw_obc_views.c
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\src\job.c
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\src\job_factory.c
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\src\job_private.c
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\src\job_resources.c
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\src\jobs_api.c
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\rcm_utils\src\observed_container.c
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\src\rcm_cfg.c
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\src\resource_factory.c
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\src\resource_uses.c
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\src\rm_api.c
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\src\views_manager.c
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\src\watcher.c
# End Source File
# End Group
# Begin Group "inc"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\..\..\framework\rcm_utils\inc\array_list.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\assigner.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\assignment_policy.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\cm_api.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\configurator.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\configurator_internal_gen.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\configurator_wrapper_gen.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\conflict.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\conflict_factory.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\conflict_policy.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\conflict_private.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\conflict_query.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\conflict_session.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\contexts_manager.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\fw_configurator_funcs.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\job.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\job_factory.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\job_private.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\job_prop_def.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\job_resources.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\job_resources_private.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\jobs_api.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\obc_views.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\rcm_utils\inc\observed_container.h
# End Source File
# Begin Source File

SOURCE=..\..\..\export\rcm.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\rcm_cfg.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\rcm_common.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\rcm_proj_funcs.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\resource_factory.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\resource_instance.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\resource_uses.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\rm_api.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\rm_common.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\views_manager.h
# End Source File
# Begin Source File

SOURCE=..\..\..\framework\inc\watcher.h
# End Source File
# End Group
# End Group
# Begin Group "plugins_repository"

# PROP Default_Filter ""
# Begin Group "sky_flavor"

# PROP Default_Filter ""
# Begin Group "src No. 1"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\..\..\plugins_repository\sky_flavor\src\conflict_policy.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\sky_flavor\src\disk_book_conf.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\sky_flavor\src\disk_imm_conf.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\sky_flavor\src\disk_save_conf.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\sky_flavor\src\reminder_book_conf.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\sky_flavor\src\tuner_book_conf.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\sky_flavor\src\tuner_imm_conf.c
# End Source File
# End Group
# Begin Group "inc No. 1"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\..\..\plugins_repository\sky_flavor\inc\disk_book_conf.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\sky_flavor\inc\disk_imm_conf.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\sky_flavor\inc\disk_save_conf.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\sky_flavor\inc\reminder_book_conf.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\sky_flavor\inc\resolve_instructions.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\sky_flavor\inc\tuner_book_conf.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\sky_flavor\inc\tuner_imm_conf.h
# End Source File
# End Group
# End Group
# Begin Group "mor_flavor"

# PROP Default_Filter ""
# Begin Group "src No. 2"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\..\..\plugins_repository\mor_flavor\src\conflict_policy.c
# End Source File
# End Group
# End Group
# Begin Group "generic"

# PROP Default_Filter ""
# Begin Group "src No. 3"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\src\cdl_factory.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\src\cdl_job.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\src\da_factory.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\src\da_job.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\src\disk_book_factory.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\src\disk_imm_factory.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\src\disk_resource_factory.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\src\disk_resource_instance.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\src\disk_save_factory.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\src\fast_forward.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\src\job_resources_private.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\src\live_factory.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\src\live_job.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\src\proj_obc_views.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\src\rb_factory.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\src\rb_job.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\src\rcm_proj_funcs.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\src\recording_factory.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\src\recording_job.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\src\reminder_book_factory.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\src\resolve_instructions.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\src\tuner_book_factory.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\src\tuner_imm_factory.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\src\tuner_resource_factory.c
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\src\tuner_resource_instance.c
# End Source File
# End Group
# Begin Group "inc No. 2"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\inc\cdl_private.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\inc\da_job.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\inc\da_private.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\inc\da_prop_def.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\inc\disk_resource_factory.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\inc\disk_resource_instance.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\inc\live_job.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\inc\live_private.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\inc\live_prop_def.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\inc\plg_configurator_funcs.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\inc\plugin_factories.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\inc\proj_jobs_resources.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\inc\rb_job.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\inc\rb_private.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\inc\rb_prop_def.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\inc\rcm_non_fw_files.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\inc\rcm_non_fw_views.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\inc\rcm_proj_defs.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\inc\recording_job.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\inc\recording_private.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\inc\recording_prop_def.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\inc\tuner_resource_factory.h
# End Source File
# Begin Source File

SOURCE=..\..\..\plugins_repository\generic\inc\tuner_resource_instance.h
# End Source File
# End Group
# End Group
# End Group
# End Target
# End Project
