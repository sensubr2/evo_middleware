# Microsoft Developer Studio Generated NMAKE File, Based on scripts.dsp
!IF "$(CFG)" == ""
CFG=scripts - Win32 PVOD FOXTEL
!MESSAGE No configuration specified. Defaulting to scripts - Win32 PVOD FOXTEL.
!ENDIF 

!IF "$(CFG)" != "scripts - Win32 PVOD" && "$(CFG)" != "scripts - Win32 PVOD FOXTEL"
!MESSAGE Invalid configuration "$(CFG)" specified.
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "scripts.mak" CFG="scripts - Win32 PVOD FOXTEL"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "scripts - Win32 PVOD" (based on "Win32 (x86) Static Library")
!MESSAGE "scripts - Win32 PVOD FOXTEL" (based on "Win32 (x86) Static Library")
!MESSAGE 
!ERROR An invalid configuration is specified.
!ENDIF 

!IF "$(OS)" == "Windows_NT"
NULL=
!ELSE 
NULL=nul
!ENDIF 

!IF  "$(CFG)" == "scripts - Win32 PVOD"

OUTDIR=.\scripts___Win32_PVOD
INTDIR=.\scripts___Win32_PVOD
# Begin Custom Macros
OutDir=.\scripts___Win32_PVOD
# End Custom Macros

ALL : "$(OUTDIR)\scripts.lib" "$(OUTDIR)\scripts.bsc"


CLEAN :
	-@erase "$(INTDIR)\scripts_services.obj"
	-@erase "$(INTDIR)\scripts_services.sbr"
	-@erase "$(INTDIR)\scripts_xapp.obj"
	-@erase "$(INTDIR)\scripts_xapp.sbr"
	-@erase "$(INTDIR)\vc60.idb"
	-@erase "$(INTDIR)\vc60.pdb"
	-@erase "$(OUTDIR)\scripts.bsc"
	-@erase "$(OUTDIR)\scripts.lib"

"$(OUTDIR)" :
    if not exist "$(OUTDIR)/$(NULL)" mkdir "$(OUTDIR)"

CPP=cl.exe
CPP_PROJ=/nologo /MLd /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\xrpc\inc" /I "..\xprc\sky\inc" /I "..\..\..\inc" /I "..\..\..\xrpc\general\inc" /I "..\xrpc\sky\inc" /I "..\..\..\..\include" /I "..\engine\inc" /I "..\middleware\inc" /I "..\gui\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /FR"$(INTDIR)\\" /Fo"$(INTDIR)\\" /Fd"$(INTDIR)\\" /FD /GZ /c 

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
BSC32_FLAGS=/nologo /o"$(OUTDIR)\scripts.bsc" 
BSC32_SBRS= \
	"$(INTDIR)\scripts_services.sbr" \
	"$(INTDIR)\scripts_xapp.sbr"

"$(OUTDIR)\scripts.bsc" : "$(OUTDIR)" $(BSC32_SBRS)
    $(BSC32) @<<
  $(BSC32_FLAGS) $(BSC32_SBRS)
<<

LIB32=link.exe -lib
LIB32_FLAGS=/nologo /out:"$(OUTDIR)\scripts.lib" 
LIB32_OBJS= \
	"$(INTDIR)\scripts_services.obj" \
	"$(INTDIR)\scripts_xapp.obj"

"$(OUTDIR)\scripts.lib" : "$(OUTDIR)" $(DEF_FILE) $(LIB32_OBJS)
    $(LIB32) @<<
  $(LIB32_FLAGS) $(DEF_FLAGS) $(LIB32_OBJS)
<<

!ELSEIF  "$(CFG)" == "scripts - Win32 PVOD FOXTEL"

OUTDIR=.\scripts___Win32_PVOD_FOXTEL
INTDIR=.\scripts___Win32_PVOD_FOXTEL
# Begin Custom Macros
OutDir=.\scripts___Win32_PVOD_FOXTEL
# End Custom Macros

ALL : "$(OUTDIR)\scripts.lib" "$(OUTDIR)\scripts.bsc"


CLEAN :
	-@erase "$(INTDIR)\scripts_services.obj"
	-@erase "$(INTDIR)\scripts_services.sbr"
	-@erase "$(INTDIR)\scripts_xapp.obj"
	-@erase "$(INTDIR)\scripts_xapp.sbr"
	-@erase "$(INTDIR)\vc60.idb"
	-@erase "$(INTDIR)\vc60.pdb"
	-@erase "$(OUTDIR)\scripts.bsc"
	-@erase "$(OUTDIR)\scripts.lib"

"$(OUTDIR)" :
    if not exist "$(OUTDIR)/$(NULL)" mkdir "$(OUTDIR)"

CPP=cl.exe
CPP_PROJ=/nologo /MLd /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\xrpc\inc" /I "..\xprc\foxtel\inc" /I "..\..\..\inc" /I "..\..\..\xrpc\general\inc" /I "..\xrpc\foxtel\inc" /I "..\..\..\..\include" /I "..\engine\inc" /I "..\middleware\inc" /I "..\gui\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /FR"$(INTDIR)\\" /Fo"$(INTDIR)\\" /Fd"$(INTDIR)\\" /FD /GZ /c 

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
BSC32_FLAGS=/nologo /o"$(OUTDIR)\scripts.bsc" 
BSC32_SBRS= \
	"$(INTDIR)\scripts_services.sbr" \
	"$(INTDIR)\scripts_xapp.sbr"

"$(OUTDIR)\scripts.bsc" : "$(OUTDIR)" $(BSC32_SBRS)
    $(BSC32) @<<
  $(BSC32_FLAGS) $(BSC32_SBRS)
<<

LIB32=link.exe -lib
LIB32_FLAGS=/nologo /out:"$(OUTDIR)\scripts.lib" 
LIB32_OBJS= \
	"$(INTDIR)\scripts_services.obj" \
	"$(INTDIR)\scripts_xapp.obj"

"$(OUTDIR)\scripts.lib" : "$(OUTDIR)" $(DEF_FILE) $(LIB32_OBJS)
    $(LIB32) @<<
  $(LIB32_FLAGS) $(DEF_FLAGS) $(LIB32_OBJS)
<<

!ENDIF 


!IF "$(NO_EXTERNAL_DEPS)" != "1"
!IF EXISTS("scripts.dep")
!INCLUDE "scripts.dep"
!ELSE 
!MESSAGE Warning: cannot find "scripts.dep"
!ENDIF 
!ENDIF 


!IF "$(CFG)" == "scripts - Win32 PVOD" || "$(CFG)" == "scripts - Win32 PVOD FOXTEL"
SOURCE=.\src\scripts_services.c

"$(INTDIR)\scripts_services.obj"	"$(INTDIR)\scripts_services.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\scripts_xapp.c

"$(INTDIR)\scripts_xapp.obj"	"$(INTDIR)\scripts_xapp.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)



!ENDIF 

