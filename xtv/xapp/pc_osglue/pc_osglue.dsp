# Microsoft Developer Studio Project File - Name="XOSGlue" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=XOSGlue - Win32 DirecTV
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "XOSGlue.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "XOSGlue.mak" CFG="XOSGlue - Win32 DirecTV"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "XOSGlue - Win32 Sky_Dual_Decode" (based on "Win32 (x86) Static Library")
!MESSAGE "XOSGlue - Win32 Sky3B" (based on "Win32 (x86) Static Library")
!MESSAGE "XOSGlue - Win32 DirecTV" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""$/Tree/TOOLS/XTVTestApp/XOSGlue", WBSCAAAA"
# PROP Scc_LocalPath "."
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "XOSGlue - Win32 Sky_Dual_Decode"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "XOSGlue___Win32_Sky_Dual_Decode"
# PROP BASE Intermediate_Dir "XOSGlue___Win32_Sky_Dual_Decode"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "XOSGlue___Win32_Sky_Dual_Decode"
# PROP Intermediate_Dir "XOSGlue___Win32_Sky_Dual_Decode"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /FD /GZ /c
# SUBTRACT BASE CPP /YX
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\..\..\inc" /I "..\..\inc" /I "..\..\..\..\include" /I "..\..\..\..\..\opentv\include" /I "..\..\..\xrpc\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "XOSGlue - Win32 Sky3B"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "XOSGlue___Win32_Sky3B"
# PROP BASE Intermediate_Dir "XOSGlue___Win32_Sky3B"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "XOSGlue___Win32_Sky3B"
# PROP Intermediate_Dir "XOSGlue___Win32_Sky3B"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\..\..\inc" /I "..\..\..\..\include" /I "..\..\..\..\..\opentv\include" /I "..\..\..\xrpc\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\..\..\inc" /I "..\..\..\..\include" /I "..\..\..\..\..\opentv\include" /I "..\..\..\xrpc\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "XOSGlue - Win32 DirecTV"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "XOSGlue___Win32_DirecTV"
# PROP BASE Intermediate_Dir "XOSGlue___Win32_DirecTV"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "XOSGlue___Win32_DirecTV"
# PROP Intermediate_Dir "XOSGlue___Win32_DirecTV"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\..\..\inc" /I "..\..\..\..\include" /I "..\..\..\..\..\opentv\include" /I "..\..\..\xrpc\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /FD /GZ /c
# ADD CPP /nologo /ML /W3 /GX /Od /I "." /I "./inc" /I "../../../xtvpvr42/xtvser/inc" /I "..\..\inc" /D "WIN32" /D "NDEBUG" /D "_MBCS" /D "_LIB" /FR /Fo"XOSGlue___Win32_DirecTV0/" /Fd"XOSGlue___Win32_DirecTV0/" /FD /c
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

# Name "XOSGlue - Win32 Sky_Dual_Decode"
# Name "XOSGlue - Win32 Sky3B"
# Name "XOSGlue - Win32 DirecTV"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\src\mem_man.c
# End Source File
# Begin Source File

SOURCE=.\src\portwin.c
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# End Group
# End Target
# End Project
