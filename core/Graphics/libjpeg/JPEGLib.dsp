# Microsoft Developer Studio Project File - Name="JPEGLib" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=JPEGLib - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "JPEGLib.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "JPEGLib.mak" CFG="JPEGLib - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "JPEGLib - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE "JPEGLib - Win32 Debug" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName "JPEGLib"
# PROP Scc_LocalPath "."
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "JPEGLib - Win32 Release"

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
# ADD CPP /nologo /W3 /GX /O2 /I ".\include" /I "..\..\..\MHC_HDI4\INC" /I "..\..\..\MHC_CORE_4_0\API_4_0\inc" /D "WIN32" /D "NDEBUG" /D "_MBCS" /D "_LIB" /D HDI=4 /D "JPEGDECODE_USED" /YX /FD /c
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "JPEGLib - Win32 Debug"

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
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /YX /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I ".\include" /I "..\..\..\MHC_HDI4\INC" /I "..\..\..\MHC_CORE_4_0\API_4_0\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "JPEGDECODE_USED" /D HDI=4 /YX /FD /GZ /c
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

# Name "JPEGLib - Win32 Release"
# Name "JPEGLib - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\code\jcomapi.c
# End Source File
# Begin Source File

SOURCE=.\code\jdapi.c
# End Source File
# Begin Source File

SOURCE=.\code\jdapimin.c
# End Source File
# Begin Source File

SOURCE=.\code\jdapistd.c
# End Source File
# Begin Source File

SOURCE=.\code\jdatadst.c
# End Source File
# Begin Source File

SOURCE=.\code\jdatasrc.c
# End Source File
# Begin Source File

SOURCE=.\code\jdcoefct.c
# End Source File
# Begin Source File

SOURCE=.\code\jdcolor.c
# End Source File
# Begin Source File

SOURCE=.\code\jddctmgr.c
# End Source File
# Begin Source File

SOURCE=.\code\jdfileparser.c
# End Source File
# Begin Source File

SOURCE=.\code\jdhuff.c
# End Source File
# Begin Source File

SOURCE=.\code\jdinput.c
# End Source File
# Begin Source File

SOURCE=.\code\jdinternals.c
# End Source File
# Begin Source File

SOURCE=.\code\jdmainct.c
# End Source File
# Begin Source File

SOURCE=.\code\jdmarker.c
# End Source File
# Begin Source File

SOURCE=.\code\jdmaster.c
# End Source File
# Begin Source File

SOURCE=.\code\jdmerge.c
# End Source File
# Begin Source File

SOURCE=.\code\jdphuff.c
# End Source File
# Begin Source File

SOURCE=.\code\jdpostct.c
# End Source File
# Begin Source File

SOURCE=.\code\jdsample.c
# End Source File
# Begin Source File

SOURCE=.\code\jerror.c
# End Source File
# Begin Source File

SOURCE=.\code\jidctflt.c
# End Source File
# Begin Source File

SOURCE=.\code\jidctfst.c
# End Source File
# Begin Source File

SOURCE=.\code\jidctint.c
# End Source File
# Begin Source File

SOURCE=.\code\jidctred.c
# End Source File
# Begin Source File

SOURCE=.\code\jmemmgr.c
# End Source File
# Begin Source File

SOURCE=.\code\jmemnobs.c
# End Source File
# Begin Source File

SOURCE=.\code\jquant1.c
# End Source File
# Begin Source File

SOURCE=.\code\jquant2.c
# End Source File
# Begin Source File

SOURCE=.\code\jutils.c
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=.\include\jconfig.h
# End Source File
# Begin Source File

SOURCE=.\include\jdct.h
# End Source File
# Begin Source File

SOURCE=.\include\jdfileparser.h
# End Source File
# Begin Source File

SOURCE=.\include\jdhuff.h
# End Source File
# Begin Source File

SOURCE=.\include\jdinternals.h
# End Source File
# Begin Source File

SOURCE=.\include\jerror.h
# End Source File
# Begin Source File

SOURCE=.\include\jinclude.h
# End Source File
# Begin Source File

SOURCE=.\include\jmemsys.h
# End Source File
# Begin Source File

SOURCE=.\include\jmorecfg.h
# End Source File
# Begin Source File

SOURCE=.\include\jpegint.h
# End Source File
# Begin Source File

SOURCE=.\include\jpeglib.h
# End Source File
# End Group
# End Target
# End Project
