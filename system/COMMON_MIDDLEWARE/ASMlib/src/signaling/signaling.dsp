# Microsoft Developer Studio Project File - Name="signaling" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Console Application" 0x0103

CFG=signaling - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "signaling.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "signaling.mak" CFG="signaling - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "signaling - Win32 Release" (based on "Win32 (x86) Console Application")
!MESSAGE "signaling - Win32 Debug" (based on "Win32 (x86) Console Application")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName "signaling"
# PROP Scc_LocalPath "."
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "signaling - Win32 Release"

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

!ELSEIF  "$(CFG)" == "signaling - Win32 Debug"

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
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I ".\export" /I ".\inc" /I ".\\" /I ".\test\pc\DSD\DSD\External_h_files" /I ".\test\pc\DSD\DSD\xosglue\windows\inc" /D "WIN32" /D "_DEBUG" /D "_CONSOLE" /D "_MBCS" /D "SD_DEBUG_XDEBUG" /D "SD_SIGNALING_TYPE_SCTE" /D "XDEBUG_LAB_COMPILE_LEVEL" /D XDEBUG_CONFIG_DIRECT_PRINTF=printf /D "SD_RASP_TYPE_DSS" /D "SD_PROJECT_DTV" /D "SD_BREAK_DESCRIPTOR_FLAG_SCTE" /D "SD_NO_DURATION_SCTE" /D "SD_MW_CORE" /YX /FD /GZ /c
# SUBTRACT CPP /u
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /subsystem:console /debug /machine:I386 /pdbtype:sept
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /subsystem:console /debug /machine:I386 /pdbtype:sept

!ENDIF 

# Begin Target

# Name "signaling - Win32 Release"
# Name "signaling - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=..\..\projects\Fusion\src\mpl\src\asm_mpl_data_storage.c
# End Source File
# Begin Source File

SOURCE=..\..\projects\Fusion\src\mpl\src\asm_mpl_index.c
# End Source File
# Begin Source File

SOURCE=.\src\asmlib_sd_api.c
# End Source File
# Begin Source File

SOURCE=.\src\asmlib_sd_client_nfy.c
# End Source File
# Begin Source File

SOURCE=.\src\asmlib_sd_common.c
# End Source File
# Begin Source File

SOURCE=.\src\asmlib_sd_conn_session.c
# End Source File
# Begin Source File

SOURCE=.\src\asmlib_sd_event.c
# End Source File
# Begin Source File

SOURCE=.\src\asmlib_sd_index.c
# End Source File
# Begin Source File

SOURCE=.\src\asmlib_sd_initerm.c
# End Source File
# Begin Source File

SOURCE=.\src\asmlib_sd_inpoint_delayer.c
# End Source File
# Begin Source File

SOURCE=.\src\asmlib_sd_matcher_port_mor.c
# End Source File
# Begin Source File

SOURCE=.\src\asmlib_sd_os_port_cmc.c
# End Source File
# Begin Source File

SOURCE=.\src\asmlib_sd_parser.c
# End Source File
# Begin Source File

SOURCE=.\src\asmlib_sd_parser_port_scte35.c
# End Source File
# Begin Source File

SOURCE=.\src\asmlib_sd_playback.c
# End Source File
# Begin Source File

SOURCE=.\src\asmlib_sd_reactor.c
# End Source File
# Begin Source File

SOURCE=.\src\asmlib_sd_record.c
# End Source File
# Begin Source File

SOURCE=.\src\asmlib_sd_shared_session.c
# End Source File
# Begin Source File

SOURCE=.\src\asmlib_sd_shared_session_list.c
# End Source File
# Begin Source File

SOURCE=.\src\asmlib_sd_test_signal_callback.c
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=..\..\projects\Fusion\src\mpl\inc\asm_mpl_data_storage.h
# End Source File
# Begin Source File

SOURCE=..\..\projects\Fusion\src\mpl\inc\asm_mpl_index.h
# End Source File
# Begin Source File

SOURCE=..\..\projects\Fusion\src\mpl\inc\asm_mpl_session.h
# End Source File
# Begin Source File

SOURCE=..\..\projects\Fusion\src\asmlib_mgr\inc\asmlib_common.h
# End Source File
# Begin Source File

SOURCE=..\..\projects\Fusion\src\asmlib_mgr\inc\asmlib_mpl_api.h
# End Source File
# Begin Source File

SOURCE=.\src\inc\asmlib_sd_caps.h
# End Source File
# Begin Source File

SOURCE=.\src\inc\asmlib_sd_client_nfy.h
# End Source File
# Begin Source File

SOURCE=.\src\inc\asmlib_sd_common.h
# End Source File
# Begin Source File

SOURCE=.\src\inc\asmlib_sd_conn_session.h
# End Source File
# Begin Source File

SOURCE=.\src\inc\asmlib_sd_event.h
# End Source File
# Begin Source File

SOURCE=.\src\inc\asmlib_sd_index.h
# End Source File
# Begin Source File

SOURCE=.\src\inc\asmlib_sd_initerm.h
# End Source File
# Begin Source File

SOURCE=.\src\inc\asmlib_sd_inpoint_delayer.h
# End Source File
# Begin Source File

SOURCE=.\src\inc\asmlib_sd_matcher_port.h
# End Source File
# Begin Source File

SOURCE=.\src\inc\asmlib_sd_os_port.h
# End Source File
# Begin Source File

SOURCE=.\src\inc\asmlib_sd_parser.h
# End Source File
# Begin Source File

SOURCE=.\src\inc\asmlib_sd_parser_port.h
# End Source File
# Begin Source File

SOURCE=.\src\inc\asmlib_sd_playback.h
# End Source File
# Begin Source File

SOURCE=.\src\inc\asmlib_sd_reactor.h
# End Source File
# Begin Source File

SOURCE=.\src\inc\asmlib_sd_record.h
# End Source File
# Begin Source File

SOURCE=.\src\inc\asmlib_sd_shared_session.h
# End Source File
# Begin Source File

SOURCE=.\src\inc\asmlib_sd_shared_session_list.h
# End Source File
# Begin Source File

SOURCE=.\src\inc\asmlib_sd_test_signal_callback.h
# End Source File
# End Group
# Begin Group "Resource Files"

# PROP Default_Filter "ico;cur;bmp;dlg;rc2;rct;bin;rgs;gif;jpg;jpeg;jpe"
# End Group
# Begin Group "export"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\inc\asmlib_sd.h
# End Source File
# Begin Source File

SOURCE=.\inc\asmlib_sd_debug.h
# End Source File
# Begin Source File

SOURCE=.\inc\asmlib_sd_record_info.h
# End Source File
# Begin Source File

SOURCE=.\inc\asmlib_sd_signaling_info.h
# End Source File
# End Group
# End Target
# End Project
