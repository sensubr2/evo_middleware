# Microsoft Developer Studio Project File - Name="XExplorerFS" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=XExplorerFS - Win32 DebugA3
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "XExplorerFS.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "XExplorerFS.mak" CFG="XExplorerFS - Win32 DebugA3"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "XExplorerFS - Win32 DebugDVB" (based on "Win32 (x86) Static Library")
!MESSAGE "XExplorerFS - Win32 DebugDSS" (based on "Win32 (x86) Static Library")
!MESSAGE "XExplorerFS - Win32 DebugDSS5528" (based on "Win32 (x86) Static Library")
!MESSAGE "XExplorerFS - Win32 DebugA3" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "XExplorerFS - Win32 DebugDVB"

# PROP BASE Use_MFC 2
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "XExplorerFS___Win32_DebugDVB"
# PROP BASE Intermediate_Dir "XExplorerFS___Win32_DebugDVB"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug\DebugDVB"
# PROP Intermediate_Dir "Debug\DebugDVB"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MDd /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_AFXDLL" /D "_MBCS" /YX /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "..\inc" /I "..\raspchip\inc" /I "..\XExplorerFS\inc" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "DBG_VIA_XTV_HARM_TRACE" /D "DVB_PLATFORM" /FD /GZ /c
# SUBTRACT CPP /Fr /YX /Yc /Yu
# ADD BASE RSC /l 0x409 /d "_DEBUG" /d "_AFXDLL"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "XExplorerFS - Win32 DebugDSS"

# PROP BASE Use_MFC 2
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "XExplorerFS___Win32_DebugDSS"
# PROP BASE Intermediate_Dir "XExplorerFS___Win32_DebugDSS"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug\DebugDSS"
# PROP Intermediate_Dir "Debug\DebugDSS"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MDd /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_AFXDLL" /D "_MBCS" /YX /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "..\inc" /I "..\raspchip\inc" /I "..\XExplorerFS\inc" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "DBG_VIA_PRINTF" /D "DSS_PLATFORM" /FD /GZ /c
# SUBTRACT CPP /YX
# ADD BASE RSC /l 0x409 /d "_DEBUG" /d "_AFXDLL"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "XExplorerFS - Win32 DebugDSS5528"

# PROP BASE Use_MFC 2
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "XExplorerFS___Win32_DebugDSS5528"
# PROP BASE Intermediate_Dir "XExplorerFS___Win32_DebugDSS5528"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug\DebugDSS5528"
# PROP Intermediate_Dir "Debug\DebugDSS5528"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MDd /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_AFXDLL" /D "_MBCS" /YX /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "..\inc" /I "..\raspchip\inc" /I "..\XExplorerFS\inc" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "DBG_VIA_PRINTF" /D "DSS_PLATFORM" /D "ST5528" /FD /GZ /c
# SUBTRACT CPP /YX
# ADD BASE RSC /l 0x409 /d "_DEBUG" /d "_AFXDLL"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "XExplorerFS - Win32 DebugA3"

# PROP BASE Use_MFC 2
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "XExplorerFS___Win32_DebugA3"
# PROP BASE Intermediate_Dir "XExplorerFS___Win32_DebugA3"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug\DebugA3"
# PROP Intermediate_Dir "Debug\DebugA3"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MDd /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_AFXDLL" /D "_MBCS" /YX /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "..\inc" /I "..\raspchip\inc" /I "..\XExplorerFS\inc" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "DBG_VIA_PRINTF" /D "A3_PLATFORM" /FD /GZ /c
# SUBTRACT CPP /YX
# ADD BASE RSC /l 0x409 /d "_DEBUG" /d "_AFXDLL"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ENDIF 

# Begin Target

# Name "XExplorerFS - Win32 DebugDVB"
# Name "XExplorerFS - Win32 DebugDSS"
# Name "XExplorerFS - Win32 DebugDSS5528"
# Name "XExplorerFS - Win32 DebugA3"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\src\XExpBaseFS.cpp
# End Source File
# Begin Source File

SOURCE=.\src\XExpPcWinFS.cpp
# End Source File
# Begin Source File

SOURCE=.\src\XExpPcXTVFS.cpp
# End Source File
# Begin Source File

SOURCE=.\src\XExpSerialCom.cpp
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=.\inc\powerstate.h
# End Source File
# Begin Source File

SOURCE=.\inc\XExpBaseFS.h
# End Source File
# Begin Source File

SOURCE=.\inc\XExpPcWinFS.h
# End Source File
# Begin Source File

SOURCE=.\inc\XExpPcXTVFS.h
# End Source File
# Begin Source File

SOURCE=.\inc\XExpSerialCom.h
# End Source File
# Begin Source File

SOURCE=.\inc\xtvfsapi.h
# End Source File
# Begin Source File

SOURCE=.\inc\XtvHD.h
# End Source File
# Begin Source File

SOURCE=.\inc\xtvtypes.h
# End Source File
# End Group
# End Target
# End Project
