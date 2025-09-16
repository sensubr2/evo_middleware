# Microsoft Developer Studio Generated NMAKE File, Based on pc_osglue.dsp
!IF "$(CFG)" == ""
CFG=pc_osglue - Win32 PVOD FOXTEL
!MESSAGE No configuration specified. Defaulting to pc_osglue - Win32 PVOD FOXTEL.
!ENDIF 

!IF "$(CFG)" != "pc_osglue - Win32 PVOD" && "$(CFG)" != "pc_osglue - Win32 PVOD FOXTEL"
!MESSAGE Invalid configuration "$(CFG)" specified.
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "pc_osglue.mak" CFG="pc_osglue - Win32 PVOD FOXTEL"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "pc_osglue - Win32 PVOD" (based on "Win32 (x86) Static Library")
!MESSAGE "pc_osglue - Win32 PVOD FOXTEL" (based on "Win32 (x86) Static Library")
!MESSAGE 
!ERROR An invalid configuration is specified.
!ENDIF 

!IF "$(OS)" == "Windows_NT"
NULL=
!ELSE 
NULL=nul
!ENDIF 

!IF  "$(CFG)" == "pc_osglue - Win32 PVOD"

OUTDIR=.\pc_osglue___Win32_PVOD
INTDIR=.\pc_osglue___Win32_PVOD
# Begin Custom Macros
OutDir=.\pc_osglue___Win32_PVOD
# End Custom Macros

ALL : "$(OUTDIR)\pc_osglue.lib"


CLEAN :
	-@erase "$(INTDIR)\mem_man.obj"
	-@erase "$(INTDIR)\portwin.obj"
	-@erase "$(INTDIR)\vc60.idb"
	-@erase "$(INTDIR)\vc60.pdb"
	-@erase "$(OUTDIR)\pc_osglue.lib"

"$(OUTDIR)" :
    if not exist "$(OUTDIR)/$(NULL)" mkdir "$(OUTDIR)"

CPP=cl.exe
CPP_PROJ=/nologo /MLd /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\..\..\inc" /I "..\..\inc" /I "..\..\pc_osglue\inc" /I "..\..\..\..\include" /I "..\..\..\..\..\opentv\include" /I "..\..\..\xrpc\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /Fo"$(INTDIR)\\" /Fd"$(INTDIR)\\" /FD /GZ /c 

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
BSC32_FLAGS=/nologo /o"$(OUTDIR)\pc_osglue.bsc" 
BSC32_SBRS= \
	
LIB32=link.exe -lib
LIB32_FLAGS=/nologo /out:"$(OUTDIR)\pc_osglue.lib" 
LIB32_OBJS= \
	"$(INTDIR)\mem_man.obj" \
	"$(INTDIR)\portwin.obj"

"$(OUTDIR)\pc_osglue.lib" : "$(OUTDIR)" $(DEF_FILE) $(LIB32_OBJS)
    $(LIB32) @<<
  $(LIB32_FLAGS) $(DEF_FLAGS) $(LIB32_OBJS)
<<

!ELSEIF  "$(CFG)" == "pc_osglue - Win32 PVOD FOXTEL"

OUTDIR=.\pc_osglue___Win32_PVOD_FOXTEL
INTDIR=.\pc_osglue___Win32_PVOD_FOXTEL
# Begin Custom Macros
OutDir=.\pc_osglue___Win32_PVOD_FOXTEL
# End Custom Macros

ALL : "$(OUTDIR)\pc_osglue.lib"


CLEAN :
	-@erase "$(INTDIR)\mem_man.obj"
	-@erase "$(INTDIR)\portwin.obj"
	-@erase "$(INTDIR)\vc60.idb"
	-@erase "$(INTDIR)\vc60.pdb"
	-@erase "$(OUTDIR)\pc_osglue.lib"

"$(OUTDIR)" :
    if not exist "$(OUTDIR)/$(NULL)" mkdir "$(OUTDIR)"

CPP=cl.exe
CPP_PROJ=/nologo /MLd /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\..\..\inc" /I "..\..\inc" /I "..\..\pc_osglue\inc" /I "..\..\..\..\include" /I "..\..\..\..\..\opentv\include" /I "..\..\..\xrpc\inc" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /Fo"$(INTDIR)\\" /Fd"$(INTDIR)\\" /FD /GZ /c 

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
BSC32_FLAGS=/nologo /o"$(OUTDIR)\pc_osglue.bsc" 
BSC32_SBRS= \
	
LIB32=link.exe -lib
LIB32_FLAGS=/nologo /out:"$(OUTDIR)\pc_osglue.lib" 
LIB32_OBJS= \
	"$(INTDIR)\mem_man.obj" \
	"$(INTDIR)\portwin.obj"

"$(OUTDIR)\pc_osglue.lib" : "$(OUTDIR)" $(DEF_FILE) $(LIB32_OBJS)
    $(LIB32) @<<
  $(LIB32_FLAGS) $(DEF_FLAGS) $(LIB32_OBJS)
<<

!ENDIF 


!IF "$(NO_EXTERNAL_DEPS)" != "1"
!IF EXISTS("pc_osglue.dep")
!INCLUDE "pc_osglue.dep"
!ELSE 
!MESSAGE Warning: cannot find "pc_osglue.dep"
!ENDIF 
!ENDIF 


!IF "$(CFG)" == "pc_osglue - Win32 PVOD" || "$(CFG)" == "pc_osglue - Win32 PVOD FOXTEL"
SOURCE=..\..\pc_osglue\src\mem_man.c

"$(INTDIR)\mem_man.obj" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=..\..\pc_osglue\src\portwin.c

"$(INTDIR)\portwin.obj" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)



!ENDIF 

