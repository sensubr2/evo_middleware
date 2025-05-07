# Microsoft Developer Studio Project File - Name="panorama" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=panorama - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "panorama.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "panorama.mak" CFG="panorama - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "panorama - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE "panorama - Win32 Debug" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName "panorama"
# PROP Scc_LocalPath "m:\janakiramr_MHDK_Sim_Proj_4\MHC_ENGINES\Graphics\panorama"
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "panorama - Win32 Release"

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
# ADD CPP /nologo /W3 /GX /O2 /I ".\include" /I "..\..\..\MHC_HDI4\INC" /I "..\..\..\MHC_CORE_4_0\API_4_0\inc" /D "WIN32" /D "NDEBUG" /D "_MBCS" /D "_LIB" /D "PANORAMAFONT_USED" /YX /FD /c
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "panorama - Win32 Debug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Debug"
# PROP BASE Intermediate_Dir "Debug"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug"
# PROP Intermediate_Dir "Debug"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /YX /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I ".\include" /I "..\..\..\MHC_HDI4\INC" /I "..\..\..\MHC_CORE_4_0\API_4_0\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "PANORAMAFONT_USED" /YX /FD /GZ /c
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

# Name "panorama - Win32 Release"
# Name "panorama - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\code\autogrid.c
# End Source File
# Begin Source File

SOURCE=.\code\base.c
# End Source File
# Begin Source File

SOURCE=.\code\bdf.c
# End Source File
# Begin Source File

SOURCE=.\code\bidiuni.c
# End Source File
# Begin Source File

SOURCE=.\code\cachemgr.c
# End Source File
# Begin Source File

SOURCE=.\code\cstream.c
# End Source File
# Begin Source File

SOURCE=.\code\DemoView.cpp
# End Source File
# Begin Source File

SOURCE=.\code\fft1hint.c
# End Source File
# Begin Source File

SOURCE=.\code\fnt.c
# End Source File
# Begin Source File

SOURCE=.\code\gdef.c
# End Source File
# Begin Source File

SOURCE=.\code\ghints.c
# End Source File
# Begin Source File

SOURCE=.\code\glyph.c
# End Source File
# Begin Source File

SOURCE=.\code\glyphiter.cpp
# End Source File
# Begin Source File

SOURCE=.\code\glyphobj.cpp
# End Source File
# Begin Source File

SOURCE=.\code\gpos.c
# End Source File
# Begin Source File

SOURCE=.\code\gsub.c
# End Source File
# Begin Source File

SOURCE=.\code\hstrat97.c
# End Source File
# Begin Source File

SOURCE=.\code\jstf.c
# End Source File
# Begin Source File

SOURCE=.\code\ldecode.c
# End Source File
# Begin Source File

SOURCE=.\code\LLManager.cpp
# End Source File
# Begin Source File

SOURCE=.\code\LLMCallback.cpp
# End Source File
# Begin Source File

SOURCE=.\code\LLMFilter.c
# End Source File
# Begin Source File

SOURCE=.\code\LLMList.c
# End Source File
# Begin Source File

SOURCE=.\code\LLMMemMan.c
# End Source File
# Begin Source File

SOURCE=.\code\LLMRunIter.cpp
# End Source File
# Begin Source File

SOURCE=.\code\orion.c
# End Source File
# Begin Source File

SOURCE=.\code\otfcommon.c
# End Source File
# Begin Source File

SOURCE=.\code\otffeature.c
# End Source File
# Begin Source File

SOURCE=.\code\otfiter.cpp
# End Source File
# Begin Source File

SOURCE=.\code\otflangsys.c
# End Source File
# Begin Source File

SOURCE=.\code\otfscript.c
# End Source File
# Begin Source File

SOURCE=.\code\panormif.c
# End Source File
# Begin Source File

SOURCE=.\code\pclread.c
# End Source File
# Begin Source File

SOURCE=.\code\pfrread.c
# End Source File
# Begin Source File

SOURCE=.\code\placer.c
# End Source File
# Begin Source File

SOURCE=.\code\scoder.c
# End Source File
# Begin Source File

SOURCE=.\code\shapet.c
# End Source File
# Begin Source File

SOURCE=.\code\shaping.c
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
# Begin Source File

SOURCE=.\code\valgpos.c
# End Source File
# Begin Source File

SOURCE=.\code\valgsub.c
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=.\include\agridint.h
# End Source File
# Begin Source File

SOURCE=.\include\autogrid.h
# End Source File
# Begin Source File

SOURCE=.\include\auxdata.h
# End Source File
# Begin Source File

SOURCE=.\include\base.h
# End Source File
# Begin Source File

SOURCE=.\include\bdf.h
# End Source File
# Begin Source File

SOURCE=.\include\cachemgr.h
# End Source File
# Begin Source File

SOURCE=.\include\config.h
# End Source File
# Begin Source File

SOURCE=.\include\dtypes.h
# End Source File
# Begin Source File

SOURCE=.\include\ff_user.h
# End Source File
# Begin Source File

SOURCE=.\include\fft1hint.h
# End Source File
# Begin Source File

SOURCE=.\include\fnt.h
# End Source File
# Begin Source File

SOURCE=.\include\gdef.h
# End Source File
# Begin Source File

SOURCE=.\include\ghints.h
# End Source File
# Begin Source File

SOURCE=.\include\glyph.h
# End Source File
# Begin Source File

SOURCE=.\include\glyphiter.h
# End Source File
# Begin Source File

SOURCE=.\include\glyphobj.h
# End Source File
# Begin Source File

SOURCE=.\include\gsubpos.h
# End Source File
# Begin Source File

SOURCE=.\include\jstf.h
# End Source File
# Begin Source File

SOURCE=.\include\LLConfig.h
# End Source File
# Begin Source File

SOURCE=.\include\LLManager.h
# End Source File
# Begin Source File

SOURCE=.\include\LLManagerPrvt.h
# End Source File
# Begin Source File

SOURCE=.\include\LLMCallback.h
# End Source File
# Begin Source File

SOURCE=.\include\LLMFilter.h
# End Source File
# Begin Source File

SOURCE=.\include\LLMList.h
# End Source File
# Begin Source File

SOURCE=.\include\LLMMemMan.h
# End Source File
# Begin Source File

SOURCE=.\include\LLMRunIter.h
# End Source File
# Begin Source File

SOURCE=.\include\LLMTypes.h
# End Source File
# Begin Source File

SOURCE=.\include\orion.h
# End Source File
# Begin Source File

SOURCE=.\include\otf.h
# End Source File
# Begin Source File

SOURCE=.\include\otfbasetag.h
# End Source File
# Begin Source File

SOURCE=.\include\otfcolor.h
# End Source File
# Begin Source File

SOURCE=.\include\otfcommon.h
# End Source File
# Begin Source File

SOURCE=.\include\otffeature.h
# End Source File
# Begin Source File

SOURCE=.\include\otfiter.h
# End Source File
# Begin Source File

SOURCE=.\include\otflangsys.h
# End Source File
# Begin Source File

SOURCE=.\include\otfscript.h
# End Source File
# Begin Source File

SOURCE=.\include\pano_cfg.h
# End Source File
# Begin Source File

SOURCE=.\include\panofontif.h
# End Source File
# Begin Source File

SOURCE=.\include\panormif.h
# End Source File
# Begin Source File

SOURCE=.\include\pclread.h
# End Source File
# Begin Source File

SOURCE=.\include\pfrread.h
# End Source File
# Begin Source File

SOURCE=.\include\placer.h
# End Source File
# Begin Source File

SOURCE=.\include\scodecdefs.h
# End Source File
# Begin Source File

SOURCE=.\include\scoder.h
# End Source File
# Begin Source File

SOURCE=.\include\sdecoder.h
# End Source File
# Begin Source File

SOURCE=.\include\shapet.h
# End Source File
# Begin Source File

SOURCE=.\include\shaping.h
# End Source File
# Begin Source File

SOURCE=.\include\spdread.h
# End Source File
# Begin Source File

SOURCE=.\include\strkconv.h
# End Source File
# Begin Source File

SOURCE=.\include\syshead.h
# End Source File
# Begin Source File

SOURCE=.\include\t1.h
# End Source File
# Begin Source File

SOURCE=.\include\t1order.h
# End Source File
# Begin Source File

SOURCE=.\include\t2k.h
# End Source File
# Begin Source File

SOURCE=.\include\t2kextra.h
# End Source File
# Begin Source File

SOURCE=.\include\t2ksbit.h
# End Source File
# Begin Source File

SOURCE=.\include\t2ksc.h
# End Source File
# Begin Source File

SOURCE=.\include\t2kstrk1.h
# End Source File
# Begin Source File

SOURCE=.\include\t2kstrm.h
# End Source File
# Begin Source File

SOURCE=.\include\t2ktt.h
# End Source File
# Begin Source File

SOURCE=.\include\truetype.h
# End Source File
# Begin Source File

SOURCE=.\include\tsimem.h
# End Source File
# Begin Source File

SOURCE=.\include\tt_prvt.h
# End Source File
# Begin Source File

SOURCE=.\include\udb.h
# End Source File
# Begin Source File

SOURCE=.\include\util.h
# End Source File
# Begin Source File

SOURCE=.\include\valgsubpos.h
# End Source File
# End Group
# End Target
# End Project
