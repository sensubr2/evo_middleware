# Microsoft Developer Studio Project File - Name="Engine" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Dynamic-Link Library" 0x0102

CFG=Engine - Win32 DebugDSS
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "Engine.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "Engine.mak" CFG="Engine - Win32 DebugDSS"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "Engine - Win32 DebugDSS" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE "Engine - Win32 DebugDVB" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE "Engine - Win32 DebugA3" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE "Engine - Win32 DebugDSS5528" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""$/XTV/XTVHarmonizer/UserInterface/Engine.dll", GEUAAAAA"
# PROP Scc_LocalPath "."
CPP=cl.exe
MTL=midl.exe
RSC=rc.exe

!IF  "$(CFG)" == "Engine - Win32 DebugDSS"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "DebugDVB"
# PROP BASE Intermediate_Dir "DebugDVB"
# PROP BASE Ignore_Export_Lib 0
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug/DSS"
# PROP Intermediate_Dir "Debug/DSS"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /I ".\raspchip\.." /I ".\raspchip" /I ".\inc" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "COMMUNICATION_EXPORTS" /D "AsDll" /FR /Yu"stdafx.h" /FD /GZ /GZ /c
# SUBTRACT BASE CPP /X
# ADD CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /I ".\Inc" /I "RaspChip\inc" /I "..\..\Version" /I ".\XExplorerFS\inc" /D "DBG_VIA_PRINTF" /D "DSS_PLATFORM" /D "SOCKET_GLUE_CLIENT" /D "XTVSER_FEATURE_XADS" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "COMMUNICATION_EXPORTS" /D "AsDll" /FR /Yu"stdafx.h" /FD /GZ /GZ /c
# SUBTRACT CPP /X
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32 /win32
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 ws2_32.lib Dbnlmsgs.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib HighSpeed\HiSpeed.lib DESDLL.lib ws2_32.lib Dbnlmsgs.lib comdlg32.lib odbccp32.lib HighSpeed\HiSpeed.lib DESDLL.lib /nologo /dll /debug /machine:I386 /nodefaultlib:"libcd" /out:"DebugDSS/communicationDSS.dll" /pdbtype:sept
# SUBTRACT BASE LINK32 /nodefaultlib
# ADD LINK32 ws2_32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib ../external_Libs/HiSpeed.lib ../external_Libs/Dbnlmsgs.lib /nologo /dll /debug /machine:I386 /nodefaultlib:"MSVCRTD" /nodefaultlib:"libcd" /out:"Debug/EngineDSS.dll" /pdbtype:sept
# SUBTRACT LINK32 /pdb:none
# Begin Special Build Tool
TargetDir=.\Debug
TargetPath=.\Debug\EngineDSS.dll
SOURCE="$(InputPath)"
PostBuild_Desc=copy to gui
PostBuild_Cmds=copy $(TargetPath) ..\Gui\Debug /y	copy $(TargetDir)\*.dll ..\Gui\Debug /y
# End Special Build Tool

!ELSEIF  "$(CFG)" == "Engine - Win32 DebugDVB"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Engine___Win32_DebugDVB"
# PROP BASE Intermediate_Dir "Engine___Win32_DebugDVB"
# PROP BASE Ignore_Export_Lib 0
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "../Gui/Debug"
# PROP Intermediate_Dir "../Gui/Debug"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /I ".\Inc" /I "RaspChip\inc" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "COMMUNICATION_EXPORTS" /D "AsDll" /D "DBG_VIA_PRINTF" /D "DSS_PLATFORM" /FR /Yu"stdafx.h" /FD /GZ /GZ /c
# SUBTRACT BASE CPP /X
# ADD CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /I ".\Inc" /I "RaspChip\inc" /I "..\..\Version" /I ".\XExplorerFS\inc" /D "DBG_VIA_XTV_HARM_TRACE" /D "DVB_PLATFORM" /D "SOCKET_GLUE_CLIENT" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "COMMUNICATION_EXPORTS" /D "AsDll" /FR /Yu"stdafx.h" /FD /GZ /GZ /c
# SUBTRACT CPP /X
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32 /win32
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 ws2_32.lib Dbnlmsgs.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib HighSpeed\HiSpeed.lib Des\Debug\DESDLL.lib ws2_32.lib Dbnlmsgs.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib HighSpeed\HiSpeed.lib Des\Debug\DESDLL.lib /nologo /dll /debug /machine:I386 /nodefaultlib:"libcd" /out:"..\Libs\EngineDSS.dll" /pdbtype:sept
# SUBTRACT BASE LINK32 /nodefaultlib
# ADD LINK32 ws2_32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib ../external_Libs/HiSpeed.lib ../external_Libs/Dbnlmsgs.lib /nologo /dll /debug /machine:I386 /nodefaultlib:"libcd" /out:"../Gui/EngineDVB.dll" /pdbtype:sept
# SUBTRACT LINK32 /pdb:none

!ELSEIF  "$(CFG)" == "Engine - Win32 DebugA3"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Engine___Win32_DebugA3"
# PROP BASE Intermediate_Dir "Engine___Win32_DebugA3"
# PROP BASE Ignore_Export_Lib 0
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug/A3"
# PROP Intermediate_Dir "Debug/A3"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /I ".\Inc" /I "RaspChip\inc" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "COMMUNICATION_EXPORTS" /D "AsDll" /D "DBG_VIA_PRINTF" /D "DSS_PLATFORM" /FR /Yu"stdafx.h" /FD /GZ /GZ /c
# SUBTRACT BASE CPP /X
# ADD CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /I ".\Inc" /I "RaspChip\inc" /I "..\..\Version" /I ".\XExplorerFS\inc" /D "DBG_VIA_PRINTF" /D "A3_PLATFORM" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "COMMUNICATION_EXPORTS" /D "AsDll" /D "SOCKET_GLUE_CLIENT" /FR"Debug/" /Yu"stdafx.h" /FD /GZ /GZ /c
# SUBTRACT CPP /X
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32 /win32
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 ws2_32.lib Dbnlmsgs.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib HighSpeed\HiSpeed.lib Des\Debug\DESDLL.lib ws2_32.lib Dbnlmsgs.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib HighSpeed\HiSpeed.lib Des\Debug\DESDLL.lib /nologo /dll /debug /machine:I386 /nodefaultlib:"libcd" /out:"..\Libs\EngineDSS.dll" /pdbtype:sept
# SUBTRACT BASE LINK32 /nodefaultlib
# ADD LINK32 ws2_32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib ../external_Libs/HiSpeed.lib ../external_Libs/Dbnlmsgs.lib ./XExplorerFS/Debug/DebugA3/XExplorerFS.lib /nologo /dll /debug /machine:I386 /nodefaultlib:"libcd" /out:"Debug/EngineA3.dll" /pdbtype:sept
# SUBTRACT LINK32 /pdb:none
# Begin Special Build Tool
TargetDir=.\Debug
TargetPath=.\Debug\EngineA3.dll
SOURCE="$(InputPath)"
PostBuild_Desc=copy to gui
PostBuild_Cmds=copy $(TargetPath) ..\Gui\Debug /y	copy $(TargetDir)\*.dll ..\Gui\Debug /y
# End Special Build Tool

!ELSEIF  "$(CFG)" == "Engine - Win32 DebugDSS5528"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Engine___Win32_DebugDSS5528"
# PROP BASE Intermediate_Dir "Engine___Win32_DebugDSS5528"
# PROP BASE Ignore_Export_Lib 0
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug/DSS5528"
# PROP Intermediate_Dir "Debug/DSS5528"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /I ".\Inc" /I "RaspChip\inc" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "COMMUNICATION_EXPORTS" /D "AsDll" /D "DBG_VIA_PRINTF" /FR /Yu"stdafx.h" /FD /GZ /GZ /c
# SUBTRACT BASE CPP /X
# ADD CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /I ".\Inc" /I "RaspChip\inc" /I "..\..\Version" /I ".\XExplorerFS\inc" /D "DBG_VIA_PRINTF" /D "DSS_PLATFORM" /D "ST5528" /D "SOCKET_GLUE_CLIENT" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "COMMUNICATION_EXPORTS" /D "AsDll" /FR /Yu"stdafx.h" /FD /GZ /GZ /c
# SUBTRACT CPP /X
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32 /win32
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 ws2_32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib Libs\HiSpeed.lib Libs\Dbnlmsgs.lib Libs\HiSpeed.lib /nologo /dll /debug /machine:I386 /nodefaultlib:"libcd" /pdbtype:sept
# SUBTRACT BASE LINK32 /nodefaultlib
# ADD LINK32 ws2_32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib ../external_Libs/HiSpeed.lib ../external_Libs/Dbnlmsgs.lib /nologo /dll /debug /machine:I386 /nodefaultlib:"libcd" /out:"../Gui/Debug/EngineDSS5528.dll" /pdbtype:sept
# SUBTRACT LINK32 /pdb:none

!ENDIF 

# Begin Target

# Name "Engine - Win32 DebugDSS"
# Name "Engine - Win32 DebugDVB"
# Name "Engine - Win32 DebugA3"
# Name "Engine - Win32 DebugDSS5528"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\src\compare.cpp
# End Source File
# Begin Source File

SOURCE=.\src\DataTransferSocketThread.cpp
# End Source File
# Begin Source File

SOURCE=.\SRC\Engine.cpp
# End Source File
# Begin Source File

SOURCE=.\src\FileTransferEngine.cpp
# SUBTRACT CPP /YX /Yc /Yu
# End Source File
# Begin Source File

SOURCE=.\src\fsmessageparser.cpp
# End Source File
# Begin Source File

SOURCE=.\src\HDlow_test.cpp
# End Source File
# Begin Source File

SOURCE=.\src\Ird2pc.cpp
# End Source File
# Begin Source File

SOURCE=.\src\messageparser.cpp
# End Source File
# Begin Source File

SOURCE=.\src\messagequeue.cpp
# End Source File
# Begin Source File

SOURCE=.\src\Pc2ird.cpp
# End Source File
# Begin Source File

SOURCE=.\src\PCcom.cpp
# End Source File
# Begin Source File

SOURCE=.\src\PCcomGlue.cpp
# End Source File
# Begin Source File

SOURCE=.\src\PlayRecordParser.cpp
# End Source File
# Begin Source File

SOURCE=.\src\Portwin.cpp
# End Source File
# Begin Source File

SOURCE=.\src\PRAmessageparcer.cpp
# End Source File
# Begin Source File

SOURCE=.\src\PushCompareParser.cpp
# End Source File
# Begin Source File

SOURCE=.\src\RASPmessageparser.cpp
# End Source File
# Begin Source File

SOURCE=.\RaspChip\Src\RASPstubs.cpp
# End Source File
# Begin Source File

SOURCE=.\src\ScriptManager.cpp
# End Source File
# Begin Source File

SOURCE=.\src\StdAfx.cpp
# ADD BASE CPP /Yc"stdafx.h"
# ADD CPP /Yc"stdafx.h"
# End Source File
# Begin Source File

SOURCE=.\src\XAnalyzerManager.cpp
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=.\inc\compare.h
# End Source File
# Begin Source File

SOURCE=.\inc\DBNLmsgs.h
# End Source File
# Begin Source File

SOURCE=.\inc\engine.h
# End Source File
# Begin Source File

SOURCE=.\inc\FileTransfer.h
# End Source File
# Begin Source File

SOURCE=.\inc\FileTransferEngine.h
# End Source File
# Begin Source File

SOURCE=.\inc\HDlow_test.h
# End Source File
# Begin Source File

SOURCE=.\inc\Interface.h
# End Source File
# Begin Source File

SOURCE=.\inc\IRD2PC.H
# End Source File
# Begin Source File

SOURCE=.\inc\messageparser.h
# End Source File
# Begin Source File

SOURCE=.\inc\messagequeue.h
# End Source File
# Begin Source File

SOURCE=.\inc\PC2IRD.H
# End Source File
# Begin Source File

SOURCE=.\inc\PCcom.h
# End Source File
# Begin Source File

SOURCE=.\inc\PCcomglue.h
# End Source File
# Begin Source File

SOURCE=.\inc\PCDESTest.h
# End Source File
# Begin Source File

SOURCE=.\inc\PCfileconfig.h
# End Source File
# Begin Source File

SOURCE=.\inc\PlayRecord.h
# End Source File
# Begin Source File

SOURCE=.\inc\Porting.h
# End Source File
# Begin Source File

SOURCE=.\inc\Portwin.h
# End Source File
# Begin Source File

SOURCE=.\inc\PRAmessageparser.h
# End Source File
# Begin Source File

SOURCE=.\RaspChip\Rasp_hil.h
# End Source File
# Begin Source File

SOURCE=.\RaspChip\raspChip.h
# End Source File
# Begin Source File

SOURCE=.\RaspChip\Raspldi.h
# End Source File
# Begin Source File

SOURCE=.\RaspChip\raspLow.h
# End Source File
# Begin Source File

SOURCE=.\inc\RASPmessageparser.h
# End Source File
# Begin Source File

SOURCE=.\inc\Sock.h
# End Source File
# Begin Source File

SOURCE=.\inc\StdAfx.h
# End Source File
# Begin Source File

SOURCE=.\RaspChip\Translator_to_high.h
# End Source File
# Begin Source File

SOURCE=.\inc\XTVFSAPI.h
# End Source File
# Begin Source File

SOURCE=.\inc\XtvTypes.h
# End Source File
# End Group
# Begin Group "Resource Files"

# PROP Default_Filter "ico;cur;bmp;dlg;rc2;rct;bin;rgs;gif;jpg;jpeg;jpe"
# Begin Source File

SOURCE=.\Engine.rc
# End Source File
# End Group
# Begin Source File

SOURCE=.\ReadMe.txt
# End Source File
# End Target
# End Project
