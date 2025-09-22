# Microsoft Developer Studio Project File - Name="xtvfs" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=xtvfs - Win32 DebugDVB
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "xtvfs.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "xtvfs.mak" CFG="xtvfs - Win32 DebugDVB"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "xtvfs - Win32 DebugDVB" (based on "Win32 (x86) Static Library")
!MESSAGE "xtvfs - Win32 DebugDSS" (based on "Win32 (x86) Static Library")
!MESSAGE "xtvfs - Win32 DebugDSS5528" (based on "Win32 (x86) Static Library")
!MESSAGE "xtvfs - Win32 DebugA3" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""$/XTV/XTV_2_0/Modules/xtvfs", RIVAAAAA"
# PROP Scc_LocalPath "."
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "xtvfs - Win32 DebugDVB"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "xtvfs___Win32_DebugDVB"
# PROP BASE Intermediate_Dir "xtvfs___Win32_DebugDVB"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug/DVB"
# PROP Intermediate_Dir "Debug/DVB"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /I "inc" /I "..\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "ONE" /D "CHECK_BACK" /D "FAT_CHECK" /D "FREE_RISE" /D "ERTFS_SA" /D "USE_PORT_LAYER" /D "XTV_STANDARD" /D "DEBUG_PRINTF" /D "PC_DEBUG" /D "ANSI_TIME_FUNCTION" /D "DEBUG" /D "OF_DEBUG" /D "NO_LOC_DEBUG" /D "NO_TASK_VAR" /FR /YX /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I ".\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "ONE" /D "CHECK_BACK" /D "FAT_CHECK" /D "FREE_RISE" /D "ERTFS_SA" /D "USE_PORT_LAYER" /D "XTV_STANDARD" /D "DEBUG_PRINTF" /D "PC_DEBUG" /D "ANSI_TIME_FUNCTION" /D "DEBUG" /D "OF_DEBUG" /D "NO_LOC_DEBUG" /D "NO_TASK_VAR" /D "DVB_PLATFORM" /FR /YX /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo /out:"Debug/XtvfsPcLibDVB.lib"

!ELSEIF  "$(CFG)" == "xtvfs - Win32 DebugDSS"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "xtvfs___Win32_DebugDSS"
# PROP BASE Intermediate_Dir "xtvfs___Win32_DebugDSS"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug/DSS"
# PROP Intermediate_Dir "Debug/DSS"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /I "inc" /I "..\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "ONE" /D "CHECK_BACK" /D "FAT_CHECK" /D "FREE_RISE" /D "ERTFS_SA" /D "USE_PORT_LAYER" /D "XTV_STANDARD" /D "DEBUG_PRINTF" /D "PC_DEBUG" /D "ANSI_TIME_FUNCTION" /D "DEBUG" /D "OF_DEBUG" /D "NO_LOC_DEBUG" /D "NO_TASK_VAR" /FR /YX /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I ".\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "ONE" /D "CHECK_BACK" /D "FAT_CHECK" /D "FREE_RISE" /D "ERTFS_SA" /D "USE_PORT_LAYER" /D "XTV_STANDARD" /D "DEBUG_PRINTF" /D "PC_DEBUG" /D "ANSI_TIME_FUNCTION" /D "DEBUG" /D "OF_DEBUG" /D "NO_LOC_DEBUG" /D "NO_TASK_VAR" /D "DSS_PLATFORM" /FR /YX /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo /out:"Debug/XtvfsPcLibDSS.lib"

!ELSEIF  "$(CFG)" == "xtvfs - Win32 DebugDSS5528"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "xtvfs___Win32_DebugDSS5528"
# PROP BASE Intermediate_Dir "xtvfs___Win32_DebugDSS5528"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug/DSS5528"
# PROP Intermediate_Dir "Debug/DSS5528"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /I "inc" /I "..\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "ONE" /D "CHECK_BACK" /D "FAT_CHECK" /D "FREE_RISE" /D "ERTFS_SA" /D "USE_PORT_LAYER" /D "XTV_STANDARD" /D "DEBUG_PRINTF" /D "PC_DEBUG" /D "ANSI_TIME_FUNCTION" /D "DEBUG" /D "OF_DEBUG" /D "NO_LOC_DEBUG" /D "NO_TASK_VAR" /FR /YX /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I ".\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "ONE" /D "CHECK_BACK" /D "FAT_CHECK" /D "FREE_RISE" /D "ERTFS_SA" /D "USE_PORT_LAYER" /D "XTV_STANDARD" /D "DEBUG_PRINTF" /D "PC_DEBUG" /D "ANSI_TIME_FUNCTION" /D "DEBUG" /D "OF_DEBUG" /D "NO_LOC_DEBUG" /D "NO_TASK_VAR" /D "DSS_PLATFORM" /D "ST5528" /FR /YX /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo /out:"Debug/XtvfsPcLibDSS5528.lib"

!ELSEIF  "$(CFG)" == "xtvfs - Win32 DebugA3"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "xtvfs___Win32_DebugA3"
# PROP BASE Intermediate_Dir "xtvfs___Win32_DebugA3"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug/A3"
# PROP Intermediate_Dir "Debug/A3"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /I "inc" /I "..\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "ONE" /D "CHECK_BACK" /D "FAT_CHECK" /D "FREE_RISE" /D "ERTFS_SA" /D "USE_PORT_LAYER" /D "XTV_STANDARD" /D "DEBUG_PRINTF" /D "PC_DEBUG" /D "ANSI_TIME_FUNCTION" /D "DEBUG" /D "OF_DEBUG" /D "NO_LOC_DEBUG" /D "NO_TASK_VAR" /FR /YX /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I ".\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "ONE" /D "CHECK_BACK" /D "FAT_CHECK" /D "FREE_RISE" /D "ERTFS_SA" /D "USE_PORT_LAYER" /D "XTV_STANDARD" /D "DEBUG_PRINTF" /D "PC_DEBUG" /D "ANSI_TIME_FUNCTION" /D "DEBUG" /D "OF_DEBUG" /D "NO_LOC_DEBUG" /D "NO_TASK_VAR" /D "A3_PLATFORM" /FR /YX /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo /out:"..\Libs\XtvfsPcLibDVB.lib"
# ADD LIB32 /nologo /out:"Debug/XtvfsPcLibA3.lib"

!ENDIF 

# Begin Target

# Name "xtvfs - Win32 DebugDVB"
# Name "xtvfs - Win32 DebugDSS"
# Name "xtvfs - Win32 DebugDSS5528"
# Name "xtvfs - Win32 DebugA3"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\Src\API.C
# End Source File
# Begin Source File

SOURCE=.\Src\APIUTIL.C
# End Source File
# Begin Source File

SOURCE=.\Src\BLOCK.C
# End Source File
# Begin Source File

SOURCE=.\Src\Bss.c
# End Source File
# Begin Source File

SOURCE=.\Src\CheckDiskInit.c
# End Source File
# Begin Source File

SOURCE=.\Src\CHKDSK.C
# End Source File
# Begin Source File

SOURCE=.\Src\ChkFat.c
# End Source File
# Begin Source File

SOURCE=.\Src\Chkmedia.c
# End Source File
# Begin Source File

SOURCE=.\Src\Criterr.c
# End Source File
# Begin Source File

SOURCE=.\Src\Data2Stream.c
# End Source File
# Begin Source File

SOURCE=.\Src\DateTime.c
# End Source File
# Begin Source File

SOURCE=.\Src\DEVIO.C
# End Source File
# Begin Source File

SOURCE=.\Src\dir.c
# End Source File
# Begin Source File

SOURCE=.\Src\DiskInit.c
# End Source File
# Begin Source File

SOURCE=.\Src\DROBJ.C
# End Source File
# Begin Source File

SOURCE=.\Src\extentw.c
# End Source File
# Begin Source File

SOURCE=.\Src\extndfil.c
# End Source File
# Begin Source File

SOURCE=.\Src\fndctgcl.c
# End Source File
# Begin Source File

SOURCE=.\Src\FORMAT.C
# End Source File
# Begin Source File

SOURCE=.\Src\Ide_drv_h.c
# End Source File
# Begin Source File

SOURCE=.\Src\InOut.c
# End Source File
# Begin Source File

SOURCE=.\Src\Lowl.c
# End Source File
# Begin Source File

SOURCE=.\Src\otvfswrp.c
# End Source File
# Begin Source File

SOURCE=.\Src\Partition.c
# End Source File
# Begin Source File

SOURCE=.\Src\PC_ENUM.C
# End Source File
# Begin Source File

SOURCE=.\Src\Pc_memry.c
# End Source File
# Begin Source File

SOURCE=.\Src\PCCONST.C
# End Source File
# Begin Source File

SOURCE=.\src\PcPrint10.c
# End Source File
# Begin Source File

SOURCE=.\Src\PcRead.c
# End Source File
# Begin Source File

SOURCE=.\Src\PORTKERN.C
# End Source File
# Begin Source File

SOURCE=.\Src\Scan188.c
# End Source File
# Begin Source File

SOURCE=.\Src\tdate.c
# End Source File
# Begin Source File

SOURCE=.\Src\TdatePort.c
# End Source File
# Begin Source File

SOURCE=.\src\Transfer.c
# End Source File
# Begin Source File

SOURCE=.\Src\TRUEIDE.C
# End Source File
# Begin Source File

SOURCE=.\Src\UTIL.C
# End Source File
# Begin Source File

SOURCE=.\Src\UtilConst.c
# End Source File
# Begin Source File

SOURCE=.\Src\XDBG_Printf.c
# End Source File
# Begin Source File

SOURCE=.\Src\XFormat.c
# End Source File
# Begin Source File

SOURCE=.\Src\XI64h.c
# End Source File
# Begin Source File

SOURCE=.\src\XtvDiscPc.c
# End Source File
# Begin Source File

SOURCE=.\Src\xtvfs.c
# End Source File
# Begin Source File

SOURCE=.\Src\XtvFsUtil.c
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=.\Inc\AllocateBlocks.h
# End Source File
# Begin Source File

SOURCE=.\Inc\ClaimDrive.h
# End Source File
# Begin Source File

SOURCE=.\Inc\DRV_IDE.H
# End Source File
# Begin Source File

SOURCE=.\Inc\extent.h
# End Source File
# Begin Source File

SOURCE=.\Inc\otvfswrp.h
# End Source File
# Begin Source File

SOURCE=.\Inc\PCDISK.H
# End Source File
# Begin Source File

SOURCE=.\Inc\PORTIO.H
# End Source File
# Begin Source File

SOURCE=.\Inc\PORTKERN.H
# End Source File
# Begin Source File

SOURCE=.\Inc\PORTTERM.H
# End Source File
# Begin Source File

SOURCE=.\Inc\ROMDISK.H
# End Source File
# Begin Source File

SOURCE=.\Inc\RTFSAPI.H
# End Source File
# Begin Source File

SOURCE=.\Inc\RTPX.H
# End Source File
# Begin Source File

SOURCE=.\Inc\RTPXPORT.H
# End Source File
# Begin Source File

SOURCE=.\Inc\Transfer.h
# End Source File
# Begin Source File

SOURCE=.\Inc\XTVFS.h
# End Source File
# Begin Source File

SOURCE=.\Inc\XTVFSAPI.h
# End Source File
# Begin Source File

SOURCE=.\Inc\XtvfsDateWrapper.h
# End Source File
# Begin Source File

SOURCE=.\Inc\XtvFsUtil.h
# End Source File
# Begin Source File

SOURCE=.\Inc\XtvHD.h
# End Source File
# Begin Source File

SOURCE=.\Inc\XtvHdWrap.h
# End Source File
# End Group
# End Target
# End Project
