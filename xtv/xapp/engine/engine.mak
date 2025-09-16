# Microsoft Developer Studio Generated NMAKE File, Based on engine.dsp
!IF "$(CFG)" == ""
CFG=engine - Win32 PVOD FOXTEL
!MESSAGE No configuration specified. Defaulting to engine - Win32 PVOD FOXTEL.
!ENDIF 

!IF "$(CFG)" != "engine - Win32 PVOD" && "$(CFG)" != "engine - Win32 PVOD FOXTEL"
!MESSAGE Invalid configuration "$(CFG)" specified.
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "engine.mak" CFG="engine - Win32 PVOD FOXTEL"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "engine - Win32 PVOD" (based on "Win32 (x86) Static Library")
!MESSAGE "engine - Win32 PVOD FOXTEL" (based on "Win32 (x86) Static Library")
!MESSAGE 
!ERROR An invalid configuration is specified.
!ENDIF 

!IF "$(OS)" == "Windows_NT"
NULL=
!ELSE 
NULL=nul
!ENDIF 

!IF  "$(CFG)" == "engine - Win32 PVOD"

OUTDIR=.\engine___Win32_PVOD
INTDIR=.\engine___Win32_PVOD
# Begin Custom Macros
OutDir=.\engine___Win32_PVOD
# End Custom Macros

ALL : "$(OUTDIR)\engine.lib" "$(OUTDIR)\engine.bsc"


CLEAN :
	-@erase "$(INTDIR)\utilities.obj"
	-@erase "$(INTDIR)\utilities.sbr"
	-@erase "$(INTDIR)\vc60.idb"
	-@erase "$(INTDIR)\vc60.pdb"
	-@erase "$(INTDIR)\xapp_auto.obj"
	-@erase "$(INTDIR)\xapp_auto.sbr"
	-@erase "$(INTDIR)\xapp_ctlg.obj"
	-@erase "$(INTDIR)\xapp_ctlg.sbr"
	-@erase "$(INTDIR)\xapp_general.obj"
	-@erase "$(INTDIR)\xapp_general.sbr"
	-@erase "$(INTDIR)\xapp_live.obj"
	-@erase "$(INTDIR)\xapp_live.sbr"
	-@erase "$(INTDIR)\xapp_play.obj"
	-@erase "$(INTDIR)\xapp_play.sbr"
	-@erase "$(INTDIR)\xapp_push.obj"
	-@erase "$(INTDIR)\xapp_push.sbr"
	-@erase "$(INTDIR)\xapp_pvr.obj"
	-@erase "$(INTDIR)\xapp_pvr.sbr"
	-@erase "$(INTDIR)\xapp_rb.obj"
	-@erase "$(INTDIR)\xapp_rb.sbr"
	-@erase "$(INTDIR)\xapp_rcm.obj"
	-@erase "$(INTDIR)\xapp_rcm.sbr"
	-@erase "$(INTDIR)\xapp_sched.obj"
	-@erase "$(INTDIR)\xapp_sched.sbr"
	-@erase "$(INTDIR)\xapp_setup.obj"
	-@erase "$(INTDIR)\xapp_setup.sbr"
	-@erase "$(INTDIR)\xapp_util.obj"
	-@erase "$(INTDIR)\xapp_util.sbr"
	-@erase "$(INTDIR)\xapp_xquota.obj"
	-@erase "$(INTDIR)\xapp_xquota.sbr"
	-@erase "$(OUTDIR)\engine.bsc"
	-@erase "$(OUTDIR)\engine.lib"

"$(OUTDIR)" :
    if not exist "$(OUTDIR)/$(NULL)" mkdir "$(OUTDIR)"

CPP=cl.exe
CPP_PROJ=/nologo /MLd /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\xrpc\inc" /I "..\xrpc\sky\inc" /I "..\..\..\inc" /I "..\..\..\xrpc\general\inc" /I "..\..\..\xrpc\inc" /I "..\..\..\xremote_msg\inc" /I "..\..\..\..\include" /I "..\middleware\inc" /I "..\gui\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XAPP_PROJECT_PVOD" /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D "XDEBUG_FLD_COMPILE_LEVEL" /FR"$(INTDIR)\\" /Fo"$(INTDIR)\\" /Fd"$(INTDIR)\\" /FD /GZ /c 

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
BSC32_FLAGS=/nologo /o"$(OUTDIR)\engine.bsc" 
BSC32_SBRS= \
	"$(INTDIR)\utilities.sbr" \
	"$(INTDIR)\xapp_auto.sbr" \
	"$(INTDIR)\xapp_ctlg.sbr" \
	"$(INTDIR)\xapp_general.sbr" \
	"$(INTDIR)\xapp_live.sbr" \
	"$(INTDIR)\xapp_play.sbr" \
	"$(INTDIR)\xapp_push.sbr" \
	"$(INTDIR)\xapp_pvr.sbr" \
	"$(INTDIR)\xapp_rb.sbr" \
	"$(INTDIR)\xapp_rcm.sbr" \
	"$(INTDIR)\xapp_sched.sbr" \
	"$(INTDIR)\xapp_setup.sbr" \
	"$(INTDIR)\xapp_util.sbr" \
	"$(INTDIR)\xapp_xquota.sbr"

"$(OUTDIR)\engine.bsc" : "$(OUTDIR)" $(BSC32_SBRS)
    $(BSC32) @<<
  $(BSC32_FLAGS) $(BSC32_SBRS)
<<

LIB32=link.exe -lib
LIB32_FLAGS=/nologo /out:"$(OUTDIR)\engine.lib" 
LIB32_OBJS= \
	"$(INTDIR)\utilities.obj" \
	"$(INTDIR)\xapp_auto.obj" \
	"$(INTDIR)\xapp_ctlg.obj" \
	"$(INTDIR)\xapp_general.obj" \
	"$(INTDIR)\xapp_live.obj" \
	"$(INTDIR)\xapp_play.obj" \
	"$(INTDIR)\xapp_push.obj" \
	"$(INTDIR)\xapp_pvr.obj" \
	"$(INTDIR)\xapp_rb.obj" \
	"$(INTDIR)\xapp_rcm.obj" \
	"$(INTDIR)\xapp_sched.obj" \
	"$(INTDIR)\xapp_setup.obj" \
	"$(INTDIR)\xapp_util.obj" \
	"$(INTDIR)\xapp_xquota.obj"

"$(OUTDIR)\engine.lib" : "$(OUTDIR)" $(DEF_FILE) $(LIB32_OBJS)
    $(LIB32) @<<
  $(LIB32_FLAGS) $(DEF_FLAGS) $(LIB32_OBJS)
<<

!ELSEIF  "$(CFG)" == "engine - Win32 PVOD FOXTEL"

OUTDIR=.\engine___Win32_PVOD_FOXTEL
INTDIR=.\engine___Win32_PVOD_FOXTEL
# Begin Custom Macros
OutDir=.\engine___Win32_PVOD_FOXTEL
# End Custom Macros

ALL : "$(OUTDIR)\engine.lib" "$(OUTDIR)\engine.bsc"


CLEAN :
	-@erase "$(INTDIR)\utilities.obj"
	-@erase "$(INTDIR)\utilities.sbr"
	-@erase "$(INTDIR)\vc60.idb"
	-@erase "$(INTDIR)\vc60.pdb"
	-@erase "$(INTDIR)\xapp_auto.obj"
	-@erase "$(INTDIR)\xapp_auto.sbr"
	-@erase "$(INTDIR)\xapp_ctlg.obj"
	-@erase "$(INTDIR)\xapp_ctlg.sbr"
	-@erase "$(INTDIR)\xapp_general.obj"
	-@erase "$(INTDIR)\xapp_general.sbr"
	-@erase "$(INTDIR)\xapp_live.obj"
	-@erase "$(INTDIR)\xapp_live.sbr"
	-@erase "$(INTDIR)\xapp_play.obj"
	-@erase "$(INTDIR)\xapp_play.sbr"
	-@erase "$(INTDIR)\xapp_push.obj"
	-@erase "$(INTDIR)\xapp_push.sbr"
	-@erase "$(INTDIR)\xapp_pvr.obj"
	-@erase "$(INTDIR)\xapp_pvr.sbr"
	-@erase "$(INTDIR)\xapp_rb.obj"
	-@erase "$(INTDIR)\xapp_rb.sbr"
	-@erase "$(INTDIR)\xapp_rcm.obj"
	-@erase "$(INTDIR)\xapp_rcm.sbr"
	-@erase "$(INTDIR)\xapp_sched.obj"
	-@erase "$(INTDIR)\xapp_sched.sbr"
	-@erase "$(INTDIR)\xapp_setup.obj"
	-@erase "$(INTDIR)\xapp_setup.sbr"
	-@erase "$(INTDIR)\xapp_util.obj"
	-@erase "$(INTDIR)\xapp_util.sbr"
	-@erase "$(INTDIR)\xapp_xquota.obj"
	-@erase "$(INTDIR)\xapp_xquota.sbr"
	-@erase "$(OUTDIR)\engine.bsc"
	-@erase "$(OUTDIR)\engine.lib"

"$(OUTDIR)" :
    if not exist "$(OUTDIR)/$(NULL)" mkdir "$(OUTDIR)"

CPP=cl.exe
CPP_PROJ=/nologo /MLd /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\xrpc\inc" /I "..\xrpc\foxtel\inc" /I "..\..\..\inc" /I "..\..\..\xrpc\general\inc" /I "..\..\..\xrpc\inc" /I "..\..\..\xremote_msg\inc" /I "..\..\..\..\include" /I "..\middleware\inc" /I "..\gui\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XAPP_PROJECT_PVOD" /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D "XDEBUG_FLD_COMPILE_LEVEL" /FR"$(INTDIR)\\" /Fo"$(INTDIR)\\" /Fd"$(INTDIR)\\" /FD /GZ /c 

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
BSC32_FLAGS=/nologo /o"$(OUTDIR)\engine.bsc" 
BSC32_SBRS= \
	"$(INTDIR)\utilities.sbr" \
	"$(INTDIR)\xapp_auto.sbr" \
	"$(INTDIR)\xapp_ctlg.sbr" \
	"$(INTDIR)\xapp_general.sbr" \
	"$(INTDIR)\xapp_live.sbr" \
	"$(INTDIR)\xapp_play.sbr" \
	"$(INTDIR)\xapp_push.sbr" \
	"$(INTDIR)\xapp_pvr.sbr" \
	"$(INTDIR)\xapp_rb.sbr" \
	"$(INTDIR)\xapp_rcm.sbr" \
	"$(INTDIR)\xapp_sched.sbr" \
	"$(INTDIR)\xapp_setup.sbr" \
	"$(INTDIR)\xapp_util.sbr" \
	"$(INTDIR)\xapp_xquota.sbr"

"$(OUTDIR)\engine.bsc" : "$(OUTDIR)" $(BSC32_SBRS)
    $(BSC32) @<<
  $(BSC32_FLAGS) $(BSC32_SBRS)
<<

LIB32=link.exe -lib
LIB32_FLAGS=/nologo /out:"$(OUTDIR)\engine.lib" 
LIB32_OBJS= \
	"$(INTDIR)\utilities.obj" \
	"$(INTDIR)\xapp_auto.obj" \
	"$(INTDIR)\xapp_ctlg.obj" \
	"$(INTDIR)\xapp_general.obj" \
	"$(INTDIR)\xapp_live.obj" \
	"$(INTDIR)\xapp_play.obj" \
	"$(INTDIR)\xapp_push.obj" \
	"$(INTDIR)\xapp_pvr.obj" \
	"$(INTDIR)\xapp_rb.obj" \
	"$(INTDIR)\xapp_rcm.obj" \
	"$(INTDIR)\xapp_sched.obj" \
	"$(INTDIR)\xapp_setup.obj" \
	"$(INTDIR)\xapp_util.obj" \
	"$(INTDIR)\xapp_xquota.obj"

"$(OUTDIR)\engine.lib" : "$(OUTDIR)" $(DEF_FILE) $(LIB32_OBJS)
    $(LIB32) @<<
  $(LIB32_FLAGS) $(DEF_FLAGS) $(LIB32_OBJS)
<<

!ENDIF 


!IF "$(NO_EXTERNAL_DEPS)" != "1"
!IF EXISTS("engine.dep")
!INCLUDE "engine.dep"
!ELSE 
!MESSAGE Warning: cannot find "engine.dep"
!ENDIF 
!ENDIF 


!IF "$(CFG)" == "engine - Win32 PVOD" || "$(CFG)" == "engine - Win32 PVOD FOXTEL"
SOURCE=.\src\utilities.c

"$(INTDIR)\utilities.obj"	"$(INTDIR)\utilities.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\xapp_auto.c

"$(INTDIR)\xapp_auto.obj"	"$(INTDIR)\xapp_auto.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\xapp_ctlg.c

"$(INTDIR)\xapp_ctlg.obj"	"$(INTDIR)\xapp_ctlg.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\xapp_general.c

"$(INTDIR)\xapp_general.obj"	"$(INTDIR)\xapp_general.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\xapp_live.c

"$(INTDIR)\xapp_live.obj"	"$(INTDIR)\xapp_live.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\xapp_play.c

"$(INTDIR)\xapp_play.obj"	"$(INTDIR)\xapp_play.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\xapp_push.c

"$(INTDIR)\xapp_push.obj"	"$(INTDIR)\xapp_push.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\xapp_pvr.c

"$(INTDIR)\xapp_pvr.obj"	"$(INTDIR)\xapp_pvr.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\xapp_rb.c

"$(INTDIR)\xapp_rb.obj"	"$(INTDIR)\xapp_rb.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\xapp_rcm.c

"$(INTDIR)\xapp_rcm.obj"	"$(INTDIR)\xapp_rcm.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\xapp_sched.c

"$(INTDIR)\xapp_sched.obj"	"$(INTDIR)\xapp_sched.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\xapp_setup.c

"$(INTDIR)\xapp_setup.obj"	"$(INTDIR)\xapp_setup.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\xapp_util.c

"$(INTDIR)\xapp_util.obj"	"$(INTDIR)\xapp_util.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\xapp_xquota.c

"$(INTDIR)\xapp_xquota.obj"	"$(INTDIR)\xapp_xquota.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)



!ENDIF 

