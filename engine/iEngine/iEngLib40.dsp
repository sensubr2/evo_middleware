# Microsoft Developer Studio Project File - Name="iEngLib40" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=iEngLib40 - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "iEngLib40.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "iEngLib40.mak" CFG="iEngLib40 - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "iEngLib40 - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE "iEngLib40 - Win32 Debug" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName "iEngLib40"
# PROP Scc_LocalPath "."
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "iEngLib40 - Win32 Release"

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
# ADD CPP /nologo /MT /W3 /GX /O2 /I "..\..\ti_nds_libs_vob\verifier_api_comp" /I "..\..\MHC_CORE_4_0\CORE_4_0\system\code" /I "..\..\MHC_CORE_4_0\CORE_4_0\include" /I "..\..\MHC_CORE_4_0\API_4_0\inc" /I "..\..\MHC_HDI4\INC" /I "..\MHDK\kernel2\inc" /I "..\..\MHC_CORE_4_0\system\code" /I "..\..\MHC_CORE_4_0\ofs\code" /I "include" /I "..\..\MHC_CORE_4_0\gfx\code" /I "..\..\MHC_CASM\CASM\Inc" /I "..\graphics\zlib\include" /I "..\graphics\libpng\include" /I "..\interactiveheaders" /I "..\..\XTV_Tools_VOB\XTVser_inc_Comp\mor" /I "..\..\XTV_Tools_VOB\nds_include\mor" /D "NDEBUG" /D API=40 /D "WIN32" /D "_WINDOWS" /D "XTV_SUPPORTED" /D HDI=40 /D "xxxIVG_SSF_STUBS" /D "TRECK_USED" /D "USE_APPLICATION_SIGNING" /D "APP_SIGNING_ENABLE" /D "ASYNC_SOCK_FEATURE" /D "FEATURE_APPLICATION_SIGNING" /FD /c
# ADD BASE RSC /l 0x809
# ADD RSC /l 0x809
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo /out:".\x86\ienglib.lib"

!ELSEIF  "$(CFG)" == "iEngLib40 - Win32 Debug"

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
# ADD CPP /nologo /MTd /W3 /GX /Z7 /Od /I "..\..\..\ti_nds_libs_vob\verifier_api_comp" /I "..\..\MHC_CORE_4_0\CORE_4_0\system\code" /I "..\..\MHC_CORE_4_0\CORE_4_0\include" /I "..\..\MHC_CORE_4_0\API_4_0\inc" /I "..\..\MHC_HDI4\INC" /I "..\MHDK\kernel2\inc" /I "..\..\MHC_CORE_4_0\system\code" /I "..\..\MHC_CORE_4_0\ofs\code" /I "include" /I "..\..\MHC_CORE_4_0\gfx\code" /I "..\..\MHC_CASM\CASM\Inc" /I "..\graphics\zlib\include" /I "..\graphics\libpng\include" /I "..\interactiveheaders" /I "..\..\ti_nds_libs_vob\verifier_api_comp" /I "..\..\XTV_Tools_VOB\XTVser_inc_Comp\mor" /I "..\..\XTV_Tools_VOB\nds_include\mor" /D "_LIB" /D "_DEBUG" /D API=40 /D "WIN32" /D "_WINDOWS" /D "XTV_SUPPORTED" /D HDI=40 /D "xxxIVG_SSF_STUBS" /D "TRECK_USED" /D "USE_APPLICATION_SIGNING" /D "APP_SIGNING_ENABLE" /D "ASYNC_SOCK_FEATURE" /D "FEATURE_APPLICATION_SIGNING" /FR /FD /c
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

# Name "iEngLib40 - Win32 Release"
# Name "iEngLib40 - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "*.c,*.cpp,*.h"
# Begin Source File

SOURCE=.\code\api_ieng.c
# End Source File
# Begin Source File

SOURCE=.\code\appsign.c
# End Source File
# Begin Source File

SOURCE=.\Code\bdom.c
# End Source File
# Begin Source File

SOURCE=.\code\dataobj.c
# End Source File
# Begin Source File

SOURCE=.\code\ieng_tmr.c
# End Source File
# Begin Source File

SOURCE=.\ieng_ver.c
# End Source File
# Begin Source File

SOURCE=.\code\iengine.c
# End Source File
# Begin Source File

SOURCE=.\code\iengtask.c
# End Source File
# Begin Source File

SOURCE=.\code\imalloc.c
# End Source File
# Begin Source File

SOURCE=.\code\ivg.c
# End Source File
# Begin Source File

SOURCE=.\code\soc_impl.c
# End Source File
# Begin Source File

SOURCE=.\code\vod_int.c
# End Source File
# Begin Source File

SOURCE=.\code\vod_stub.c
# End Source File
# Begin Source File

SOURCE=.\code\x509.c
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "*.h"
# Begin Source File

SOURCE=.\include\bdom.h
# End Source File
# Begin Source File

SOURCE=.\include\dataobj.h
# End Source File
# Begin Source File

SOURCE=.\include\ieng_cfg.h
# End Source File
# Begin Source File

SOURCE=.\include\iengine.h
# End Source File
# Begin Source File

SOURCE=.\include\iengtask.h
# End Source File
# Begin Source File

SOURCE=.\include\imalloc.h
# End Source File
# End Group
# End Target
# End Project
