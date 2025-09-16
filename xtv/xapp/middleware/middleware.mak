# Microsoft Developer Studio Generated NMAKE File, Based on middleware.dsp
!IF "$(CFG)" == ""
CFG=middleware - Win32 PVOD FOXTEL
!MESSAGE No configuration specified. Defaulting to middleware - Win32 PVOD FOXTEL.
!ENDIF 

!IF "$(CFG)" != "middleware - Win32 PVOD" && "$(CFG)" != "middleware - Win32 PVOD FOXTEL"
!MESSAGE Invalid configuration "$(CFG)" specified.
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "middleware.mak" CFG="middleware - Win32 PVOD FOXTEL"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "middleware - Win32 PVOD" (based on "Win32 (x86) Static Library")
!MESSAGE "middleware - Win32 PVOD FOXTEL" (based on "Win32 (x86) Static Library")
!MESSAGE 
!ERROR An invalid configuration is specified.
!ENDIF 

!IF "$(OS)" == "Windows_NT"
NULL=
!ELSE 
NULL=nul
!ENDIF 

!IF  "$(CFG)" == "middleware - Win32 PVOD"

OUTDIR=.\middleware___Win32_PVOD
INTDIR=.\middleware___Win32_PVOD
# Begin Custom Macros
OutDir=.\middleware___Win32_PVOD
# End Custom Macros

ALL : "$(OUTDIR)\middleware.lib" "$(OUTDIR)\middleware.bsc"


CLEAN :
	-@erase "$(INTDIR)\Middleware.obj"
	-@erase "$(INTDIR)\Middleware.sbr"
	-@erase "$(INTDIR)\middleware_foxtel.obj"
	-@erase "$(INTDIR)\middleware_foxtel.sbr"
	-@erase "$(INTDIR)\TVCoreWrapper.obj"
	-@erase "$(INTDIR)\TVCoreWrapper.sbr"
	-@erase "$(INTDIR)\vc60.idb"
	-@erase "$(INTDIR)\vc60.pdb"
	-@erase "$(OUTDIR)\middleware.bsc"
	-@erase "$(OUTDIR)\middleware.lib"

"$(OUTDIR)" :
    if not exist "$(OUTDIR)/$(NULL)" mkdir "$(OUTDIR)"

CPP=cl.exe
CPP_PROJ=/nologo /MLd /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\XRPC\inc" /I "..\XRPC\sky\inc" /I "..\..\..\inc" /I "..\..\..\xrpc\general\inc" /I "..\xrpc\sky\inc" /I "..\..\..\xremotemsg\inc" /I "..\..\..\..\include" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /FR"$(INTDIR)\\" /Fo"$(INTDIR)\\" /Fd"$(INTDIR)\\" /FD /GZ /c 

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
BSC32_FLAGS=/nologo /o"$(OUTDIR)\middleware.bsc" 
BSC32_SBRS= \
	"$(INTDIR)\Middleware.sbr" \
	"$(INTDIR)\middleware_foxtel.sbr" \
	"$(INTDIR)\TVCoreWrapper.sbr"

"$(OUTDIR)\middleware.bsc" : "$(OUTDIR)" $(BSC32_SBRS)
    $(BSC32) @<<
  $(BSC32_FLAGS) $(BSC32_SBRS)
<<

LIB32=link.exe -lib
LIB32_FLAGS=/nologo /out:"$(OUTDIR)\middleware.lib" 
LIB32_OBJS= \
	"$(INTDIR)\Middleware.obj" \
	"$(INTDIR)\middleware_foxtel.obj" \
	"$(INTDIR)\TVCoreWrapper.obj"

"$(OUTDIR)\middleware.lib" : "$(OUTDIR)" $(DEF_FILE) $(LIB32_OBJS)
    $(LIB32) @<<
  $(LIB32_FLAGS) $(DEF_FLAGS) $(LIB32_OBJS)
<<

!ELSEIF  "$(CFG)" == "middleware - Win32 PVOD FOXTEL"

OUTDIR=.\middleware___Win32_PVOD_FOXTEL
INTDIR=.\middleware___Win32_PVOD_FOXTEL
# Begin Custom Macros
OutDir=.\middleware___Win32_PVOD_FOXTEL
# End Custom Macros

ALL : "$(OUTDIR)\middleware.lib" "$(OUTDIR)\middleware.bsc"


CLEAN :
	-@erase "$(INTDIR)\Middleware.obj"
	-@erase "$(INTDIR)\Middleware.sbr"
	-@erase "$(INTDIR)\middleware_foxtel.obj"
	-@erase "$(INTDIR)\middleware_foxtel.sbr"
	-@erase "$(INTDIR)\TVCoreWrapper.obj"
	-@erase "$(INTDIR)\TVCoreWrapper.sbr"
	-@erase "$(INTDIR)\vc60.idb"
	-@erase "$(INTDIR)\vc60.pdb"
	-@erase "$(OUTDIR)\middleware.bsc"
	-@erase "$(OUTDIR)\middleware.lib"

"$(OUTDIR)" :
    if not exist "$(OUTDIR)/$(NULL)" mkdir "$(OUTDIR)"

CPP=cl.exe
CPP_PROJ=/nologo /MLd /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\XRPC\inc" /I "..\XRPC\foxtel\inc" /I "..\..\..\inc" /I "..\..\..\xrpc\general\inc" /I "..\xrpc\foxtel\inc" /I "..\..\..\xremotemsg\inc" /I "..\..\..\..\include" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_FOXTEL" /FR"$(INTDIR)\\" /Fo"$(INTDIR)\\" /Fd"$(INTDIR)\\" /FD /GZ /c 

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
BSC32_FLAGS=/nologo /o"$(OUTDIR)\middleware.bsc" 
BSC32_SBRS= \
	"$(INTDIR)\Middleware.sbr" \
	"$(INTDIR)\middleware_foxtel.sbr" \
	"$(INTDIR)\TVCoreWrapper.sbr"

"$(OUTDIR)\middleware.bsc" : "$(OUTDIR)" $(BSC32_SBRS)
    $(BSC32) @<<
  $(BSC32_FLAGS) $(BSC32_SBRS)
<<

LIB32=link.exe -lib
LIB32_FLAGS=/nologo /out:"$(OUTDIR)\middleware.lib" 
LIB32_OBJS= \
	"$(INTDIR)\Middleware.obj" \
	"$(INTDIR)\middleware_foxtel.obj" \
	"$(INTDIR)\TVCoreWrapper.obj"

"$(OUTDIR)\middleware.lib" : "$(OUTDIR)" $(DEF_FILE) $(LIB32_OBJS)
    $(LIB32) @<<
  $(LIB32_FLAGS) $(DEF_FLAGS) $(LIB32_OBJS)
<<

!ENDIF 


!IF "$(NO_EXTERNAL_DEPS)" != "1"
!IF EXISTS("middleware.dep")
!INCLUDE "middleware.dep"
!ELSE 
!MESSAGE Warning: cannot find "middleware.dep"
!ENDIF 
!ENDIF 


!IF "$(CFG)" == "middleware - Win32 PVOD" || "$(CFG)" == "middleware - Win32 PVOD FOXTEL"
SOURCE=.\Src\Middleware.c

"$(INTDIR)\Middleware.obj"	"$(INTDIR)\Middleware.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\middleware_foxtel.c

"$(INTDIR)\middleware_foxtel.obj"	"$(INTDIR)\middleware_foxtel.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\Src\TVCoreWrapper.c

"$(INTDIR)\TVCoreWrapper.obj"	"$(INTDIR)\TVCoreWrapper.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)



!ENDIF 

