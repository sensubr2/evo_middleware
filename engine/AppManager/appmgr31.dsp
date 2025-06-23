# Microsoft Developer Studio Project File - Name="appmgr31" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=appmgr31 - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "appmgr31.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "appmgr31.mak" CFG="appmgr31 - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "appmgr31 - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE "appmgr31 - Win32 Debug" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "appmgr31 - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir ".\..\..\IRDComponent\iEngine\x86"
# PROP Intermediate_Dir ".\x86"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /YX /FD /c
# ADD CPP /nologo /MT /W3 /GX /O2 /I "..\..\casm\inc" /I "..\..\hdi3\inc" /I "..\..\api_3_1\inc" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /YX /FD /c
# ADD BASE RSC /l 0x809
# ADD RSC /l 0x809
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo /out:".\..\..\IRDComponent\iEngine\x86\appman.lib"

!ELSEIF  "$(CFG)" == "appmgr31 - Win32 Debug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Debug"
# PROP BASE Intermediate_Dir "Debug"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir ".\x86debug"
# PROP Intermediate_Dir ".\x86debug"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /GX /Z7 /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /YX /FD /c
# ADD CPP /nologo /MTd /W3 /GX /Z7 /Od /I "..\..\casm\inc" /I "..\..\hdi3\inc" /I "..\..\api_3_1\inc" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "OUTPUT_DEBUG_INFO" /D "OUTPUT_FONT_INFO" /D "OUTPUT_HOURGLASS_INFO" /YX /FD /c
# ADD BASE RSC /l 0x809
# ADD RSC /l 0x809
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo /out:".\x86debug\appman.lib"

!ENDIF 

# Begin Target

# Name "appmgr31 - Win32 Release"
# Name "appmgr31 - Win32 Debug"
# Begin Group "source files"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\code\appams.c
# End Source File
# Begin Source File

SOURCE=.\code\appbook.c
# End Source File
# Begin Source File

SOURCE=.\code\appfont.c
# End Source File
# Begin Source File

SOURCE=.\code\apphour.c
# End Source File
# Begin Source File

SOURCE=.\code\appkeybd.c
# End Source File
# Begin Source File

SOURCE=.\code\appmgr.c
# End Source File
# Begin Source File

SOURCE=.\code\appmgver.c
# End Source File
# Begin Source File

SOURCE=.\code\appurl.c
# End Source File
# End Group
# Begin Group "include files"

# PROP Default_Filter ""
# End Group
# End Target
# End Project
