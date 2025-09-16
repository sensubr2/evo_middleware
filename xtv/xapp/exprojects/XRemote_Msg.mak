# Microsoft Developer Studio Generated NMAKE File, Based on xremote_msg.dsp
!IF "$(CFG)" == ""
CFG=xremote_msg - Win32 PVOD FOXTEL
!MESSAGE No configuration specified. Defaulting to xremote_msg - Win32 PVOD FOXTEL.
!ENDIF 

!IF "$(CFG)" != "xremote_msg - Win32 PVOD" && "$(CFG)" != "xremote_msg - Win32 PVOD FOXTEL"
!MESSAGE Invalid configuration "$(CFG)" specified.
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "xremote_msg.mak" CFG="xremote_msg - Win32 PVOD FOXTEL"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "xremote_msg - Win32 PVOD" (based on "Win32 (x86) Static Library")
!MESSAGE "xremote_msg - Win32 PVOD FOXTEL" (based on "Win32 (x86) Static Library")
!MESSAGE 
!ERROR An invalid configuration is specified.
!ENDIF 

!IF "$(OS)" == "Windows_NT"
NULL=
!ELSE 
NULL=nul
!ENDIF 

!IF  "$(CFG)" == "xremote_msg - Win32 PVOD"

OUTDIR=.\xremote_msg___Win32_PVOD
INTDIR=.\xremote_msg___Win32_PVOD
# Begin Custom Macros
OutDir=.\xremote_msg___Win32_PVOD
# End Custom Macros

ALL : "$(OUTDIR)\xremote_msg.lib"


CLEAN :
	-@erase "$(INTDIR)\PCcomGlue.obj"
	-@erase "$(INTDIR)\vc60.idb"
	-@erase "$(INTDIR)\vc60.pdb"
	-@erase "$(INTDIR)\XCom.obj"
	-@erase "$(INTDIR)\XRemoteMsg.obj"
	-@erase "$(OUTDIR)\xremote_msg.lib"

"$(OUTDIR)" :
    if not exist "$(OUTDIR)/$(NULL)" mkdir "$(OUTDIR)"

CPP=cl.exe
CPP_PROJ=/nologo /MLd /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\XCOM\inc" /I "..\..\..\xremote_msg\inc" /I "..\inc" /I "..\..\Include" /I "..\..\..\inc" /I "..\..\..\..\include" /I "..\..\..\..\..\opentv\include" /I "..\..\..\xrpc\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XDEBUG_FLD_COMPILE_LEVEL" /Fo"$(INTDIR)\\" /Fd"$(INTDIR)\\" /FD /GZ /c 

.c{$(INTDIR)}.obj::
   $(CPP) @<<
   $(CPP_PROJ) $< 
<<

.cpp{$(INTDIR)}.obj::
   $(CPP) @<<
   $(CPP_PROJ) $< 
<<

.cxx{$(INTDIR)}.obj::
   $(CPP) @<<
   $(CPP_PROJ) $< 
<<

.c{$(INTDIR)}.sbr::
   $(CPP) @<<
   $(CPP_PROJ) $< 
<<

.cpp{$(INTDIR)}.sbr::
   $(CPP) @<<
   $(CPP_PROJ) $< 
<<

.cxx{$(INTDIR)}.sbr::
   $(CPP) @<<
   $(CPP_PROJ) $< 
<<

RSC=rc.exe
BSC32=bscmake.exe
BSC32_FLAGS=/nologo /o"$(OUTDIR)\xremote_msg.bsc" 
BSC32_SBRS= \
	
LIB32=link.exe -lib
LIB32_FLAGS=/nologo /out:"$(OUTDIR)\xremote_msg.lib" 
LIB32_OBJS= \
	"$(INTDIR)\PCcomGlue.obj" \
	"$(INTDIR)\XCom.obj" \
	"$(INTDIR)\XRemoteMsg.obj"

"$(OUTDIR)\xremote_msg.lib" : "$(OUTDIR)" $(DEF_FILE) $(LIB32_OBJS)
    $(LIB32) @<<
  $(LIB32_FLAGS) $(DEF_FLAGS) $(LIB32_OBJS)
<<

!ELSEIF  "$(CFG)" == "xremote_msg - Win32 PVOD FOXTEL"

OUTDIR=.\xremote_msg___Win32_PVOD_FOXTEL
INTDIR=.\xremote_msg___Win32_PVOD_FOXTEL
# Begin Custom Macros
OutDir=.\xremote_msg___Win32_PVOD_FOXTEL
# End Custom Macros

ALL : "$(OUTDIR)\xremote_msg.lib"


CLEAN :
	-@erase "$(INTDIR)\PCcomGlue.obj"
	-@erase "$(INTDIR)\vc60.idb"
	-@erase "$(INTDIR)\vc60.pdb"
	-@erase "$(INTDIR)\XCom.obj"
	-@erase "$(INTDIR)\XRemoteMsg.obj"
	-@erase "$(OUTDIR)\xremote_msg.lib"

"$(OUTDIR)" :
    if not exist "$(OUTDIR)/$(NULL)" mkdir "$(OUTDIR)"

CPP=cl.exe
CPP_PROJ=/nologo /MLd /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\XCOM\inc" /I "..\..\..\xremote_msg\inc" /I "..\inc" /I "..\..\Include" /I "..\..\..\inc" /I "..\..\..\..\include" /I "..\..\..\..\..\opentv\include" /I "..\..\..\xrpc\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XDEBUG_FLD_COMPILE_LEVEL" /Fo"$(INTDIR)\\" /Fd"$(INTDIR)\\" /FD /GZ /c 

.c{$(INTDIR)}.obj::
   $(CPP) @<<
   $(CPP_PROJ) $< 
<<

.cpp{$(INTDIR)}.obj::
   $(CPP) @<<
   $(CPP_PROJ) $< 
<<

.cxx{$(INTDIR)}.obj::
   $(CPP) @<<
   $(CPP_PROJ) $< 
<<

.c{$(INTDIR)}.sbr::
   $(CPP) @<<
   $(CPP_PROJ) $< 
<<

.cpp{$(INTDIR)}.sbr::
   $(CPP) @<<
   $(CPP_PROJ) $< 
<<

.cxx{$(INTDIR)}.sbr::
   $(CPP) @<<
   $(CPP_PROJ) $< 
<<

RSC=rc.exe
BSC32=bscmake.exe
BSC32_FLAGS=/nologo /o"$(OUTDIR)\xremote_msg.bsc" 
BSC32_SBRS= \
	
LIB32=link.exe -lib
LIB32_FLAGS=/nologo /out:"$(OUTDIR)\xremote_msg.lib" 
LIB32_OBJS= \
	"$(INTDIR)\PCcomGlue.obj" \
	"$(INTDIR)\XCom.obj" \
	"$(INTDIR)\XRemoteMsg.obj"

"$(OUTDIR)\xremote_msg.lib" : "$(OUTDIR)" $(DEF_FILE) $(LIB32_OBJS)
    $(LIB32) @<<
  $(LIB32_FLAGS) $(DEF_FLAGS) $(LIB32_OBJS)
<<

!ENDIF 


!IF "$(NO_EXTERNAL_DEPS)" != "1"
!IF EXISTS("xremote_msg.dep")
!INCLUDE "xremote_msg.dep"
!ELSE 
!MESSAGE Warning: cannot find "xremote_msg.dep"
!ENDIF 
!ENDIF 


!IF "$(CFG)" == "xremote_msg - Win32 PVOD" || "$(CFG)" == "xremote_msg - Win32 PVOD FOXTEL"
SOURCE=..\..\..\xremote_msg\Src\PCcomGlue.c

!IF  "$(CFG)" == "xremote_msg - Win32 PVOD"

CPP_SWITCHES=/nologo /MLd /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\XCOM\inc" /I "..\..\..\xremote_msg\inc" /I "..\inc" /I "..\..\Include" /I "..\..\..\inc" /I "..\..\..\..\include" /I "..\..\..\..\..\opentv\include" /I "..\..\..\xrpc\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XDEBUG_FLD_COMPILE_LEVEL" /Fo"$(INTDIR)\\" /Fd"$(INTDIR)\\" /FD /GZ /c 

"$(INTDIR)\PCcomGlue.obj" : $(SOURCE) "$(INTDIR)"
	$(CPP) @<<
  $(CPP_SWITCHES) $(SOURCE)
<<


!ELSEIF  "$(CFG)" == "xremote_msg - Win32 PVOD FOXTEL"

CPP_SWITCHES=/nologo /MLd /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\XCOM\inc" /I "..\..\..\xremote_msg\inc" /I "..\inc" /I "..\..\Include" /I "..\..\..\inc" /I "..\..\..\..\include" /I "..\..\..\..\..\opentv\include" /I "..\..\..\xrpc\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XDEBUG_FLD_COMPILE_LEVEL" /Fo"$(INTDIR)\\" /Fd"$(INTDIR)\\" /FD /GZ /c 

"$(INTDIR)\PCcomGlue.obj" : $(SOURCE) "$(INTDIR)"
	$(CPP) @<<
  $(CPP_SWITCHES) $(SOURCE)
<<


!ENDIF 

SOURCE=..\..\..\xremote_msg\Src\XCom.c

!IF  "$(CFG)" == "xremote_msg - Win32 PVOD"

CPP_SWITCHES=/nologo /MLd /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\XCOM\inc" /I "..\..\..\xremote_msg\inc" /I "..\inc" /I "..\..\Include" /I "..\..\..\inc" /I "..\..\..\..\include" /I "..\..\..\..\..\opentv\include" /I "..\..\..\xrpc\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XDEBUG_FLD_COMPILE_LEVEL" /Fo"$(INTDIR)\\" /Fd"$(INTDIR)\\" /FD /GZ /c 

"$(INTDIR)\XCom.obj" : $(SOURCE) "$(INTDIR)"
	$(CPP) @<<
  $(CPP_SWITCHES) $(SOURCE)
<<


!ELSEIF  "$(CFG)" == "xremote_msg - Win32 PVOD FOXTEL"

CPP_SWITCHES=/nologo /MLd /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\XCOM\inc" /I "..\..\..\xremote_msg\inc" /I "..\inc" /I "..\..\Include" /I "..\..\..\inc" /I "..\..\..\..\include" /I "..\..\..\..\..\opentv\include" /I "..\..\..\xrpc\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XDEBUG_FLD_COMPILE_LEVEL" /Fo"$(INTDIR)\\" /Fd"$(INTDIR)\\" /FD /GZ /c 

"$(INTDIR)\XCom.obj" : $(SOURCE) "$(INTDIR)"
	$(CPP) @<<
  $(CPP_SWITCHES) $(SOURCE)
<<


!ENDIF 

SOURCE=..\..\..\xremote_msg\Src\XRemoteMsg.c

!IF  "$(CFG)" == "xremote_msg - Win32 PVOD"

CPP_SWITCHES=/nologo /MLd /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\XCOM\inc" /I "..\..\..\xremote_msg\inc" /I "..\inc" /I "..\..\Include" /I "..\..\..\inc" /I "..\..\..\..\include" /I "..\..\..\..\..\opentv\include" /I "..\..\..\xrpc\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /Fo"$(INTDIR)\\" /Fd"$(INTDIR)\\" /FD /GZ /c 

"$(INTDIR)\XRemoteMsg.obj" : $(SOURCE) "$(INTDIR)"
	$(CPP) @<<
  $(CPP_SWITCHES) $(SOURCE)
<<


!ELSEIF  "$(CFG)" == "xremote_msg - Win32 PVOD FOXTEL"

CPP_SWITCHES=/nologo /MLd /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\XCOM\inc" /I "..\..\..\xremote_msg\inc" /I "..\inc" /I "..\..\Include" /I "..\..\..\inc" /I "..\..\..\..\include" /I "..\..\..\..\..\opentv\include" /I "..\..\..\xrpc\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /Fo"$(INTDIR)\\" /Fd"$(INTDIR)\\" /FD /GZ /c 

"$(INTDIR)\XRemoteMsg.obj" : $(SOURCE) "$(INTDIR)"
	$(CPP) @<<
  $(CPP_SWITCHES) $(SOURCE)
<<


!ENDIF 


!ENDIF 

