# Microsoft Developer Studio Project File - Name="xrpc" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=xrpc - Win32 XTV6
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "xrpc.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "xrpc.mak" CFG="xrpc - Win32 XTV6"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "xrpc - Win32 PVOD" (based on "Win32 (x86) Static Library")
!MESSAGE "xrpc - Win32 PVOD FOXTEL" (based on "Win32 (x86) Static Library")
!MESSAGE "xrpc - Win32 XTV6" (based on "Win32 (x86) Static Library")
!MESSAGE "xrpc - Win32 XTV6 FOXTEL" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "xrpc - Win32 PVOD"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "xrpc___Win32_PVOD"
# PROP BASE Intermediate_Dir "xrpc___Win32_PVOD"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "xrpc___Win32_PVOD"
# PROP Intermediate_Dir "xrpc___Win32_PVOD"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\..\..\Xrpc\Xrpcgen\XRPCGEN_xapp_sky\general\src" /I "..\xrpc\sky\inc" /I "..\..\..\xrpc\Xrpcgen\XRPCGEN_xapp_sky\client\src" /I "..\..\..\Xrpc\Xrpcgen\XRPCGEN_xapp_sky\inc" /I "..\..\..\xrpc\xrpcgen\generatedcode\client\src" /I "..\..\..\xremote_msg\inc" /I "..\..\Include" /I "..\..\..\xrpc\xrpcgen\GeneratedCode\inc" /I "..\..\..\inc" /I "..\..\..\xrpc\inc" /I "..\..\..\..\include" /I "..\..\..\..\..\opentv\include" /I "..\..\..\xremotemsg\inc" /I "..\..\..\coreporting\opentv\inc" /I "..\..\..\pscser\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /FR /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\..\..\Xrpc\Xrpcgen\XRPCGEN_xapp_plus\general\src" /I "..\xrpc\sky\inc" /I "..\..\..\xrpc\Xrpcgen\XRPCGEN_xapp_plus\client\src" /I "..\..\..\Xrpc\Xrpcgen\XRPCGEN_xapp_plus\inc" /I "..\..\..\xremote_msg\inc" /I "..\..\Include" /I "..\..\..\inc" /I "..\..\..\xrpc\inc" /I "..\..\..\..\include" /I "..\..\..\xremotemsg\inc" /I "..\..\..\xpsched\inc" /I "..\..\..\xpvr\inc" /I "..\..\..\coreporting\opentv\inc" /I "..\..\..\coreporting\opentv\src" /I "..\..\..\pscser\inc" /I "..\..\..\..\..\opentv\include" /I "..\xrpc\sky\src" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XAPP_PROJECT_PVOD" /D "XAPP_PROJECT_OLD_XTV6" /FR /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "xrpc - Win32 PVOD FOXTEL"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "xrpc___Win32_PVOD_FOXTEL"
# PROP BASE Intermediate_Dir "xrpc___Win32_PVOD_FOXTEL"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "xrpc___Win32_PVOD_FOXTEL"
# PROP Intermediate_Dir "xrpc___Win32_PVOD_FOXTEL"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\..\..\Xrpc\Xrpcgen\XRPCGEN_xapp_plus\general\src" /I "..\xrpc\sky\inc" /I "..\..\..\xrpc\Xrpcgen\XRPCGEN_xapp_plus\client\src" /I "..\..\..\Xrpc\Xrpcgen\XRPCGEN_xapp_plus\inc" /I "..\..\..\xremote_msg\inc" /I "..\..\Include" /I "..\..\..\inc" /I "..\..\..\xrpc\inc" /I "..\..\..\..\include" /I "..\..\..\xremotemsg\inc" /I "..\..\..\coreporting\opentv\inc" /I "..\..\..\coreporting\opentv\src" /I "..\..\..\pscser\inc" /I "..\..\..\..\..\opentv\include" /I "..\xrpc\sky\src" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XAPP_PROJECT_PVOD" /FR /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\..\..\xpsched\inc" /I "..\..\..\pscser\inc" /I "..\..\..\Xrpc\Xrpcgen\XRPCGEN_xapp_foxtel\general\src" /I "..\xrpc\foxtel\inc" /I "..\..\..\xrpc\Xrpcgen\XRPCGEN_xapp_foxtel\client\src" /I "..\..\xrpc\Xrpcgen\XRPCGEN_xapp_foxtel\client\src" /I "..\..\..\Xrpc\Xrpcgen\XRPCGEN_xapp_foxtel\inc" /I "..\..\..\xremote_msg\inc" /I "..\..\Include" /I "..\..\..\inc" /I "..\..\xrpc\inc" /I "..\..\..\..\include" /I "..\..\xremotemsg\inc" /I "..\..\..\coreporting\opentv\inc" /I "..\..\..\coreporting\opentv\src" /I "..\..\..\..\..\opentv\include" /I "..\xrpc\foxtel\src" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XAPP_PROJECT_PVOD" /D "XAPP_PROJECT_OLD_XTV6" /FR /FD /GZ "..\..\..\Xrpc\Xrpcgen\XRPCGEN_xapp_foxtel\general\src" /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "xrpc - Win32 XTV6"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "xrpc___Win32_XTV6"
# PROP BASE Intermediate_Dir "xrpc___Win32_XTV6"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "xrpc___Win32_XTV6"
# PROP Intermediate_Dir "xrpc___Win32_XTV6"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\..\Xrpc\Xrpcgen\XRPCGEN_xapp\general\src" /I "..\xrpc\sky\inc" /I "..\..\xrpc\Xrpcgen\XRPCGEN_xapp\client\src" /I "..\..\Xrpc\Xrpcgen\XRPCGEN_xapp\inc" /I "..\..\..\xremote_msg\inc" /I "..\..\Include" /I "..\..\..\inc" /I "..\..\..\xrpc\inc" /I "..\..\..\..\include" /I "..\..\..\xremotemsg\inc" /I "..\..\..\xpsched\inc" /I "..\..\..\xpvr\inc" /I "..\..\..\coreporting\opentv\inc" /I "..\..\..\coreporting\opentv\src" /I "..\..\..\pscser\inc" /I "..\..\..\..\..\opentv\include" /I "..\xrpc\skyplus\src" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XAPP_PROJECT_PVOD" /FR /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\..\Xrpc\Xrpcgen\XRPCGEN_xapp_skyplus\general\src" /I "..\..\Xrpc\Xrpcgen\XRPCGEN_xapp\general\src" /I "..\xrpc\skyplus\inc" /I "..\..\..\rcm\plugins_repository\generic\inc" /I "..\..\xrpc\Xrpcgen\XRPCGEN_xapp_skyplus\client\src" /I "..\..\xrpc\Xrpcgen\XRPCGEN_xapp\client\src" /I "..\..\Xrpc\Xrpcgen\XRPCGEN_xapp_skyplus\inc" /I "..\..\Xrpc\Xrpcgen\XRPCGEN_xapp\inc" /I "..\..\xremote_msg\inc" /I "..\..\Include" /I "..\..\..\inc" /I "..\..\xrpc\inc" /I "..\..\..\..\include" /I "..\..\xremotemsg\inc" /I "..\..\..\xpsched\inc" /I "..\..\..\xpvr\inc" /I "..\..\..\coreporting\opentv\inc" /I "..\..\..\coreporting\opentv\src" /I "..\..\..\pscser\inc" /I "..\..\..\..\..\opentv\include" /I "..\xrpc\skyplus\src" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XAPP_PROJECT_XTV6" /FR /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "xrpc - Win32 XTV6 FOXTEL"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "xrpc___Win32_XTV6_FOXTEL"
# PROP BASE Intermediate_Dir "xrpc___Win32_XTV6_FOXTEL"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "xrpc___Win32_XTV6_FOXTEL"
# PROP Intermediate_Dir "xrpc___Win32_XTV6_FOXTEL"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\..\..\xpsched\inc" /I "..\..\..\pscser\inc" /I "..\..\Xrpc\Xrpcgen\XRPCGEN_xapp_foxtel\general\src" /I "..\..\Xrpc\Xrpcgen\XRPCGEN_xapp\general\src" /I "..\xrpc\foxtel\inc" /I "..\..\..\xrpc\Xrpcgen\XRPCGEN_xapp_foxtel\client\src" /I "..\..\xrpc\Xrpcgen\XRPCGEN_xapp_foxtel\client\src" /I "..\..\xrpc\Xrpcgen\XRPCGEN_xapp\client\src" /I "..\..\Xrpc\Xrpcgen\XRPCGEN_xapp_foxtel\inc" /I "..\..\Xrpc\Xrpcgen\XRPCGEN_xapp\inc" /I "..\..\xremote_msg\inc" /I "..\..\Include" /I "..\..\..\inc" /I "..\..\xrpc\inc" /I "..\..\..\..\include" /I "..\..\xremotemsg\inc" /I "..\..\..\coreporting\opentv\inc" /I "..\..\..\coreporting\opentv\src" /I "..\..\..\..\..\opentv\include" /I "..\xrpc\foxtel\src" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XAPP_PROJECT_PVOD" /D "XAPP_PROJECT_OLD_XTV6" /FR /FD /GZ "..\..\..\Xrpc\Xrpcgen\XRPCGEN_xapp_foxtel\general\src" /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\..\..\xpsched\inc" /I "..\..\..\pscser\inc" /I "..\..\..\xpvr\inc" /I "..\..\Xrpc\Xrpcgen\XRPCGEN_xapp_foxtel\general\src" /I "..\..\Xrpc\Xrpcgen\XRPCGEN_xapp\general\src" /I "..\xrpc\foxtel\inc" /I "..\..\..\xrpc\Xrpcgen\XRPCGEN_xapp_foxtel\client\src" /I "..\..\xrpc\Xrpcgen\XRPCGEN_xapp_foxtel\client\src" /I "..\..\xrpc\Xrpcgen\XRPCGEN_xapp\client\src" /I "..\..\Xrpc\Xrpcgen\XRPCGEN_xapp_foxtel\inc" /I "..\..\Xrpc\Xrpcgen\XRPCGEN_xapp\inc" /I "..\..\xremote_msg\inc" /I "..\..\Include" /I "..\..\..\inc" /I "..\..\xrpc\inc" /I "..\..\..\..\include" /I "..\..\xremotemsg\inc" /I "..\..\..\coreporting\opentv\inc" /I "..\..\..\coreporting\opentv\src" /I "..\..\..\..\..\opentv\include" /I "..\xrpc\foxtel\src" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XAPP_PROJECT_PVOD" /D "XREMOTEMSG_LEGACY" /D "XAPP_PROJECT_XTV6" /D "FOXTEL_XLOC_PARSER" /FR /FD /GZ "..\..\..\Xrpc\Xrpcgen\XRPCGEN_xapp_foxtel\general\src" /c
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

# Name "xrpc - Win32 PVOD"
# Name "xrpc - Win32 PVOD FOXTEL"
# Name "xrpc - Win32 XTV6"
# Name "xrpc - Win32 XTV6 FOXTEL"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=..\xrpc\src\xloc_parser_stubs.c
# End Source File
# Begin Source File

SOURCE=..\xrpc\src\XRPC_Files.c
# End Source File
# End Group
# End Target
# End Project
