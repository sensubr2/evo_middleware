# Microsoft Developer Studio Generated NMAKE File, Based on xrpc.dsp
!IF "$(CFG)" == ""
CFG=xrpc - Win32 PVOD FOXTEL
!MESSAGE No configuration specified. Defaulting to xrpc - Win32 PVOD FOXTEL.
!ENDIF 

!IF "$(CFG)" != "xrpc - Win32 PVOD" && "$(CFG)" != "xrpc - Win32 PVOD FOXTEL"
!MESSAGE Invalid configuration "$(CFG)" specified.
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "xrpc.mak" CFG="xrpc - Win32 PVOD FOXTEL"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "xrpc - Win32 PVOD" (based on "Win32 (x86) Static Library")
!MESSAGE "xrpc - Win32 PVOD FOXTEL" (based on "Win32 (x86) Static Library")
!MESSAGE 
!ERROR An invalid configuration is specified.
!ENDIF 

!IF "$(OS)" == "Windows_NT"
NULL=
!ELSE 
NULL=nul
!ENDIF 

!IF  "$(CFG)" == "xrpc - Win32 PVOD"

OUTDIR=.\xrpc___Win32_PVOD
INTDIR=.\xrpc___Win32_PVOD
# Begin Custom Macros
OutDir=.\xrpc___Win32_PVOD
# End Custom Macros

ALL : "$(OUTDIR)\xrpc.lib" "$(OUTDIR)\xrpc.bsc"


CLEAN :
	-@erase "$(INTDIR)\vc60.idb"
	-@erase "$(INTDIR)\vc60.pdb"
	-@erase "$(INTDIR)\xloc_parser_stubs.obj"
	-@erase "$(INTDIR)\xloc_parser_stubs.sbr"
	-@erase "$(INTDIR)\XRPC_Files.obj"
	-@erase "$(INTDIR)\XRPC_Files.sbr"
	-@erase "$(OUTDIR)\xrpc.bsc"
	-@erase "$(OUTDIR)\xrpc.lib"

"$(OUTDIR)" :
    if not exist "$(OUTDIR)/$(NULL)" mkdir "$(OUTDIR)"

CPP=cl.exe
CPP_PROJ=/nologo /MLd /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\..\..\Xrpc\Xrpcgen\XRPCGEN_xapp_plus\general\src" /I "..\xrpc\sky\inc" /I "..\..\..\xrpc\Xrpcgen\XRPCGEN_xapp_plus\client\src" /I "..\..\..\Xrpc\Xrpcgen\XRPCGEN_xapp_plus\inc" /I "..\..\..\xremote_msg\inc" /I "..\..\Include" /I "..\..\..\inc" /I "..\..\..\xrpc\inc" /I "..\..\..\..\include" /I "..\..\..\xremotemsg\inc" /I "..\..\..\coreporting\opentv\inc" /I "..\..\..\coreporting\opentv\src" /I "..\..\..\pscser\inc" /I "..\..\..\..\..\opentv\include" /I "..\xrpc\sky\src" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XAPP_PROJECT_PVOD" /FR"$(INTDIR)\\" /Fo"$(INTDIR)\\" /Fd"$(INTDIR)\\" /FD /GZ /c 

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
BSC32_FLAGS=/nologo /o"$(OUTDIR)\xrpc.bsc" 
BSC32_SBRS= \
	"$(INTDIR)\xloc_parser_stubs.sbr" \
	"$(INTDIR)\XRPC_Files.sbr"

"$(OUTDIR)\xrpc.bsc" : "$(OUTDIR)" $(BSC32_SBRS)
    $(BSC32) @<<
  $(BSC32_FLAGS) $(BSC32_SBRS)
<<

LIB32=link.exe -lib
LIB32_FLAGS=/nologo /out:"$(OUTDIR)\xrpc.lib" 
LIB32_OBJS= \
	"$(INTDIR)\xloc_parser_stubs.obj" \
	"$(INTDIR)\XRPC_Files.obj"

"$(OUTDIR)\xrpc.lib" : "$(OUTDIR)" $(DEF_FILE) $(LIB32_OBJS)
    $(LIB32) @<<
  $(LIB32_FLAGS) $(DEF_FLAGS) $(LIB32_OBJS)
<<

!ELSEIF  "$(CFG)" == "xrpc - Win32 PVOD FOXTEL"

OUTDIR=.\xrpc___Win32_PVOD_FOXTEL
INTDIR=.\xrpc___Win32_PVOD_FOXTEL
# Begin Custom Macros
OutDir=.\xrpc___Win32_PVOD_FOXTEL
# End Custom Macros

ALL : "$(OUTDIR)\xrpc.lib" "$(OUTDIR)\xrpc.bsc"


CLEAN :
	-@erase "$(INTDIR)\vc60.idb"
	-@erase "$(INTDIR)\vc60.pdb"
	-@erase "$(INTDIR)\xloc_parser_stubs.obj"
	-@erase "$(INTDIR)\xloc_parser_stubs.sbr"
	-@erase "$(INTDIR)\XRPC_Files.obj"
	-@erase "$(INTDIR)\XRPC_Files.sbr"
	-@erase "$(OUTDIR)\xrpc.bsc"
	-@erase "$(OUTDIR)\xrpc.lib"

"$(OUTDIR)" :
    if not exist "$(OUTDIR)/$(NULL)" mkdir "$(OUTDIR)"

CPP=cl.exe
CPP_PROJ=/nologo /MLd /W3 /Gm /GX /ZI /Od /I "." /I ".\Inc" /I "..\Inc" /I "..\..\..\Xrpc\Xrpcgen\XRPCGEN_xapp_foxtel\general\src" /I "..\xrpc\foxtel\inc" /I "..\..\..\xrpc\Xrpcgen\XRPCGEN_xapp_foxtel\client\src" /I "..\..\..\Xrpc\Xrpcgen\XRPCGEN_xapp_foxtel\inc" /I "..\..\..\xremote_msg\inc" /I "..\..\Include" /I "..\..\..\inc" /I "..\..\..\xrpc\inc" /I "..\..\..\..\include" /I "..\..\..\xremotemsg\inc" /I "..\..\..\coreporting\opentv\inc" /I "..\..\..\coreporting\opentv\src" /I "..\..\..\pscser\inc" /I "..\..\..\..\..\opentv\include" /I "..\xrpc\foxtel\src" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XAPP_PROJECT_PVOD" /FR"$(INTDIR)\\" /Fo"$(INTDIR)\\" /Fd"$(INTDIR)\\" /FD /GZ /c 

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
BSC32_FLAGS=/nologo /o"$(OUTDIR)\xrpc.bsc" 
BSC32_SBRS= \
	"$(INTDIR)\xloc_parser_stubs.sbr" \
	"$(INTDIR)\XRPC_Files.sbr"

"$(OUTDIR)\xrpc.bsc" : "$(OUTDIR)" $(BSC32_SBRS)
    $(BSC32) @<<
  $(BSC32_FLAGS) $(BSC32_SBRS)
<<

LIB32=link.exe -lib
LIB32_FLAGS=/nologo /out:"$(OUTDIR)\xrpc.lib" 
LIB32_OBJS= \
	"$(INTDIR)\xloc_parser_stubs.obj" \
	"$(INTDIR)\XRPC_Files.obj"

"$(OUTDIR)\xrpc.lib" : "$(OUTDIR)" $(DEF_FILE) $(LIB32_OBJS)
    $(LIB32) @<<
  $(LIB32_FLAGS) $(DEF_FLAGS) $(LIB32_OBJS)
<<

!ENDIF 


!IF "$(NO_EXTERNAL_DEPS)" != "1"
!IF EXISTS("xrpc.dep")
!INCLUDE "xrpc.dep"
!ELSE 
!MESSAGE Warning: cannot find "xrpc.dep"
!ENDIF 
!ENDIF 


!IF "$(CFG)" == "xrpc - Win32 PVOD" || "$(CFG)" == "xrpc - Win32 PVOD FOXTEL"
SOURCE=..\xrpc\src\xloc_parser_stubs.c

"$(INTDIR)\xloc_parser_stubs.obj"	"$(INTDIR)\xloc_parser_stubs.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=..\xrpc\src\XRPC_Files.c

"$(INTDIR)\XRPC_Files.obj"	"$(INTDIR)\XRPC_Files.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)



!ENDIF 

