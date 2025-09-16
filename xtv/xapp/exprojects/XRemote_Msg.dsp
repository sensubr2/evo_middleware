# Microsoft Developer Studio Project File - Name="xremote_msg" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=xremote_msg - Win32 XTV6
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "xremote_msg.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "xremote_msg.mak" CFG="xremote_msg - Win32 XTV6"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "xremote_msg - Win32 PVOD" (based on "Win32 (x86) Static Library")
!MESSAGE "xremote_msg - Win32 PVOD FOXTEL" (based on "Win32 (x86) Static Library")
!MESSAGE "xremote_msg - Win32 XTV6" (based on "Win32 (x86) Static Library")
!MESSAGE "xremote_msg - Win32 XTV6 FOXTEL" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "xremote_msg - Win32 PVOD"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "xremote_msg___Win32_PVOD"
# PROP BASE Intermediate_Dir "xremote_msg___Win32_PVOD"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "xremote_msg___Win32_PVOD"
# PROP Intermediate_Dir "xremote_msg___Win32_PVOD"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\XCOM\inc" /I "..\..\..\xremote_msg\inc" /I "..\inc" /I "..\..\Include" /I "..\..\..\inc" /I "..\..\..\..\include" /I "..\..\..\..\..\opentv\include" /I "..\..\..\xrpc\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\XCOM\inc" /I "..\..\..\xremote_msg\inc" /I "..\inc" /I "..\..\Include" /I "..\..\..\inc" /I "..\..\..\..\include" /I "..\..\..\..\..\opentv\include" /I "..\..\..\xrpc\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XDEBUG_FLD_COMPILE_LEVEL" /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "xremote_msg - Win32 PVOD FOXTEL"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "xremote_msg___Win32_PVOD_FOXTEL"
# PROP BASE Intermediate_Dir "xremote_msg___Win32_PVOD_FOXTEL"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "xremote_msg___Win32_PVOD_FOXTEL"
# PROP Intermediate_Dir "xremote_msg___Win32_PVOD_FOXTEL"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\XCOM\inc" /I "..\..\..\xremote_msg\inc" /I "..\inc" /I "..\..\Include" /I "..\..\..\inc" /I "..\..\..\..\include" /I "..\..\..\..\..\opentv\include" /I "..\..\..\xrpc\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XDEBUG_FLD_COMPILE_LEVEL" /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\XCOM\inc" /I "..\..\..\xremote_msg\inc" /I "..\inc" /I "..\..\Include" /I "..\..\..\inc" /I "..\..\..\..\include" /I "..\..\..\..\..\opentv\include" /I "..\..\..\xrpc\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "xremote_msg - Win32 XTV6"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "xremote_msg___Win32_XTV6"
# PROP BASE Intermediate_Dir "xremote_msg___Win32_XTV6"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "xremote_msg___Win32_XTV6"
# PROP Intermediate_Dir "xremote_msg___Win32_XTV6"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\XCOM\inc" /I "..\..\..\xremote_msg\inc" /I "..\inc" /I "..\..\Include" /I "..\..\..\inc" /I "..\..\..\..\include" /I "..\..\..\..\..\opentv\include" /I "..\..\..\xrpc\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XDEBUG_FLD_COMPILE_LEVEL" /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\XCOM\inc" /I "..\..\xremote_msg\inc" /I "..\inc" /I "..\..\Include" /I "..\..\..\inc" /I "..\..\..\..\include" /I "..\..\..\..\..\opentv\include" /I "..\..\xrpc\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XREMOTEMSG_" /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "xremote_msg - Win32 XTV6 FOXTEL"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "xremote_msg___Win32_XTV6_FOXTEL"
# PROP BASE Intermediate_Dir "xremote_msg___Win32_XTV6_FOXTEL"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "xremote_msg___Win32_XTV6_FOXTEL"
# PROP Intermediate_Dir "xremote_msg___Win32_XTV6_FOXTEL"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\XCOM\inc" /I "..\..\..\xremote_msg\inc" /I "..\inc" /I "..\..\Include" /I "..\..\..\inc" /I "..\..\..\..\include" /I "..\..\..\..\..\opentv\include" /I "..\..\..\xrpc\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XDEBUG_FLD_COMPILE_LEVEL" /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\XCOM\inc" /I "..\..\xremote_msg\inc" /I "..\inc" /I "..\..\Include" /I "..\..\..\inc" /I "..\..\..\..\include" /I "..\..\..\..\..\opentv\include" /I "..\..\xrpc\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XREMOTEMSG_LEGACY" /FD /GZ /c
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

# Name "xremote_msg - Win32 PVOD"
# Name "xremote_msg - Win32 PVOD FOXTEL"
# Name "xremote_msg - Win32 XTV6"
# Name "xremote_msg - Win32 XTV6 FOXTEL"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=..\..\xremote_msg\src\PCcomGlue.c
# End Source File
# Begin Source File

SOURCE=..\..\xremote_msg\src\XCom.c
# End Source File
# Begin Source File

SOURCE=..\..\xremote_msg\src\XComRcv.c
# End Source File
# Begin Source File

SOURCE=..\..\xremote_msg\src\XComSend.c
# End Source File
# Begin Source File

SOURCE=..\..\xremote_msg\src\XRemoteMsg.c
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# End Group
# End Target
# End Project
