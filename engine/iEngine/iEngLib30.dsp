# Microsoft Developer Studio Project File - Name="iEngLib30" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=iEngLib30 - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "iEngLib30.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "iEngLib30.mak" CFG="iEngLib30 - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "iEngLib30 - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE "iEngLib30 - Win32 Debug" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "iEngLib30 - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir ".\x86"
# PROP Intermediate_Dir ".\x86"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /YX /FD /c
# ADD CPP /nologo /MT /W3 /GX /O2 /I "w:\core_3_0\include" /I "w:\api_3_0\inc" /I "w:\hdi3\inc" /I "w:\kernel\inc" /I "w:\Core_3_0\system\code" /I "w:\core_3_0\ofs\code" /I "w:\iengine\ienglib\include" /I "w:\core_3_0\gfx\code" /D "NDEBUG" /D "WIN32" /D "_WINDOWS" /FD /c
# SUBTRACT CPP /YX
# ADD BASE RSC /l 0x809
# ADD RSC /l 0x809
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo /out:".\x86\ienglib.lib"

!ELSEIF  "$(CFG)" == "iEngLib30 - Win32 Debug"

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
# ADD CPP /nologo /MTd /W3 /GX /Z7 /Od /I "w:\core_3_0\include" /I "w:\api_3_0\inc" /I "w:\hdi3\inc" /I "w:\kernel\inc" /I "w:\Core_3_0\system\code" /I "w:\core_3_0\ofs\code" /I "w:\iengine\ienglib\include" /I "w:\core_3_0\gfx\code" /D "_DEBUG" /D "WIN32" /D "_WINDOWS" /FR /FD /c
# SUBTRACT CPP /YX
# ADD BASE RSC /l 0x809
# ADD RSC /l 0x809
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo /out:".\x86debug\ienglib.lib"

!ENDIF 

# Begin Target

# Name "iEngLib30 - Win32 Release"
# Name "iEngLib30 - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "*.c,*.cpp,*.h"
# Begin Source File

SOURCE=.\code\api_ieng.c
# End Source File
# Begin Source File

SOURCE=.\Code\bdom.c
# End Source File
# Begin Source File

SOURCE=.\Code\davinci.c
# End Source File
# Begin Source File

SOURCE=.\code\ieng_tmr.c
# End Source File
# Begin Source File

SOURCE=.\code\ieng_ver.c
# End Source File
# Begin Source File

SOURCE=.\code\iengine.c
# End Source File
# Begin Source File

SOURCE=.\code\iengtask.c
# End Source File
# Begin Source File

SOURCE=.\code\vod_int.c
# End Source File
# Begin Source File

SOURCE=.\code\vod_stub.c
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "*.h"
# Begin Source File

SOURCE=.\include\bdom.h
# End Source File
# Begin Source File

SOURCE=.\include\ieng_cfg.h
# End Source File
# Begin Source File

SOURCE=.\include\ieng_tmr.h
# End Source File
# Begin Source File

SOURCE=.\include\iengine.h
# End Source File
# Begin Source File

SOURCE=.\include\iengtask.h
# End Source File
# Begin Source File

SOURCE=.\include\vod_ieng.h
# End Source File
# Begin Source File

SOURCE=.\include\vod_int.h
# End Source File
# Begin Source File

SOURCE=.\include\vod_vod.h
# End Source File
# End Group
# End Target
# End Project
