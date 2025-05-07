# Microsoft Developer Studio Project File - Name="GUIGFXWrapper" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=GUIGFXWrapper - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "GUIGFXWrapper.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "GUIGFXWrapper.mak" CFG="GUIGFXWrapper - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "GUIGFXWrapper - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE "GUIGFXWrapper - Win32 Debug" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName "GUIGFXWrapper"
# PROP Scc_LocalPath "."
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "GUIGFXWrapper - Win32 Release"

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
# ADD CPP /nologo /MT /W3 /GX /O2 /I "..\davinci\include" /I "include" /I "..\fontfusn\include" /I "..\include" /I "..\libpng\include" /I "..\libgif\include" /I "..\zlib\include" /I "..\..\MHDK\kernel2\Inc" /I "..\..\..\MHC_CORE_4_0\API_4_0\inc" /I "..\..\..\MHC_HDI4\INC" /I "..\..\..\MHC_CORE_4_0\CORE_4_0\include" /I "..\..\..\MHC_CASM\CASM\Inc" /I "..\..\interactiveheaders" /I "..\..\..\XTV_Tools_VOB\XTVser_inc_Comp\mor" /I "..\..\..\XTV_Tools_VOB\nds_include\mor" /D "NDEBUG" /D "WIN32" /D "_LIB" /D "GRAPHICS_DV3_USED" /D "SUBTITLE_SUPPORTED" /D "HD_GRAPHICS" /D "GIFDECODE_USED" /YX /FD /c
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "GUIGFXWrapper - Win32 Debug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "GUIGFXWrapper___Win32_Debug"
# PROP BASE Intermediate_Dir "GUIGFXWrapper___Win32_Debug"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "GUIGFXWrapper___Win32_Debug"
# PROP Intermediate_Dir "GUIGFXWrapper___Win32_Debug"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /YX /FD /GZ /c
# ADD CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /I "..\davinci\include" /I "include" /I "..\fontfusn\include" /I "..\include" /I "..\libpng\include" /I "..\libgif\include" /I "..\zlib\include" /I "..\..\MHDK\kernel2\Inc" /I "..\..\..\MHC_CORE_4_0\API_4_0\inc" /I "..\..\..\MHC_HDI4\INC" /I "..\..\..\MHC_CORE_4_0\CORE_4_0\include" /I "..\..\..\MHC_CASM\CASM\Inc" /I "..\..\interactiveheaders" /I "..\..\..\XTV_Tools_VOB\XTVser_inc_Comp\mor" /I "..\..\..\XTV_Tools_VOB\nds_include\mor" /D "_DEBUG" /D "WIN32" /D "_LIB" /D "GRAPHICS_DV3_USED" /D "SUBTITLE_SUPPORTED" /D "HD_GRAPHICS" /D "GIFDECODE_USED" /YX /FD /I /GZ /c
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

# Name "GUIGFXWrapper - Win32 Release"
# Name "GUIGFXWrapper - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\code\bitmap.c
# End Source File
# Begin Source File

SOURCE=.\code\draw.c
# End Source File
# Begin Source File

SOURCE=.\code\fp_bitmap.c
# End Source File
# Begin Source File

SOURCE=.\code\gfxtask.c
# End Source File
# Begin Source File

SOURCE=.\code\graphicobject.c
# End Source File
# Begin Source File

SOURCE=.\code\lang.c
# End Source File
# Begin Source File

SOURCE=.\code\listman.c
# End Source File
# Begin Source File

SOURCE=.\code\listobj.c
# End Source File
# Begin Source File

SOURCE=.\code\marq.c
# End Source File
# Begin Source File

SOURCE=.\code\object.c
# End Source File
# Begin Source File

SOURCE=.\code\scale.c
# End Source File
# Begin Source File

SOURCE=.\code\scrnman.c
# End Source File
# Begin Source File

SOURCE=.\code\still.c
# End Source File
# Begin Source File

SOURCE=.\code\string.c
# End Source File
# Begin Source File

SOURCE=.\code\stubs.c
# End Source File
# Begin Source File

SOURCE=.\code\text.c
# End Source File
# Begin Source File

SOURCE=.\code\textwrap.c
# End Source File
# Begin Source File

SOURCE=.\code\video.c
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# End Group
# End Target
# End Project
