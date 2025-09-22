# Microsoft Developer Studio Project File - Name="RaspChip" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=RaspChip - Win32 DebugDSS
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "RaspChip.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "RaspChip.mak" CFG="RaspChip - Win32 DebugDSS"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "RaspChip - Win32 DebugDSS" (based on "Win32 (x86) Static Library")
!MESSAGE "RaspChip - Win32 DebugDVB" (based on "Win32 (x86) Static Library")
!MESSAGE "RaspChip - Win32 DebugA3" (based on "Win32 (x86) Static Library")
!MESSAGE "RaspChip - Win32 DebugDSS5528" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""$/XTV/XTVHarmonizer/UserInterface/Communication.dll/RaspChip", TCHCAAAA"
# PROP Scc_LocalPath "..\raspdsschip"
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "RaspChip - Win32 DebugDSS"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "DebugDSS"
# PROP BASE Intermediate_Dir "DebugDSS"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug/DSS"
# PROP Intermediate_Dir "Debug/DSS"
# PROP Target_Dir ""
# ADD CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /I "..\Inc" /I ".\Inc" /I "..\inc" /D "DSS_PLATFORM" /D "RASP_BUILD_DSS" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "DBG_VIA_PRINTF" /D "RASPTEST_LIB" /FR /YX /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo /out:"RaspChip.lib"
# ADD LIB32 /nologo /out:"Debug/RaspChipDSS.lib"

!ELSEIF  "$(CFG)" == "RaspChip - Win32 DebugDVB"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "DebugDVB"
# PROP BASE Intermediate_Dir "DebugDVB"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug/DVB"
# PROP Intermediate_Dir "Debug/DVB"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /I ".\Inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /FR /YX /FD /GZ /c
# ADD CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /I "..\inc" /I ".\Inc" /D "DVB_PLATFORM" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "DBG_VIA_XTV_HARM_TRACE" /FR /YX /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo /out:"RaspChip.lib"
# ADD LIB32 /nologo /out:"Debug/RaspChipDVB.lib"

!ELSEIF  "$(CFG)" == "RaspChip - Win32 DebugA3"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "RaspChip___Win32_DebugA3"
# PROP BASE Intermediate_Dir "RaspChip___Win32_DebugA3"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug/A3"
# PROP Intermediate_Dir "Debug/A3"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /I ".\Inc" /I "..\inc" /D "DVB_PLATFORM" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "DBG_VIA_PRINTF" /FR /YX /FD /GZ /c
# ADD CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /I "..\inc" /I ".\Inc" /D "A3_PLATFORM" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "DBG_VIA_PRINTF" /D "RASPTEST_LIB" /FR /YX /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo /out:"Debug/RaspChipA3.lib"

!ELSEIF  "$(CFG)" == "RaspChip - Win32 DebugDSS5528"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "RaspChip___Win32_DebugDSS5528"
# PROP BASE Intermediate_Dir "RaspChip___Win32_DebugDSS5528"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug/DSS5528"
# PROP Intermediate_Dir "Debug/DSS5528"
# PROP Target_Dir ""
# ADD CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /I "..\inc" /I ".\Inc" /D "DSS_PLATFORM" /D "ST5528" /D "RASP_BUILD_DSS" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "DBG_VIA_PRINTF" /D "RASPTEST_LIB" /FR /YX /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo /out:"Debug/RaspChipDSS5528.lib"

!ENDIF 

# Begin Target

# Name "RaspChip - Win32 DebugDSS"
# Name "RaspChip - Win32 DebugDVB"
# Name "RaspChip - Win32 DebugA3"
# Name "RaspChip - Win32 DebugDSS5528"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\src\caStub.c
# End Source File
# Begin Source File

SOURCE=.\src\DESTest.c
# End Source File
# Begin Source File

SOURCE=.\src\devmgr.c
# End Source File
# Begin Source File

SOURCE=.\src\InterfaceToIRD.cpp
# End Source File
# Begin Source File

SOURCE=.\src\PC_HarmUtil.c
# End Source File
# Begin Source File

SOURCE=.\src\PC_RaspXtvFsHook.c
# End Source File
# Begin Source File

SOURCE=.\src\PC_XHDebug.c
# End Source File
# Begin Source File

SOURCE=.\src\Portwin.c
# End Source File
# Begin Source File

SOURCE=.\src\printf10.c
# End Source File
# Begin Source File

SOURCE=.\src\Rasp_hil.c
# End Source File
# Begin Source File

SOURCE=.\src\RASPChip.c
# End Source File
# Begin Source File

SOURCE=.\src\RASPstubs.cpp
# End Source File
# Begin Source File

SOURCE=.\src\RASPUtil.c
# End Source File
# Begin Source File

SOURCE=.\src\Record.c
# End Source File
# Begin Source File

SOURCE=.\src\XHVerifier.c
# End Source File
# Begin Source File

SOURCE=.\src\XPortwin.c
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=.\Inc\CA_META.H
# End Source File
# Begin Source File

SOURCE=.\Inc\Ca_Psc.h
# End Source File
# Begin Source File

SOURCE=.\Inc\cahdiver.h
# End Source File
# Begin Source File

SOURCE=.\Inc\DESTest.h
# End Source File
# Begin Source File

SOURCE=.\Inc\DevMgr.h
# End Source File
# Begin Source File

SOURCE=.\Inc\Harmonizer.h
# End Source File
# Begin Source File

SOURCE=.\Inc\HarmUtil.h
# End Source File
# Begin Source File

SOURCE=.\inc\InterfaceToIRD.h
# End Source File
# Begin Source File

SOURCE=.\Inc\n3t008.h
# End Source File
# Begin Source File

SOURCE=.\inc\NDSComGlue.h
# End Source File
# Begin Source File

SOURCE=.\Inc\NdsTypes.h
# End Source File
# Begin Source File

SOURCE=.\Inc\PC_RaspXtvFsHook.h
# End Source File
# Begin Source File

SOURCE=.\Inc\Porting.h
# End Source File
# Begin Source File

SOURCE=.\Inc\Portwin.h
# End Source File
# Begin Source File

SOURCE=.\Inc\Priorities.h
# End Source File
# Begin Source File

SOURCE=.\Inc\Rasp.h
# End Source File
# Begin Source File

SOURCE=.\Inc\Rasp_hil.h
# End Source File
# Begin Source File

SOURCE=.\Inc\RASPChip.h
# End Source File
# Begin Source File

SOURCE=.\Inc\Raspldi.h
# End Source File
# Begin Source File

SOURCE=.\Inc\RaspSimulatorMain.h
# End Source File
# Begin Source File

SOURCE=.\Inc\RaspTest.h
# End Source File
# Begin Source File

SOURCE=.\inc\RASPUtil.h
# End Source File
# Begin Source File

SOURCE=.\Inc\record.h
# End Source File
# Begin Source File

SOURCE=.\inc\RecTestApp.h
# End Source File
# Begin Source File

SOURCE=.\Inc\res_def.h
# End Source File
# Begin Source File

SOURCE=.\inc\Translator_to_high.h
# End Source File
# Begin Source File

SOURCE=.\Inc\XCom.h
# End Source File
# Begin Source File

SOURCE=.\inc\XComRcv.h
# End Source File
# Begin Source File

SOURCE=.\inc\XComSend.h
# End Source File
# Begin Source File

SOURCE=.\Inc\XHDebug.h
# End Source File
# Begin Source File

SOURCE=.\Inc\XHVerifier.h
# End Source File
# Begin Source File

SOURCE=.\Inc\xporting.h
# End Source File
# Begin Source File

SOURCE=.\Inc\Xtt367.h
# End Source File
# Begin Source File

SOURCE=.\Inc\XtvLiteH.h
# End Source File
# End Group
# End Target
# End Project
