# Microsoft Developer Studio Project File - Name="Browse40" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=Browse40 - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "Browse40.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "Browse40.mak" CFG="Browse40 - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "Browse40 - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE "Browse40 - Win32 Debug" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName "Browse40"
# PROP Scc_LocalPath "..\.."
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "Browse40 - Win32 Release"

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
# ADD CPP /nologo /MT /W3 /GX /O2 /I "..\..\..\MHC_CASM\CASM\Inc" /I "..\..\..\MHC_CORE_4_0\API_4_0\inc" /I "..\..\..\MHC_HDI4\INC" /I "include" /I "..\JavaScript\include" /I "..\..\Graphics\include" /I "..\..\interactiveheaders" /I "..\..\..\ti_nds_libs_vob\verifier_api_comp" /I "..\..\..\XTV_Tools_VOB\XTVser_inc_Comp\mor" /I "..\..\..\XTV_Tools_VOB\nds_include\mor" /D "NDEBUG" /D "OUTPUT_DEBUG_INFO" /D "WIN32" /D "_WINDOWS" /D "EXCLUDE_DEPRECATED_API" /D "OUTPUT_FONT_INFO" /D API=40 /D "JPEG_SUPPORTED" /D "HD_GRAPHICS" /FD /c
# ADD BASE RSC /l 0x809
# ADD RSC /l 0x809
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo /out:".\x86\htmleng.lib"

!ELSEIF  "$(CFG)" == "Browse40 - Win32 Debug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Browse40"
# PROP BASE Intermediate_Dir "Browse40"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir ".\x86debug"
# PROP Intermediate_Dir ".\x86debug"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /GX /Z7 /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /YX /FD /c
# ADD CPP /nologo /MTd /W3 /GX /Z7 /Od /I "..\..\..\MHC_CASM\CASM\Inc" /I "..\..\..\MHC_CORE_4_0\API_4_0\inc" /I "..\..\..\MHC_HDI4\INC" /I "include" /I "..\JavaScript\include" /I "..\..\Graphics\include" /I "..\..\interactiveheaders" /I "..\..\..\ti_nds_libs_vob\verifier_api_comp" /I "..\..\..\XTV_Tools_VOB\XTVser_inc_Comp\mor" /I "..\..\..\XTV_Tools_VOB\nds_include\mor" /D "_DEBUG" /D "OUTPUT_CMM_MEMSTATS" /D "OUTPUT_OBJECT_INFO" /D "OUTPUT_IMAGE_INFO" /D "OUTPUT_DEBUG_INFO" /D "WIN32" /D "_WINDOWS" /D "EXCLUDE_DEPRECATED_API" /D "OUTPUT_FONT_INFO" /D API=40 /D "JPEG_SUPPORTED" /D "HD_GRAPHICS" /FR /FD /c
# ADD BASE RSC /l 0x809
# ADD RSC /l 0x809
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo /out:".\x86debug\htmleng.lib"

!ENDIF 

# Begin Target

# Name "Browse40 - Win32 Release"
# Name "Browse40 - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "*.c"
# Begin Source File

SOURCE=.\code\ACTOBJ.C
# End Source File
# Begin Source File

SOURCE=.\code\bg_image.c
# End Source File
# Begin Source File

SOURCE=.\code\Bmalloc.c
# End Source File
# Begin Source File

SOURCE=.\code\BPALETTE.C
# End Source File
# Begin Source File

SOURCE=.\code\BREVHNDL.C
# End Source File
# Begin Source File

SOURCE=.\brow_ver.c
# End Source File
# Begin Source File

SOURCE=.\code\browser.c
# End Source File
# Begin Source File

SOURCE=.\code\charset.c
# End Source File
# Begin Source File

SOURCE=.\code\contobj.c
# End Source File
# Begin Source File

SOURCE=.\code\convert.c
# End Source File
# Begin Source File

SOURCE=.\code\cookies.c
# End Source File
# Begin Source File

SOURCE=.\code\css.c
# End Source File
# Begin Source File

SOURCE=.\code\EVENTHDL.C
# End Source File
# Begin Source File

SOURCE=.\code\EVENTS.C
# End Source File
# Begin Source File

SOURCE=.\code\fm_bttn.c
# End Source File
# Begin Source File

SOURCE=.\code\fm_check.c
# End Source File
# Begin Source File

SOURCE=.\code\fm_hddn.c
# End Source File
# Begin Source File

SOURCE=.\code\fm_list.c
# End Source File
# Begin Source File

SOURCE=.\code\fm_scale.c
# End Source File
# Begin Source File

SOURCE=.\code\fm_text.c
# End Source File
# Begin Source File

SOURCE=.\code\fontman.c
# End Source File
# Begin Source File

SOURCE=.\code\form.c
# End Source File
# Begin Source File

SOURCE=.\code\FRAME.C
# End Source File
# Begin Source File

SOURCE=.\code\graphobj.c
# End Source File
# Begin Source File

SOURCE=.\code\HISTORY.C
# End Source File
# Begin Source File

SOURCE=.\code\hourglas.c
# End Source File
# Begin Source File

SOURCE=.\code\HTMLPARS.C
# End Source File
# Begin Source File

SOURCE=.\code\htmltag.c
# End Source File
# Begin Source File

SOURCE=.\code\HTMLTEXT.C
# End Source File
# Begin Source File

SOURCE=.\code\iframe.c
# End Source File
# Begin Source File

SOURCE=.\code\IMAGE.C
# End Source File
# Begin Source File

SOURCE=.\code\JAVASCR.C
# End Source File
# Begin Source File

SOURCE=.\code\jsddoc.c
# End Source File
# Begin Source File

SOURCE=.\code\jsdnlist.c
# End Source File
# Begin Source File

SOURCE=.\code\jsdnmap.c
# End Source File
# Begin Source File

SOURCE=.\code\jsdnode.c
# End Source File
# Begin Source File

SOURCE=.\code\jsdoc.c
# End Source File
# Begin Source File

SOURCE=.\code\JSevent.c
# End Source File
# Begin Source File

SOURCE=.\code\Jsfmctrl.c
# End Source File
# Begin Source File

SOURCE=.\code\Jsfmentr.c
# End Source File
# Begin Source File

SOURCE=.\code\JSFORM.C
# End Source File
# Begin Source File

SOURCE=.\code\JSGLOB.C
# End Source File
# Begin Source File

SOURCE=.\code\Jshistry.c
# End Source File
# Begin Source File

SOURCE=.\code\JsImage.c
# End Source File
# Begin Source File

SOURCE=.\code\jsivg.c
# End Source File
# Begin Source File

SOURCE=.\code\jsivgbm.c
# End Source File
# Begin Source File

SOURCE=.\code\jsivgcd.c
# End Source File
# Begin Source File

SOURCE=.\code\jsivgcs.c
# End Source File
# Begin Source File

SOURCE=.\code\jsivgpo.c
# End Source File
# Begin Source File

SOURCE=.\code\jsivgup.c
# End Source File
# Begin Source File

SOURCE=.\code\jskeybd.c
# End Source File
# Begin Source File

SOURCE=.\code\Jslink.c
# End Source File
# Begin Source File

SOURCE=.\code\Jslocatn.c
# End Source File
# Begin Source File

SOURCE=.\code\JSModem.c
# End Source File
# Begin Source File

SOURCE=.\code\jsnav.c
# End Source File
# Begin Source File

SOURCE=.\code\jsrcvr.c
# End Source File
# Begin Source File

SOURCE=.\code\jsscreen.c
# End Source File
# Begin Source File

SOURCE=.\code\JsSiEnq.c
# End Source File
# Begin Source File

SOURCE=.\code\JsSiEvnt.c
# End Source File
# Begin Source File

SOURCE=.\code\jsSocImp.c
# End Source File
# Begin Source File

SOURCE=.\code\JsSound.c
# End Source File
# Begin Source File

SOURCE=.\code\JSVod.c
# End Source File
# Begin Source File

SOURCE=.\code\JSWINDOW.C
# End Source File
# Begin Source File

SOURCE=.\code\jsxtv.c
# End Source File
# Begin Source File

SOURCE=.\code\layout.c
# End Source File
# Begin Source File

SOURCE=.\code\LINK.C
# End Source File
# Begin Source File

SOURCE=.\code\LINKELEM.C
# End Source File
# Begin Source File

SOURCE=.\code\marquee.c
# End Source File
# Begin Source File

SOURCE=.\code\PAGE.C
# End Source File
# Begin Source File

SOURCE=.\code\PAYLOAD.C
# End Source File
# Begin Source File

SOURCE=.\code\sndclip.c
# End Source File
# Begin Source File

SOURCE=.\code\table.c
# End Source File
# Begin Source File

SOURCE=.\code\timer.c
# End Source File
# Begin Source File

SOURCE=.\code\trigger.c
# End Source File
# Begin Source File

SOURCE=.\code\video.c
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "*.h"
# Begin Source File

SOURCE=.\include\actobj.h
# End Source File
# Begin Source File

SOURCE=.\include\bg_image.h
# End Source File
# Begin Source File

SOURCE=.\include\bpalette.h
# End Source File
# Begin Source File

SOURCE=.\include\brow_cfg.h
# End Source File
# Begin Source File

SOURCE=.\include\BROWSER.H
# End Source File
# Begin Source File

SOURCE=.\include\charset.h
# End Source File
# Begin Source File

SOURCE=.\include\contobj.h
# End Source File
# Begin Source File

SOURCE=.\include\convert.h
# End Source File
# Begin Source File

SOURCE=.\include\css.h
# End Source File
# Begin Source File

SOURCE=.\include\eventhdl.h
# End Source File
# Begin Source File

SOURCE=.\include\EVENTS.H
# End Source File
# Begin Source File

SOURCE=.\include\fontman.h
# End Source File
# Begin Source File

SOURCE=.\include\form.h
# End Source File
# Begin Source File

SOURCE=.\include\frame.h
# End Source File
# Begin Source File

SOURCE=.\include\graphobj.h
# End Source File
# Begin Source File

SOURCE=..\..\HDI4\inc\HDITYPE.H
# End Source File
# Begin Source File

SOURCE=.\include\history.h
# End Source File
# Begin Source File

SOURCE=.\include\hourglas.h
# End Source File
# Begin Source File

SOURCE=.\include\htmlpars.h
# End Source File
# Begin Source File

SOURCE=.\include\htmltag.h
# End Source File
# Begin Source File

SOURCE=.\include\htmltext.h
# End Source File
# Begin Source File

SOURCE=.\include\iframe.h
# End Source File
# Begin Source File

SOURCE=.\include\image.h
# End Source File
# Begin Source File

SOURCE=.\include\javascr.h
# End Source File
# Begin Source File

SOURCE=.\include\jsddoc.h
# End Source File
# Begin Source File

SOURCE=.\include\jsdnlist.h
# End Source File
# Begin Source File

SOURCE=.\include\jsdnmap.h
# End Source File
# Begin Source File

SOURCE=.\include\jsdnode.h
# End Source File
# Begin Source File

SOURCE=.\include\jsdom.h
# End Source File
# Begin Source File

SOURCE=.\include\jsevent.h
# End Source File
# Begin Source File

SOURCE=.\include\jsform.h
# End Source File
# Begin Source File

SOURCE=.\include\jsivg.h
# End Source File
# Begin Source File

SOURCE=.\include\jsivgpo.h
# End Source File
# Begin Source File

SOURCE=.\include\jskeybd.h
# End Source File
# Begin Source File

SOURCE=.\include\jsmodem.h
# End Source File
# Begin Source File

SOURCE=.\include\JsSiEnq.h
# End Source File
# Begin Source File

SOURCE=.\include\JsSiEvnt.h
# End Source File
# Begin Source File

SOURCE=.\include\jsxtv.h
# End Source File
# Begin Source File

SOURCE=.\include\link.h
# End Source File
# Begin Source File

SOURCE=.\include\marquee.h
# End Source File
# Begin Source File

SOURCE=.\include\page.h
# End Source File
# Begin Source File

SOURCE=.\include\PAYLOAD.H
# End Source File
# Begin Source File

SOURCE=.\include\sndclip.h
# End Source File
# Begin Source File

SOURCE=.\include\table.h
# End Source File
# Begin Source File

SOURCE=.\include\timer.h
# End Source File
# Begin Source File

SOURCE=.\include\trigger.h
# End Source File
# Begin Source File

SOURCE=.\include\video.h
# End Source File
# End Group
# End Target
# End Project
