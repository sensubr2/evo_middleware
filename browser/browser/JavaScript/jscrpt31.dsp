# Microsoft Developer Studio Project File - Name="JScrpt31" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=JScrpt31 - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "jscrpt31.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "jscrpt31.mak" CFG="JScrpt31 - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "JScrpt31 - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE "JScrpt31 - Win32 Debug" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "JScrpt31 - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir ".\..\..\IRDComponent\iEngine\x86"
# PROP Intermediate_Dir ".\x86"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /YX /FD /c
# ADD CPP /nologo /MT /W3 /GX /O2 /I "..\..\iADK_Source\JavaScript\include" /I "..\..\casm\inc" /I "..\..\api_3_1\inc" /I "..\..\hdi3\inc" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D malloc=STB_malloc /D realloc=STB_realloc /D free=STB_free /D "REPORT_WARNINGS" /FD /c
# SUBTRACT CPP /YX
# ADD BASE RSC /l 0x809
# ADD RSC /l 0x809
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo /out:".\..\..\IRDComponent\iEngine\x86\JScript.lib"

!ELSEIF  "$(CFG)" == "JScrpt31 - Win32 Debug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "JScrpt31"
# PROP BASE Intermediate_Dir "JScrpt31"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir ".\x86debug"
# PROP Intermediate_Dir ".\x86debug"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /GX /Z7 /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /YX /FD /c
# ADD CPP /nologo /MTd /W3 /GX /Z7 /Od /I "..\..\iADK_Source\JavaScript\include" /I "..\..\casm\inc" /I "..\..\api_3_1\inc" /I "..\..\hdi3\inc" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D malloc=STB_malloc /D realloc=STB_realloc /D free=STB_free /D "OUTPUT_DEBUG_INFO" /D "REPORT_WARNINGS" /FD /c
# SUBTRACT CPP /YX
# ADD BASE RSC /l 0x809
# ADD RSC /l 0x809
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo /out:"..\browser\x86debug\JScript.lib"

!ENDIF 

# Begin Target

# Name "JScrpt31 - Win32 Release"
# Name "JScrpt31 - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "*.c"
# Begin Source File

SOURCE=.\code\jsapi.c
# End Source File
# Begin Source File

SOURCE=.\code\jsarena.c
# End Source File
# Begin Source File

SOURCE=.\code\jsarray.c
# End Source File
# Begin Source File

SOURCE=.\code\jsatom.c
# End Source File
# Begin Source File

SOURCE=.\code\jsbool.c
# End Source File
# Begin Source File

SOURCE=.\code\jscntxt.c
# End Source File
# Begin Source File

SOURCE=.\code\jsdate.c
# End Source File
# Begin Source File

SOURCE=.\code\jsdbgapi.c
# End Source File
# Begin Source File

SOURCE=.\code\jsdhash.c
# End Source File
# Begin Source File

SOURCE=.\code\jsdtoa.c
# End Source File
# Begin Source File

SOURCE=.\code\jsemit.c
# End Source File
# Begin Source File

SOURCE=.\code\jsexn.c
# End Source File
# Begin Source File

SOURCE=.\code\jsfun.c
# End Source File
# Begin Source File

SOURCE=.\code\jsgc.c
# End Source File
# Begin Source File

SOURCE=.\code\jshash.c
# End Source File
# Begin Source File

SOURCE=.\code\jsinterp.c
# End Source File
# Begin Source File

SOURCE=.\code\jslog2.c
# End Source File
# Begin Source File

SOURCE=.\code\jslong.c
# End Source File
# Begin Source File

SOURCE=.\code\jsnum.c
# End Source File
# Begin Source File

SOURCE=.\code\jsobj.c
# End Source File
# Begin Source File

SOURCE=.\code\jsopcode.c
# End Source File
# Begin Source File

SOURCE=.\code\jsparse.c
# End Source File
# Begin Source File

SOURCE=.\code\jsprf.c
# End Source File
# Begin Source File

SOURCE=.\code\jsregexp.c
# End Source File
# Begin Source File

SOURCE=.\code\jsscan.c
# End Source File
# Begin Source File

SOURCE=.\code\jsscope.c
# End Source File
# Begin Source File

SOURCE=.\code\jsscript.c
# End Source File
# Begin Source File

SOURCE=.\code\jsstr.c
# End Source File
# Begin Source File

SOURCE=.\code\jsutil.c
# End Source File
# Begin Source File

SOURCE=.\code\prmjtime.c
# End Source File
# Begin Source File

SOURCE=.\code\Smalloc.c
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "*.h"
# Begin Source File

SOURCE=.\include\jsaddr.h
# End Source File
# Begin Source File

SOURCE=.\include\jsapi.h
# End Source File
# Begin Source File

SOURCE=.\include\jsarena.h
# End Source File
# Begin Source File

SOURCE=.\include\jsarray.h
# End Source File
# Begin Source File

SOURCE=.\include\jsatom.h
# End Source File
# Begin Source File

SOURCE=.\include\jsbit.h
# End Source File
# Begin Source File

SOURCE=.\include\jsbool.h
# End Source File
# Begin Source File

SOURCE=.\include\jsclist.h
# End Source File
# Begin Source File

SOURCE=.\include\jscntxt.h
# End Source File
# Begin Source File

SOURCE=.\include\jscompat.h
# End Source File
# Begin Source File

SOURCE=.\include\jsconfig.h
# End Source File
# Begin Source File

SOURCE=.\include\jscpucfg.h
# End Source File
# Begin Source File

SOURCE=.\include\jsdate.h
# End Source File
# Begin Source File

SOURCE=.\include\jsdbgapi.h
# End Source File
# Begin Source File

SOURCE=.\include\jsdhash.h
# End Source File
# Begin Source File

SOURCE=.\include\jsdtoa.h
# End Source File
# Begin Source File

SOURCE=.\include\jsemit.h
# End Source File
# Begin Source File

SOURCE=.\include\jsexn.h
# End Source File
# Begin Source File

SOURCE=.\include\jsfile.h
# End Source File
# Begin Source File

SOURCE=.\include\jsfun.h
# End Source File
# Begin Source File

SOURCE=.\include\jsgc.h
# End Source File
# Begin Source File

SOURCE=.\include\jshash.h
# End Source File
# Begin Source File

SOURCE=.\include\jsinterp.h
# End Source File
# Begin Source File

SOURCE=.\include\jslock.h
# End Source File
# Begin Source File

SOURCE=.\include\jslong.h
# End Source File
# Begin Source File

SOURCE=.\include\jsnum.h
# End Source File
# Begin Source File

SOURCE=.\include\jsobj.h
# End Source File
# Begin Source File

SOURCE=.\include\jsopcode.h
# End Source File
# Begin Source File

SOURCE=.\include\jsosdep.h
# End Source File
# Begin Source File

SOURCE=.\include\jsotypes.h
# End Source File
# Begin Source File

SOURCE=.\include\jsparse.h
# End Source File
# Begin Source File

SOURCE=.\include\jsprf.h
# End Source File
# Begin Source File

SOURCE=.\include\jsprhash.h
# End Source File
# Begin Source File

SOURCE=.\include\jsprvtd.h
# End Source File
# Begin Source File

SOURCE=.\include\jspubtd.h
# End Source File
# Begin Source File

SOURCE=.\include\jsregexp.h
# End Source File
# Begin Source File

SOURCE=.\include\jsscan.h
# End Source File
# Begin Source File

SOURCE=.\include\jsscope.h
# End Source File
# Begin Source File

SOURCE=.\include\jsscript.h
# End Source File
# Begin Source File

SOURCE=.\include\jsstddef.h
# End Source File
# Begin Source File

SOURCE=.\include\jsstr.h
# End Source File
# Begin Source File

SOURCE=.\include\jstypes.h
# End Source File
# Begin Source File

SOURCE=.\include\jsutil.h
# End Source File
# Begin Source File

SOURCE=.\include\jsxdrapi.h
# End Source File
# Begin Source File

SOURCE=.\include\prmjtime.h
# End Source File
# End Group
# End Target
# End Project
