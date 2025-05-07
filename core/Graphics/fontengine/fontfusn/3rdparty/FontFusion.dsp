# Microsoft Developer Studio Project File - Name="FontFusion" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=FontFusion - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "FontFusion.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "FontFusion.mak" CFG="FontFusion - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "FontFusion - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE "FontFusion - Win32 Debug" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName "FontFusion"
# PROP Scc_LocalPath "."
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "FontFusion - Win32 Release"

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
# ADD CPP /nologo /MT /W3 /GX /O2 /I "include" /I "..\..\..\MHC_HDI4\INC" /I "..\..\..\MHC_CORE_4_0\API_4_0\inc" /I "..\zlib\include" /D "WIN32" /D "NDEBUG" /D "_LIB" /YX /FD /c
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "FontFusion - Win32 Debug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "FontFusion___Win32_Debug"
# PROP BASE Intermediate_Dir "FontFusion___Win32_Debug"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "FontFusion___Win32_Debug"
# PROP Intermediate_Dir "FontFusion___Win32_Debug"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /YX /FD /GZ /c
# ADD CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /I "include" /I "..\..\..\MHC_HDI4\INC" /I "..\..\..\MHC_CORE_4_0\API_4_0\inc" /I "..\zlib\include" /D "WIN32" /D "_DEBUG" /D "_LIB" /YX /FD /GZ /c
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

# Name "FontFusion - Win32 Release"
# Name "FontFusion - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\code\autogrid.c
# End Source File
# Begin Source File

SOURCE=.\code\bdf.c
# End Source File
# Begin Source File

SOURCE=.\code\cstream.c
# End Source File
# Begin Source File

SOURCE=.\code\fft1hint.c
# End Source File
# Begin Source File

SOURCE=.\code\fnt.c
# End Source File
# Begin Source File

SOURCE=.\code\ghints.c
# End Source File
# Begin Source File

SOURCE=.\code\glyph.c
# End Source File
# Begin Source File

SOURCE=.\code\hstrat97.c
# End Source File
# Begin Source File

SOURCE=.\code\ldecode.c
# End Source File
# Begin Source File

SOURCE=.\code\orion.c
# End Source File
# Begin Source File

SOURCE=.\code\pclread.c
# End Source File
# Begin Source File

SOURCE=.\code\pfrread.c
# End Source File
# Begin Source File

SOURCE=.\code\scoder.c
# End Source File
# Begin Source File

SOURCE=.\code\shapet.c
# End Source File
# Begin Source File

SOURCE=.\code\sniffer.c
# End Source File
# Begin Source File

SOURCE=.\code\spdread.c
# End Source File
# Begin Source File

SOURCE=.\code\strkconv.c
# End Source File
# Begin Source File

SOURCE=.\code\t1.c
# End Source File
# Begin Source File

SOURCE=.\code\t2k.c
# End Source File
# Begin Source File

SOURCE=.\code\t2kextra.c
# End Source File
# Begin Source File

SOURCE=.\code\t2ksbit.c
# End Source File
# Begin Source File

SOURCE=.\code\t2ksc.c
# End Source File
# Begin Source File

SOURCE=.\code\t2kstrk1.c
# End Source File
# Begin Source File

SOURCE=.\code\t2kstrm.c
# End Source File
# Begin Source File

SOURCE=.\code\t2ktt.c
# End Source File
# Begin Source File

SOURCE=.\code\truetype.c
# End Source File
# Begin Source File

SOURCE=.\code\tsimem.c
# End Source File
# Begin Source File

SOURCE=.\code\util.c
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# End Group
# End Target
# End Project
