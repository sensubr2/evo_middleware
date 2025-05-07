# Microsoft Developer Studio Project File - Name="GIFLib" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=GIFLib - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "GIFLib.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "GIFLib.mak" CFG="GIFLib - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "GIFLib - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE "GIFLib - Win32 Debug" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "GIFLib - Win32 Release"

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
# ADD CPP /nologo /W3 /GX /O2 /I "..\..\..\MHC_HDI4\INC" /I "..\..\MHDK\kernel2\inc" /I "..\..\interactiveheaders" /I "..\..\..\MHC_CORE_4_0\API_4_0\inc" /I "..\..\..\MHC_CORE_4_0\CORE_4_0\include" /I ".\include" /I "..\..\core_4_0\memman\code" /I "..\..\..\XTV_Tools_VOB\XTVser_inc_Comp\mor" /I "..\..\..\XTV_Tools_VOB\nds_include\mor" /D "WIN32" /D "NDEBUG" /D "_MBCS" /D "_LIB" /D "GIFDECODE_USED" /D "GFXTASK_USED" /YX /FD /c
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "GIFLib - Win32 Debug"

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
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "..\..\..\MHC_HDI4\INC" /I "..\..\MHDK\kernel2\inc" /I "..\..\..\MHC_CORE_4_0\API_4_0\inc" /I "..\..\interactiveheaders" /I "..\..\..\MHC_CORE_4_0\CORE_4_0\include" /I ".\include" /I "..\..\core_4_0\memman\code" /I "..\..\..\XTV_Tools_VOB\XTVser_inc_Comp\mor" /I "..\..\..\XTV_Tools_VOB\nds_include\mor" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "GIFDECODE_USED" /D "GFXTASK_USED" /YX /FD /GZ /c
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

# Name "GIFLib - Win32 Release"
# Name "GIFLib - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\code\apigif.c
# End Source File
# Begin Source File

SOURCE=.\code\gif.c
# End Source File
# Begin Source File

SOURCE=.\code\gif_agif.c
# End Source File
# Begin Source File

SOURCE=.\code\gif_call.c
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=.\include\gif_agif.h
# End Source File
# Begin Source File

SOURCE=.\include\gif_event.h
# End Source File
# End Group
# End Target
# End Project
