# Microsoft Developer Studio Project File - Name="Harmonizer" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Application" 0x0101

CFG=Harmonizer - Win32 DebugDSS5528
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "Harmonizer.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "Harmonizer.mak" CFG="Harmonizer - Win32 DebugDSS5528"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "Harmonizer - Win32 DebugDSS" (based on "Win32 (x86) Application")
!MESSAGE "Harmonizer - Win32 DebugDVB" (based on "Win32 (x86) Application")
!MESSAGE "Harmonizer - Win32 DebugDSS5528" (based on "Win32 (x86) Application")
!MESSAGE "Harmonizer - Win32 DebugA3" (based on "Win32 (x86) Application")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
MTL=midl.exe
RSC=rc.exe

!IF  "$(CFG)" == "Harmonizer - Win32 DebugDSS"

# PROP BASE Use_MFC 6
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Harmonizer___Win32_DebugDSS"
# PROP BASE Intermediate_Dir "Harmonizer___Win32_DebugDSS"
# PROP BASE Ignore_Export_Lib 0
# PROP BASE Target_Dir ""
# PROP Use_MFC 5
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug/DSS"
# PROP Intermediate_Dir "Debug/DSS"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MDd /W3 /Gm /GX /ZI /Od /I ".\inc" /I ".\\" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_AFXDLL" /D "_MBCS" /D "DISK2DISK_FILE_TRANSFER" /D "DBG_VIA_PRINTF" /D "GUI_POWER_STATE_SUPPORT" /D "DSS_PLATFORM" /FD /GZ /c
# SUBTRACT BASE CPP /YX /Yc /Yu
# ADD CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /I ".\inc" /I ".\\" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "DISK2DISK_FILE_TRANSFER" /D "DBG_VIA_PRINTF" /D "GUI_POWER_STATE_SUPPORT" /D "DSS_PLATFORM" /D "XTVSER_FEATURE_XADS" /D "SOCKET_GLUE_CLIENT" /FR /FD /GZ /c
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x409 /d "_DEBUG" /d "_AFXDLL"
# ADD RSC /l 0x409 /d "_DEBUG" /d "DSS_PLATFORM"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 cppdll\XtvfsPcLib.lib cppdll\communication.lib /nologo /subsystem:windows /debug /machine:I386 /nodefaultlib:"libcd" /pdbtype:sept
# SUBTRACT BASE LINK32 /nodefaultlib
# ADD LINK32 ../engine/XExplorerFS/Debug/DebugDSS/XExplorerFS.lib ../Engine/xtvfs/Debug/XtvfsPcLibDSS.lib ../Engine/Debug/DSS/EngineDSS.lib /nologo /subsystem:windows /debug /machine:I386 /nodefaultlib:"libcd" /out:"Debug/XAppLowDSS.exe" /pdbtype:sept
# SUBTRACT LINK32 /nodefaultlib

!ELSEIF  "$(CFG)" == "Harmonizer - Win32 DebugDVB"

# PROP BASE Use_MFC 6
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Harmonizer___Win32_DebugDVB"
# PROP BASE Intermediate_Dir "Harmonizer___Win32_DebugDVB"
# PROP BASE Ignore_Export_Lib 0
# PROP BASE Target_Dir ""
# PROP Use_MFC 5
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug/DVB"
# PROP Intermediate_Dir "Debug/DVB"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MDd /W3 /Gm /GX /ZI /Od /I ".\inc" /I ".\\" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_AFXDLL" /D "_MBCS" /D "DISK2DISK_FILE_TRANSFER" /D "DBG_VIA_PRINTF" /D "GUI_POWER_STATE_SUPPORT" /FD /GZ /c
# SUBTRACT BASE CPP /YX /Yc /Yu
# ADD CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /I ".\inc" /I ".\\" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "DISK2DISK_FILE_TRANSFER" /D "DBG_VIA_PRINTF" /D "GUI_POWER_STATE_SUPPORT" /D "XTVSER_FEATURE_XADS" /D "DVB_PLATFORM" /D "GUI_CUT_DIVIDE_TAB" /FR /FD /GZ /c
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x409 /d "_DEBUG" /d "_AFXDLL"
# ADD RSC /l 0x409 /d "_DEBUG" /d "DVB_PLATFORM"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 cppdll\XtvfsPcLib.lib cppdll\communication.lib /nologo /subsystem:windows /debug /machine:I386 /nodefaultlib:"libcd" /pdbtype:sept
# SUBTRACT BASE LINK32 /nodefaultlib
# ADD LINK32 ../engine/XExplorerFS/Debug/DebugDVB/XExplorerFS.lib ../Engine/xtvfs/Debug/XtvfsPcLibDVB.lib Debug/EngineDVB.lib /nologo /subsystem:windows /debug /machine:I386 /nodefaultlib:"libcd" /nodefaultlib:"msvcrtd" /out:"Debug/XAppLowDVB.exe" /pdbtype:sept
# SUBTRACT LINK32 /pdb:none

!ELSEIF  "$(CFG)" == "Harmonizer - Win32 DebugDSS5528"

# PROP BASE Use_MFC 6
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Harmonizer___Win32_DebugDSS5528"
# PROP BASE Intermediate_Dir "Harmonizer___Win32_DebugDSS5528"
# PROP BASE Ignore_Export_Lib 0
# PROP BASE Target_Dir ""
# PROP Use_MFC 5
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug/DSS5528"
# PROP Intermediate_Dir "Debug/DSS5528"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MDd /W3 /Gm /GX /ZI /Od /I ".\inc" /I ".\\" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_AFXDLL" /D "_MBCS" /D "DISK2DISK_FILE_TRANSFER" /D "DBG_VIA_PRINTF" /D "GUI_POWER_STATE_SUPPORT" /D "DSS_PLATFORM" /FD /GZ /c
# SUBTRACT BASE CPP /YX /Yc /Yu
# ADD CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /I ".\inc" /I ".\\" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "DISK2DISK_FILE_TRANSFER" /D "DBG_VIA_PRINTF" /D "GUI_POWER_STATE_SUPPORT" /D "DSS_PLATFORM" /D "ST5528" /D "XTVSER_FEATURE_XADS" /D "SOCKET_GLUE_CLIENT" /FR /FD /GZ /c
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x409 /d "_DEBUG" /d "_AFXDLL"
# ADD RSC /l 0x409 /d "_DEBUG" /d "DSS_PLATFORM" /d "ST5528"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 ..\PCXtvFs\XtvfsPcLibDSS.lib ..\Communication.dll\DebugDSS\communicationDSS.lib /nologo /subsystem:windows /debug /machine:I386 /nodefaultlib:"libcd" /out:"DebugDSS/XTVHarmonizerDSS.exe" /pdbtype:sept
# SUBTRACT BASE LINK32 /nodefaultlib
# ADD LINK32 ../engine/XExplorerFS/Debug/DebugDSS5528/XExplorerFS.lib ../Engine/xtvfs/Debug/XtvfsPcLibDSS5528.lib ../Engine/Debug/DSS5528/EngineDSS5528.lib /nologo /subsystem:windows /debug /machine:I386 /nodefaultlib:"libcd" /out:"Debug/XAppLowDSS5528.exe" /pdbtype:sept
# SUBTRACT LINK32 /nodefaultlib

!ELSEIF  "$(CFG)" == "Harmonizer - Win32 DebugA3"

# PROP BASE Use_MFC 6
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Harmonizer___Win32_DebugA3"
# PROP BASE Intermediate_Dir "Harmonizer___Win32_DebugA3"
# PROP BASE Ignore_Export_Lib 0
# PROP BASE Target_Dir ""
# PROP Use_MFC 5
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug/A3"
# PROP Intermediate_Dir "Debug/A3"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MDd /W3 /Gm /GX /ZI /Od /I ".\inc" /I ".\\" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_AFXDLL" /D "_MBCS" /D "DISK2DISK_FILE_TRANSFER" /D "DBG_VIA_PRINTF" /D "GUI_POWER_STATE_SUPPORT" /FD /GZ /c
# SUBTRACT BASE CPP /YX /Yc /Yu
# ADD CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /I ".\inc" /I ".\\" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "DISK2DISK_FILE_TRANSFER" /D "DBG_VIA_PRINTF" /D "GUI_POWER_STATE_SUPPORT" /D "A3_PLATFORM" /FR /FD /GZ /c
# SUBTRACT CPP /YX /Yc /Yu
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x409 /d "_DEBUG" /d "_AFXDLL"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 ..\PCXtvFs\XtvfsPcLibDVB.lib ..\Communication.dll\DebugDVB\communicationDVB.lib /nologo /subsystem:windows /debug /machine:I386 /nodefaultlib:"libcd" /out:"DebugDVB/XTVHarmonizerDVB.exe" /pdbtype:sept
# SUBTRACT BASE LINK32 /nodefaultlib
# ADD LINK32 ../engine/XExplorerFS/Debug/DebugA3/XExplorerFS.lib ../Engine/xtvfs/Debug/XtvfsPcLibA3.lib ../Engine/Debug/A3/EngineA3.lib /nologo /subsystem:windows /debug /machine:I386 /nodefaultlib:"libcd" /out:"Debug/XTVHarmonizerA3.exe" /pdbtype:sept
# SUBTRACT LINK32 /nodefaultlib

!ENDIF 

# Begin Target

# Name "Harmonizer - Win32 DebugDSS"
# Name "Harmonizer - Win32 DebugDVB"
# Name "Harmonizer - Win32 DebugDSS5528"
# Name "Harmonizer - Win32 DebugA3"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\Src\aessettings.cpp
# ADD CPP /I ".."
# End Source File
# Begin Source File

SOURCE=.\src\AutoATP.cpp
# End Source File
# Begin Source File

SOURCE=.\src\CheckFilePropDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\src\CompareDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\Src\cuttab.cpp
# ADD CPP /I ".."
# End Source File
# Begin Source File

SOURCE=.\Src\enteredit.cpp
# ADD CPP /I ".."
# End Source File
# Begin Source File

SOURCE=.\src\ExREditCtrl.cpp
# End Source File
# Begin Source File

SOURCE=.\src\FileSystemDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\src\FileTransfer.cpp
# End Source File
# Begin Source File

SOURCE=.\Src\fsautostatus.cpp
# ADD CPP /I ".."
# End Source File
# Begin Source File

SOURCE=.\src\FSLowDialog.cpp
# End Source File
# Begin Source File

SOURCE=.\SRC\fsmessageparser64.c
# End Source File
# Begin Source File

SOURCE=.\SRC\FSTests64.c
# End Source File
# Begin Source File

SOURCE=.\Src\GeneralTabStreamInfo.cpp
# End Source File
# Begin Source File

SOURCE=.\src\Harmonizer.cpp
# End Source File
# Begin Source File

SOURCE=.\Harmonizer.rc
# End Source File
# Begin Source File

SOURCE=.\src\HarmonizerDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\Src\HarmRegistry.cpp
# End Source File
# Begin Source File

SOURCE=.\Src\HexComboBox.cpp
# ADD CPP /I ".."
# End Source File
# Begin Source File

SOURCE=.\Src\KeepPaneInfo.cpp
# End Source File
# Begin Source File

SOURCE=.\src\PIDRichEditCtrl.cpp
# End Source File
# Begin Source File

SOURCE=.\SRC\PlayTab.cpp
# ADD BASE CPP /I ".."
# ADD CPP /I ".."
# End Source File
# Begin Source File

SOURCE=.\Src\PRATabDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\Src\RaspAutoTabDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\SRC\RaspTab.cpp
# ADD BASE CPP /I ".."
# ADD CPP /I ".."
# End Source File
# Begin Source File

SOURCE=.\SRC\RecordTab.cpp
# ADD BASE CPP /I ".."
# ADD CPP /I ".."
# End Source File
# Begin Source File

SOURCE=.\Src\RegKey.cpp
# End Source File
# Begin Source File

SOURCE=.\src\ScriptDialog.cpp
# End Source File
# Begin Source File

SOURCE=.\src\SettingsDialog.cpp
# End Source File
# Begin Source File

SOURCE=.\src\SplashingDialog.cpp
# End Source File
# Begin Source File

SOURCE=.\src\StdAfx.cpp
# ADD BASE CPP /Yc"stdafx.h"
# ADD CPP /Yc"stdafx.h"
# End Source File
# Begin Source File

SOURCE=.\Src\xconsettings.cpp
# ADD CPP /I ".."
# End Source File
# Begin Source File

SOURCE=.\SRC\XtvOnPCFix.c
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=.\Inc\aessettings.h
# End Source File
# Begin Source File

SOURCE=.\inc\AutoATP.h
# End Source File
# Begin Source File

SOURCE=.\inc\CheckFilePropDlg.h
# End Source File
# Begin Source File

SOURCE=.\INC\Com.h
# End Source File
# Begin Source File

SOURCE=.\inc\CompareDlg.h
# End Source File
# Begin Source File

SOURCE=.\Inc\cuttab.h
# End Source File
# Begin Source File

SOURCE=.\INC\DesConfigDlg.h
# End Source File
# Begin Source File

SOURCE=.\Inc\enteredit.h
# End Source File
# Begin Source File

SOURCE=.\inc\ExREditCtrl.h
# End Source File
# Begin Source File

SOURCE=.\inc\FileSystemDlg.h
# End Source File
# Begin Source File

SOURCE=.\inc\FileTransfer.h
# End Source File
# Begin Source File

SOURCE=.\Inc\fsautostatus.h
# End Source File
# Begin Source File

SOURCE=.\Inc\fsautotests.h
# End Source File
# Begin Source File

SOURCE=.\inc\FSLowDialog.h
# End Source File
# Begin Source File

SOURCE=.\INC\FSTests.h
# End Source File
# Begin Source File

SOURCE=.\INC\FSTestsPCWrapper.h
# End Source File
# Begin Source File

SOURCE=.\Inc\GeneralTabStreamInfo.h
# End Source File
# Begin Source File

SOURCE=.\inc\Harmonizer.h
# End Source File
# Begin Source File

SOURCE=.\inc\HarmonizerDlg.h
# End Source File
# Begin Source File

SOURCE=.\Inc\HarmRegistry.h
# End Source File
# Begin Source File

SOURCE=.\INC\Hdefines.h
# End Source File
# Begin Source File

SOURCE=.\INC\HDlow_test.h
# End Source File
# Begin Source File

SOURCE=.\Inc\HexComboBox.h
# End Source File
# Begin Source File

SOURCE=.\Inc\KeepPaneInfo.h
# End Source File
# Begin Source File

SOURCE=.\inc\PIDRichEditCtrl.h
# End Source File
# Begin Source File

SOURCE=.\INC\PlayTab.h
# End Source File
# Begin Source File

SOURCE=.\INC\Porting.h
# End Source File
# Begin Source File

SOURCE=.\Inc\PRATabDlg.h
# End Source File
# Begin Source File

SOURCE=.\INC\Priorities.h
# End Source File
# Begin Source File

SOURCE=.\Inc\RaspAutoTabDlg.h
# End Source File
# Begin Source File

SOURCE=.\INC\Raspldi.h
# End Source File
# Begin Source File

SOURCE=.\INC\RaspTab.h
# End Source File
# Begin Source File

SOURCE=.\INC\RecordTab.h
# End Source File
# Begin Source File

SOURCE=.\Inc\RegKey.h
# End Source File
# Begin Source File

SOURCE=.\Resource.h
# End Source File
# Begin Source File

SOURCE=.\inc\ScriptDialog.h
# End Source File
# Begin Source File

SOURCE=.\inc\SettingsDialog.h
# End Source File
# Begin Source File

SOURCE=.\inc\SplashingDialog.h
# End Source File
# Begin Source File

SOURCE=.\inc\StdAfx.h
# End Source File
# Begin Source File

SOURCE=.\INC\Transfer.h
# End Source File
# Begin Source File

SOURCE=.\Inc\xconsettings.h
# End Source File
# Begin Source File

SOURCE=.\Inc\XExpSerialCom.h
# End Source File
# Begin Source File

SOURCE=.\INC\XTVFSAPI.h
# End Source File
# Begin Source File

SOURCE=.\INC\XtvHD.h
# End Source File
# Begin Source File

SOURCE=.\INC\XtvOnPCFix.h
# End Source File
# Begin Source File

SOURCE=.\INC\XtvTypes.h
# End Source File
# End Group
# Begin Group "Resource Files"

# PROP Default_Filter "ico;cur;bmp;dlg;rc2;rct;bin;rgs;gif;jpg;jpeg;jpe"
# Begin Source File

SOURCE=D:\a.ico
# End Source File
# Begin Source File

SOURCE=.\res\Arw01rt.ico
# End Source File
# Begin Source File

SOURCE=.\res\bitmap1.bmp
# End Source File
# Begin Source File

SOURCE=.\Res\bmp00001.bmp
# End Source File
# Begin Source File

SOURCE=.\res\Clsdfold.ico
# End Source File
# Begin Source File

SOURCE=.\res\Dragcopy.cur
# End Source File
# Begin Source File

SOURCE=.\res\Drive.ico
# End Source File
# Begin Source File

SOURCE=.\res\HarmFfIcon.ico
# End Source File
# Begin Source File

SOURCE=.\res\Harmonizer.ico
# End Source File
# Begin Source File

SOURCE=.\res\Harmonizer.rc2
# End Source File
# Begin Source File

SOURCE=.\HarmonizerSplash256.bmp
# End Source File
# Begin Source File

SOURCE=.\res\HarmPauseIcon.ico
# End Source File
# Begin Source File

SOURCE=.\res\HarmPlayIcon.ico
# End Source File
# Begin Source File

SOURCE=.\res\HarmRecIcon.ico
# End Source File
# Begin Source File

SOURCE=.\res\HarmRewIcon.ico
# End Source File
# Begin Source File

SOURCE=.\res\HarmStopIcon.ico
# End Source File
# Begin Source File

SOURCE=.\Res\ico00001.ico
# End Source File
# Begin Source File

SOURCE=.\Res\ico_stoppb.ico
# End Source File
# Begin Source File

SOURCE=.\res\icon1.ico
# End Source File
# Begin Source File

SOURCE=.\res\icon_backward.ico
# End Source File
# Begin Source File

SOURCE=.\Res\icon_bad.ico
# End Source File
# Begin Source File

SOURCE=.\Res\icon_cut.ico
# End Source File
# Begin Source File

SOURCE=.\Res\icon_divide.ico
# End Source File
# Begin Source File

SOURCE=.\res\icon_forward.ico
# End Source File
# Begin Source File

SOURCE=.\Res\icon_invalid.ico
# End Source File
# Begin Source File

SOURCE=.\Res\icon_pla.ico
# End Source File
# Begin Source File

SOURCE=.\Res\icon_playlive.ico
# End Source File
# Begin Source File

SOURCE=.\Res\icon_posCurB.ico
# End Source File
# Begin Source File

SOURCE=.\Res\icon_posCurF.ico
# End Source File
# Begin Source File

SOURCE=.\Res\icon_posEndB.ico
# End Source File
# Begin Source File

SOURCE=.\Res\icon_posEndF.ico
# End Source File
# Begin Source File

SOURCE=.\Res\icon_posStartB.ico
# End Source File
# Begin Source File

SOURCE=.\Res\icon_posStartF.ico
# End Source File
# Begin Source File

SOURCE=.\res\icon_rec.ico
# End Source File
# Begin Source File

SOURCE=.\Res\icon_recApp.ico
# End Source File
# Begin Source File

SOURCE=.\Res\icon_sto.ico
# End Source File
# Begin Source File

SOURCE=.\Res\icon_stoplive.ico
# End Source File
# Begin Source File

SOURCE=.\Res\icon_stoprec.ico
# End Source File
# Begin Source File

SOURCE=.\Res\icon_waitEOFBOF.ico
# End Source File
# Begin Source File

SOURCE=.\Nds.ico
# End Source File
# Begin Source File

SOURCE=.\res\Nds.ico
# End Source File
# Begin Source File

SOURCE=.\res\Ndslogo16.bmp
# End Source File
# Begin Source File

SOURCE=.\res\Openfold.ico
# End Source File
# Begin Source File

SOURCE=.\res\pause2.ico
# End Source File
# Begin Source File

SOURCE=.\res\play.ico
# End Source File
# Begin Source File

SOURCE=.\res\PlayIcon.ico
# End Source File
# Begin Source File

SOURCE=.\Res\praicons.bmp
# End Source File
# Begin Source File

SOURCE=.\res\RecIcon.ico
# End Source File
# Begin Source File

SOURCE=.\Res\splash.bmp
# End Source File
# Begin Source File

SOURCE=.\res\stop2.ico
# End Source File
# Begin Source File

SOURCE=.\res\StopIcon.ICO
# End Source File
# End Group
# End Target
# End Project
# Section Harmonizer : {8E3867AA-8586-11D1-B16A-00C0F0283628}
# 	2:5:Class:CPanel
# 	2:10:HeaderFile:panel.h
# 	2:8:ImplFile:panel.cpp
# End Section
# Section Harmonizer : {7BF80981-BF32-101A-8BBB-00AA00300CAB}
# 	2:5:Class:CPicture
# 	2:10:HeaderFile:picture.h
# 	2:8:ImplFile:picture.cpp
# End Section
# Section Harmonizer : {8E3867A1-8586-11D1-B16A-00C0F0283628}
# 	2:5:Class:CStatusBarHarm
# 	2:10:HeaderFile:statusbar.h
# 	2:8:ImplFile:statusbar.cpp
# End Section
# Section Harmonizer : {B7ABC220-DF71-11CF-8E74-00A0C90F26F8}
# 	2:5:Class:Cmci
# 	2:10:HeaderFile:mci.h
# 	2:8:ImplFile:mci.cpp
# End Section
