# Microsoft Developer Studio Generated NMAKE File, Based on gui.dsp
!IF "$(CFG)" == ""
CFG=gui - Win32 PVOD FOXTEL
!MESSAGE No configuration specified. Defaulting to gui - Win32 PVOD FOXTEL.
!ENDIF 

!IF "$(CFG)" != "gui - Win32 PVOD" && "$(CFG)" != "gui - Win32 PVOD FOXTEL"
!MESSAGE Invalid configuration "$(CFG)" specified.
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "gui.mak" CFG="gui - Win32 PVOD FOXTEL"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "gui - Win32 PVOD" (based on "Win32 (x86) Application")
!MESSAGE "gui - Win32 PVOD FOXTEL" (based on "Win32 (x86) Application")
!MESSAGE 
!ERROR An invalid configuration is specified.
!ENDIF 

!IF "$(OS)" == "Windows_NT"
NULL=
!ELSE 
NULL=nul
!ENDIF 

!IF  "$(CFG)" == "gui - Win32 PVOD"

OUTDIR=.\gui___Win32_PVOD
INTDIR=.\gui___Win32_PVOD
# Begin Custom Macros
OutDir=.\gui___Win32_PVOD
# End Custom Macros

!IF "$(RECURSE)" == "0" 

ALL : "..\Libraries\xapp.exe" "$(OUTDIR)\gui.pch" "$(OUTDIR)\gui.bsc"

!ELSE 

ALL : "xremote_msg - Win32 PVOD" "pc_osglue - Win32 PVOD" "middleware - Win32 PVOD" "xrpc - Win32 PVOD" "scripts - Win32 PVOD" "engine - Win32 PVOD" "..\Libraries\xapp.exe" "$(OUTDIR)\gui.pch" "$(OUTDIR)\gui.bsc"

!ENDIF 

!IF "$(RECURSE)" == "1" 
CLEAN :"engine - Win32 PVODCLEAN" "scripts - Win32 PVODCLEAN" "xrpc - Win32 PVODCLEAN" "middleware - Win32 PVODCLEAN" "pc_osglue - Win32 PVODCLEAN" "xremote_msg - Win32 PVODCLEAN" 
!ELSE 
CLEAN :
!ENDIF 
	-@erase "$(INTDIR)\add_crid.obj"
	-@erase "$(INTDIR)\add_crid.sbr"
	-@erase "$(INTDIR)\catalog_page.obj"
	-@erase "$(INTDIR)\catalog_page.sbr"
	-@erase "$(INTDIR)\catalog_props_list.obj"
	-@erase "$(INTDIR)\catalog_props_list.sbr"
	-@erase "$(INTDIR)\color_edit.obj"
	-@erase "$(INTDIR)\color_edit.sbr"
	-@erase "$(INTDIR)\color_static_st.obj"
	-@erase "$(INTDIR)\color_static_st.sbr"
	-@erase "$(INTDIR)\com_port.obj"
	-@erase "$(INTDIR)\com_port.sbr"
	-@erase "$(INTDIR)\conflict_dlg.obj"
	-@erase "$(INTDIR)\conflict_dlg.sbr"
	-@erase "$(INTDIR)\delete_confirm.obj"
	-@erase "$(INTDIR)\delete_confirm.sbr"
	-@erase "$(INTDIR)\edit_crids.obj"
	-@erase "$(INTDIR)\edit_crids.sbr"
	-@erase "$(INTDIR)\event_data.obj"
	-@erase "$(INTDIR)\event_data.sbr"
	-@erase "$(INTDIR)\event_display_page.obj"
	-@erase "$(INTDIR)\event_display_page.sbr"
	-@erase "$(INTDIR)\gui.pch"
	-@erase "$(INTDIR)\hscroll_list_box.obj"
	-@erase "$(INTDIR)\hscroll_list_box.sbr"
	-@erase "$(INTDIR)\init_signup_crids.obj"
	-@erase "$(INTDIR)\init_signup_crids.sbr"
	-@erase "$(INTDIR)\log.obj"
	-@erase "$(INTDIR)\log.sbr"
	-@erase "$(INTDIR)\manual_recording.obj"
	-@erase "$(INTDIR)\manual_recording.sbr"
	-@erase "$(INTDIR)\mylist_ctrl.obj"
	-@erase "$(INTDIR)\mylist_ctrl.sbr"
	-@erase "$(INTDIR)\notify.obj"
	-@erase "$(INTDIR)\notify.sbr"
	-@erase "$(INTDIR)\props_parser.obj"
	-@erase "$(INTDIR)\props_parser.sbr"
	-@erase "$(INTDIR)\pvr_functions.obj"
	-@erase "$(INTDIR)\pvr_functions.sbr"
	-@erase "$(INTDIR)\quota.obj"
	-@erase "$(INTDIR)\quota.sbr"
	-@erase "$(INTDIR)\rb_info.obj"
	-@erase "$(INTDIR)\rb_info.sbr"
	-@erase "$(INTDIR)\RB_OSD.obj"
	-@erase "$(INTDIR)\RB_OSD.sbr"
	-@erase "$(INTDIR)\sched_page.obj"
	-@erase "$(INTDIR)\sched_page.sbr"
	-@erase "$(INTDIR)\script_config.obj"
	-@erase "$(INTDIR)\script_config.sbr"
	-@erase "$(INTDIR)\scripts.obj"
	-@erase "$(INTDIR)\scripts.sbr"
	-@erase "$(INTDIR)\segmentation.obj"
	-@erase "$(INTDIR)\segmentation.sbr"
	-@erase "$(INTDIR)\setup.obj"
	-@erase "$(INTDIR)\setup.sbr"
	-@erase "$(INTDIR)\signup_add_dlg.obj"
	-@erase "$(INTDIR)\signup_add_dlg.sbr"
	-@erase "$(INTDIR)\signup_check_secondary_props_dlg.obj"
	-@erase "$(INTDIR)\signup_check_secondary_props_dlg.sbr"
	-@erase "$(INTDIR)\signup_crid_list.obj"
	-@erase "$(INTDIR)\signup_crid_list.sbr"
	-@erase "$(INTDIR)\signup_hdr_props.obj"
	-@erase "$(INTDIR)\signup_hdr_props.sbr"
	-@erase "$(INTDIR)\signup_update_dlg.obj"
	-@erase "$(INTDIR)\signup_update_dlg.sbr"
	-@erase "$(INTDIR)\StdAfx.obj"
	-@erase "$(INTDIR)\StdAfx.sbr"
	-@erase "$(INTDIR)\testappl.obj"
	-@erase "$(INTDIR)\testAppl.res"
	-@erase "$(INTDIR)\testappl.sbr"
	-@erase "$(INTDIR)\testappl_dlg.obj"
	-@erase "$(INTDIR)\testappl_dlg.sbr"
	-@erase "$(INTDIR)\tuning_options.obj"
	-@erase "$(INTDIR)\tuning_options.sbr"
	-@erase "$(INTDIR)\vc60.idb"
	-@erase "$(INTDIR)\vc60.pdb"
	-@erase "$(INTDIR)\x37apis.obj"
	-@erase "$(INTDIR)\x37apis.sbr"
	-@erase "$(INTDIR)\x37props.obj"
	-@erase "$(INTDIR)\x37props.sbr"
	-@erase "$(INTDIR)\xapp_live.obj"
	-@erase "$(INTDIR)\xapp_live.sbr"
	-@erase "$(INTDIR)\xpush_page.obj"
	-@erase "$(INTDIR)\xpush_page.sbr"
	-@erase "$(OUTDIR)\gui.bsc"
	-@erase "$(OUTDIR)\xapp.pdb"
	-@erase "..\Libraries\xapp.exe"
	-@erase "..\Libraries\xapp.ilk"

"$(OUTDIR)" :
    if not exist "$(OUTDIR)/$(NULL)" mkdir "$(OUTDIR)"

CPP=cl.exe
CPP_PROJ=/nologo /MDd /W3 /Gm /GX /ZI /Od /I ".\\" /I ".\Inc" /I "..\Inc" /I "..\xrpc\sky\inc" /I ".\x37_apis\src" /I ".\x37_apis\inc" /I ".\x37_props\src" /I ".\x37_props\inc" /I "..\..\..\xremote_msg\inc" /I "..\middleware\inc" /I "..\xrpc\inc" /I "..\..\..\inc" /I "..\..\..\pscser\inc" /I "..\..\..\..\include" /I "..\..\..\xrpc\inc" /I "..\..\..\coreporting\opentv\inc" /I "..\engine\inc" /I "..\scripts\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_AFXDLL" /D "_MBCS" /D "WIN32_NO_STATUS" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XAPP_PROJECT_PVOD" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D "XAPP_PROJECT_USE_RCM" /FR"$(INTDIR)\\" /Fo"$(INTDIR)\\" /Fd"$(INTDIR)\\" /FD /GZ /c 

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

MTL=midl.exe
MTL_PROJ=/nologo /D "_DEBUG" /mktyplib203 /win32 
RSC=rc.exe
RSC_PROJ=/l 0x409 /fo"$(INTDIR)\testAppl.res" /d "_DEBUG" /d "_AFXDLL" 
BSC32=bscmake.exe
BSC32_FLAGS=/nologo /o"$(OUTDIR)\gui.bsc" 
BSC32_SBRS= \
	"$(INTDIR)\add_crid.sbr" \
	"$(INTDIR)\catalog_page.sbr" \
	"$(INTDIR)\catalog_props_list.sbr" \
	"$(INTDIR)\color_edit.sbr" \
	"$(INTDIR)\color_static_st.sbr" \
	"$(INTDIR)\com_port.sbr" \
	"$(INTDIR)\conflict_dlg.sbr" \
	"$(INTDIR)\delete_confirm.sbr" \
	"$(INTDIR)\edit_crids.sbr" \
	"$(INTDIR)\event_data.sbr" \
	"$(INTDIR)\event_display_page.sbr" \
	"$(INTDIR)\hscroll_list_box.sbr" \
	"$(INTDIR)\init_signup_crids.sbr" \
	"$(INTDIR)\log.sbr" \
	"$(INTDIR)\manual_recording.sbr" \
	"$(INTDIR)\mylist_ctrl.sbr" \
	"$(INTDIR)\notify.sbr" \
	"$(INTDIR)\props_parser.sbr" \
	"$(INTDIR)\pvr_functions.sbr" \
	"$(INTDIR)\quota.sbr" \
	"$(INTDIR)\rb_info.sbr" \
	"$(INTDIR)\RB_OSD.sbr" \
	"$(INTDIR)\sched_page.sbr" \
	"$(INTDIR)\script_config.sbr" \
	"$(INTDIR)\scripts.sbr" \
	"$(INTDIR)\segmentation.sbr" \
	"$(INTDIR)\setup.sbr" \
	"$(INTDIR)\signup_add_dlg.sbr" \
	"$(INTDIR)\signup_check_secondary_props_dlg.sbr" \
	"$(INTDIR)\signup_crid_list.sbr" \
	"$(INTDIR)\signup_hdr_props.sbr" \
	"$(INTDIR)\signup_update_dlg.sbr" \
	"$(INTDIR)\StdAfx.sbr" \
	"$(INTDIR)\testappl.sbr" \
	"$(INTDIR)\testappl_dlg.sbr" \
	"$(INTDIR)\tuning_options.sbr" \
	"$(INTDIR)\x37apis.sbr" \
	"$(INTDIR)\x37props.sbr" \
	"$(INTDIR)\xapp_live.sbr" \
	"$(INTDIR)\xpush_page.sbr"

"$(OUTDIR)\gui.bsc" : "$(OUTDIR)" $(BSC32_SBRS)
    $(BSC32) @<<
  $(BSC32_FLAGS) $(BSC32_SBRS)
<<

LINK32=link.exe
LINK32_FLAGS=DBNLmsgs.lib /nologo /subsystem:windows /incremental:yes /pdb:"$(OUTDIR)\xapp.pdb" /debug /machine:I386 /out:"..\Libraries/xapp.exe" /pdbtype:sept /libpath:"..\log_tool" 
LINK32_OBJS= \
	"$(INTDIR)\add_crid.obj" \
	"$(INTDIR)\catalog_page.obj" \
	"$(INTDIR)\catalog_props_list.obj" \
	"$(INTDIR)\color_edit.obj" \
	"$(INTDIR)\color_static_st.obj" \
	"$(INTDIR)\com_port.obj" \
	"$(INTDIR)\conflict_dlg.obj" \
	"$(INTDIR)\delete_confirm.obj" \
	"$(INTDIR)\edit_crids.obj" \
	"$(INTDIR)\event_data.obj" \
	"$(INTDIR)\event_display_page.obj" \
	"$(INTDIR)\hscroll_list_box.obj" \
	"$(INTDIR)\init_signup_crids.obj" \
	"$(INTDIR)\log.obj" \
	"$(INTDIR)\manual_recording.obj" \
	"$(INTDIR)\mylist_ctrl.obj" \
	"$(INTDIR)\notify.obj" \
	"$(INTDIR)\props_parser.obj" \
	"$(INTDIR)\pvr_functions.obj" \
	"$(INTDIR)\quota.obj" \
	"$(INTDIR)\rb_info.obj" \
	"$(INTDIR)\RB_OSD.obj" \
	"$(INTDIR)\sched_page.obj" \
	"$(INTDIR)\script_config.obj" \
	"$(INTDIR)\scripts.obj" \
	"$(INTDIR)\segmentation.obj" \
	"$(INTDIR)\setup.obj" \
	"$(INTDIR)\signup_add_dlg.obj" \
	"$(INTDIR)\signup_check_secondary_props_dlg.obj" \
	"$(INTDIR)\signup_crid_list.obj" \
	"$(INTDIR)\signup_hdr_props.obj" \
	"$(INTDIR)\signup_update_dlg.obj" \
	"$(INTDIR)\StdAfx.obj" \
	"$(INTDIR)\testappl.obj" \
	"$(INTDIR)\testappl_dlg.obj" \
	"$(INTDIR)\tuning_options.obj" \
	"$(INTDIR)\x37apis.obj" \
	"$(INTDIR)\x37props.obj" \
	"$(INTDIR)\xapp_live.obj" \
	"$(INTDIR)\xpush_page.obj" \
	"$(INTDIR)\testAppl.res" \
	"..\engine\engine___Win32_PVOD\engine.lib" \
	"..\scripts\scripts___Win32_PVOD\scripts.lib" \
	"..\exprojects\xrpc___Win32_PVOD\xrpc.lib" \
	"..\middleware\middleware___Win32_PVOD\middleware.lib" \
	"..\EXProjects\pc_osglue___Win32_PVOD\pc_osglue.lib" \
	"..\exprojects\xremote_msg___Win32_PVOD\xremote_msg.lib"

"..\Libraries\xapp.exe" : "$(OUTDIR)" $(DEF_FILE) $(LINK32_OBJS)
    $(LINK32) @<<
  $(LINK32_FLAGS) $(LINK32_OBJS)
<<

!ELSEIF  "$(CFG)" == "gui - Win32 PVOD FOXTEL"

OUTDIR=.\gui___Win32_PVOD_FOXTEL
INTDIR=.\gui___Win32_PVOD_FOXTEL
# Begin Custom Macros
OutDir=.\gui___Win32_PVOD_FOXTEL
# End Custom Macros

!IF "$(RECURSE)" == "0" 

ALL : "..\Libraries\xapp.exe" "$(OUTDIR)\gui.pch" "$(OUTDIR)\gui.bsc"

!ELSE 

ALL : "xremote_msg - Win32 PVOD FOXTEL" "pc_osglue - Win32 PVOD FOXTEL" "middleware - Win32 PVOD FOXTEL" "xrpc - Win32 PVOD FOXTEL" "scripts - Win32 PVOD FOXTEL" "engine - Win32 PVOD FOXTEL" "..\Libraries\xapp.exe" "$(OUTDIR)\gui.pch" "$(OUTDIR)\gui.bsc"

!ENDIF 

!IF "$(RECURSE)" == "1" 
CLEAN :"engine - Win32 PVOD FOXTELCLEAN" "scripts - Win32 PVOD FOXTELCLEAN" "xrpc - Win32 PVOD FOXTELCLEAN" "middleware - Win32 PVOD FOXTELCLEAN" "pc_osglue - Win32 PVOD FOXTELCLEAN" "xremote_msg - Win32 PVOD FOXTELCLEAN" 
!ELSE 
CLEAN :
!ENDIF 
	-@erase "$(INTDIR)\add_crid.obj"
	-@erase "$(INTDIR)\add_crid.sbr"
	-@erase "$(INTDIR)\catalog_page.obj"
	-@erase "$(INTDIR)\catalog_page.sbr"
	-@erase "$(INTDIR)\catalog_props_list.obj"
	-@erase "$(INTDIR)\catalog_props_list.sbr"
	-@erase "$(INTDIR)\color_edit.obj"
	-@erase "$(INTDIR)\color_edit.sbr"
	-@erase "$(INTDIR)\color_static_st.obj"
	-@erase "$(INTDIR)\color_static_st.sbr"
	-@erase "$(INTDIR)\com_port.obj"
	-@erase "$(INTDIR)\com_port.sbr"
	-@erase "$(INTDIR)\conflict_dlg.obj"
	-@erase "$(INTDIR)\conflict_dlg.sbr"
	-@erase "$(INTDIR)\delete_confirm.obj"
	-@erase "$(INTDIR)\delete_confirm.sbr"
	-@erase "$(INTDIR)\edit_crids.obj"
	-@erase "$(INTDIR)\edit_crids.sbr"
	-@erase "$(INTDIR)\event_data.obj"
	-@erase "$(INTDIR)\event_data.sbr"
	-@erase "$(INTDIR)\event_display_page.obj"
	-@erase "$(INTDIR)\event_display_page.sbr"
	-@erase "$(INTDIR)\gui.pch"
	-@erase "$(INTDIR)\hscroll_list_box.obj"
	-@erase "$(INTDIR)\hscroll_list_box.sbr"
	-@erase "$(INTDIR)\init_signup_crids.obj"
	-@erase "$(INTDIR)\init_signup_crids.sbr"
	-@erase "$(INTDIR)\log.obj"
	-@erase "$(INTDIR)\log.sbr"
	-@erase "$(INTDIR)\manual_recording.obj"
	-@erase "$(INTDIR)\manual_recording.sbr"
	-@erase "$(INTDIR)\mylist_ctrl.obj"
	-@erase "$(INTDIR)\mylist_ctrl.sbr"
	-@erase "$(INTDIR)\notify.obj"
	-@erase "$(INTDIR)\notify.sbr"
	-@erase "$(INTDIR)\props_parser.obj"
	-@erase "$(INTDIR)\props_parser.sbr"
	-@erase "$(INTDIR)\pvr_functions.obj"
	-@erase "$(INTDIR)\pvr_functions.sbr"
	-@erase "$(INTDIR)\quota.obj"
	-@erase "$(INTDIR)\quota.sbr"
	-@erase "$(INTDIR)\rb_info.obj"
	-@erase "$(INTDIR)\rb_info.sbr"
	-@erase "$(INTDIR)\RB_OSD.obj"
	-@erase "$(INTDIR)\RB_OSD.sbr"
	-@erase "$(INTDIR)\sched_page.obj"
	-@erase "$(INTDIR)\sched_page.sbr"
	-@erase "$(INTDIR)\script_config.obj"
	-@erase "$(INTDIR)\script_config.sbr"
	-@erase "$(INTDIR)\scripts.obj"
	-@erase "$(INTDIR)\scripts.sbr"
	-@erase "$(INTDIR)\segmentation.obj"
	-@erase "$(INTDIR)\segmentation.sbr"
	-@erase "$(INTDIR)\setup.obj"
	-@erase "$(INTDIR)\setup.sbr"
	-@erase "$(INTDIR)\signup_add_dlg.obj"
	-@erase "$(INTDIR)\signup_add_dlg.sbr"
	-@erase "$(INTDIR)\signup_check_secondary_props_dlg.obj"
	-@erase "$(INTDIR)\signup_check_secondary_props_dlg.sbr"
	-@erase "$(INTDIR)\signup_crid_list.obj"
	-@erase "$(INTDIR)\signup_crid_list.sbr"
	-@erase "$(INTDIR)\signup_hdr_props.obj"
	-@erase "$(INTDIR)\signup_hdr_props.sbr"
	-@erase "$(INTDIR)\signup_update_dlg.obj"
	-@erase "$(INTDIR)\signup_update_dlg.sbr"
	-@erase "$(INTDIR)\StdAfx.obj"
	-@erase "$(INTDIR)\StdAfx.sbr"
	-@erase "$(INTDIR)\testappl.obj"
	-@erase "$(INTDIR)\testAppl.res"
	-@erase "$(INTDIR)\testappl.sbr"
	-@erase "$(INTDIR)\testappl_dlg.obj"
	-@erase "$(INTDIR)\testappl_dlg.sbr"
	-@erase "$(INTDIR)\tuning_options.obj"
	-@erase "$(INTDIR)\tuning_options.sbr"
	-@erase "$(INTDIR)\vc60.idb"
	-@erase "$(INTDIR)\vc60.pdb"
	-@erase "$(INTDIR)\x37apis.obj"
	-@erase "$(INTDIR)\x37apis.sbr"
	-@erase "$(INTDIR)\x37props.obj"
	-@erase "$(INTDIR)\x37props.sbr"
	-@erase "$(INTDIR)\xapp_live.obj"
	-@erase "$(INTDIR)\xapp_live.sbr"
	-@erase "$(INTDIR)\xpush_page.obj"
	-@erase "$(INTDIR)\xpush_page.sbr"
	-@erase "$(OUTDIR)\gui.bsc"
	-@erase "$(OUTDIR)\xapp.pdb"
	-@erase "..\Libraries\xapp.exe"
	-@erase "..\Libraries\xapp.ilk"

"$(OUTDIR)" :
    if not exist "$(OUTDIR)/$(NULL)" mkdir "$(OUTDIR)"

CPP=cl.exe
CPP_PROJ=/nologo /MDd /W3 /Gm /GX /ZI /Od /I ".\\" /I ".\Inc" /I "..\Inc" /I "..\xrpc\foxtel\inc" /I ".\x37_apis\src" /I ".\x37_apis\inc" /I ".\x37_props\src" /I ".\x37_props\inc" /I "..\..\..\xremote_msg\inc" /I "..\middleware\inc" /I "..\xrpc\inc" /I "..\..\..\inc" /I "..\..\..\pscser\inc" /I "..\..\..\..\include" /I "..\..\..\xrpc\inc" /I "..\..\..\coreporting\opentv\inc" /I "..\engine\inc" /I "..\scripts\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_AFXDLL" /D "_MBCS" /D "WIN32_NO_STATUS" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XAPP_PROJECT_PVOD" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D "XAPP_PROJECT_USE_RCM" /FR"$(INTDIR)\\" /Fo"$(INTDIR)\\" /Fd"$(INTDIR)\\" /FD /GZ /c 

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

MTL=midl.exe
MTL_PROJ=/nologo /D "_DEBUG" /mktyplib203 /win32 
RSC=rc.exe
RSC_PROJ=/l 0x409 /fo"$(INTDIR)\testAppl.res" /d "_DEBUG" /d "_AFXDLL" 
BSC32=bscmake.exe
BSC32_FLAGS=/nologo /o"$(OUTDIR)\gui.bsc" 
BSC32_SBRS= \
	"$(INTDIR)\add_crid.sbr" \
	"$(INTDIR)\catalog_page.sbr" \
	"$(INTDIR)\catalog_props_list.sbr" \
	"$(INTDIR)\color_edit.sbr" \
	"$(INTDIR)\color_static_st.sbr" \
	"$(INTDIR)\com_port.sbr" \
	"$(INTDIR)\conflict_dlg.sbr" \
	"$(INTDIR)\delete_confirm.sbr" \
	"$(INTDIR)\edit_crids.sbr" \
	"$(INTDIR)\event_data.sbr" \
	"$(INTDIR)\event_display_page.sbr" \
	"$(INTDIR)\hscroll_list_box.sbr" \
	"$(INTDIR)\init_signup_crids.sbr" \
	"$(INTDIR)\log.sbr" \
	"$(INTDIR)\manual_recording.sbr" \
	"$(INTDIR)\mylist_ctrl.sbr" \
	"$(INTDIR)\notify.sbr" \
	"$(INTDIR)\props_parser.sbr" \
	"$(INTDIR)\pvr_functions.sbr" \
	"$(INTDIR)\quota.sbr" \
	"$(INTDIR)\rb_info.sbr" \
	"$(INTDIR)\RB_OSD.sbr" \
	"$(INTDIR)\sched_page.sbr" \
	"$(INTDIR)\script_config.sbr" \
	"$(INTDIR)\scripts.sbr" \
	"$(INTDIR)\segmentation.sbr" \
	"$(INTDIR)\setup.sbr" \
	"$(INTDIR)\signup_add_dlg.sbr" \
	"$(INTDIR)\signup_check_secondary_props_dlg.sbr" \
	"$(INTDIR)\signup_crid_list.sbr" \
	"$(INTDIR)\signup_hdr_props.sbr" \
	"$(INTDIR)\signup_update_dlg.sbr" \
	"$(INTDIR)\StdAfx.sbr" \
	"$(INTDIR)\testappl.sbr" \
	"$(INTDIR)\testappl_dlg.sbr" \
	"$(INTDIR)\tuning_options.sbr" \
	"$(INTDIR)\x37apis.sbr" \
	"$(INTDIR)\x37props.sbr" \
	"$(INTDIR)\xapp_live.sbr" \
	"$(INTDIR)\xpush_page.sbr"

"$(OUTDIR)\gui.bsc" : "$(OUTDIR)" $(BSC32_SBRS)
    $(BSC32) @<<
  $(BSC32_FLAGS) $(BSC32_SBRS)
<<

LINK32=link.exe
LINK32_FLAGS=DBNLmsgs.lib /nologo /subsystem:windows /incremental:yes /pdb:"$(OUTDIR)\xapp.pdb" /debug /machine:I386 /out:"..\Libraries/xapp.exe" /pdbtype:sept /libpath:"..\log_tool" 
LINK32_OBJS= \
	"$(INTDIR)\add_crid.obj" \
	"$(INTDIR)\catalog_page.obj" \
	"$(INTDIR)\catalog_props_list.obj" \
	"$(INTDIR)\color_edit.obj" \
	"$(INTDIR)\color_static_st.obj" \
	"$(INTDIR)\com_port.obj" \
	"$(INTDIR)\conflict_dlg.obj" \
	"$(INTDIR)\delete_confirm.obj" \
	"$(INTDIR)\edit_crids.obj" \
	"$(INTDIR)\event_data.obj" \
	"$(INTDIR)\event_display_page.obj" \
	"$(INTDIR)\hscroll_list_box.obj" \
	"$(INTDIR)\init_signup_crids.obj" \
	"$(INTDIR)\log.obj" \
	"$(INTDIR)\manual_recording.obj" \
	"$(INTDIR)\mylist_ctrl.obj" \
	"$(INTDIR)\notify.obj" \
	"$(INTDIR)\props_parser.obj" \
	"$(INTDIR)\pvr_functions.obj" \
	"$(INTDIR)\quota.obj" \
	"$(INTDIR)\rb_info.obj" \
	"$(INTDIR)\RB_OSD.obj" \
	"$(INTDIR)\sched_page.obj" \
	"$(INTDIR)\script_config.obj" \
	"$(INTDIR)\scripts.obj" \
	"$(INTDIR)\segmentation.obj" \
	"$(INTDIR)\setup.obj" \
	"$(INTDIR)\signup_add_dlg.obj" \
	"$(INTDIR)\signup_check_secondary_props_dlg.obj" \
	"$(INTDIR)\signup_crid_list.obj" \
	"$(INTDIR)\signup_hdr_props.obj" \
	"$(INTDIR)\signup_update_dlg.obj" \
	"$(INTDIR)\StdAfx.obj" \
	"$(INTDIR)\testappl.obj" \
	"$(INTDIR)\testappl_dlg.obj" \
	"$(INTDIR)\tuning_options.obj" \
	"$(INTDIR)\x37apis.obj" \
	"$(INTDIR)\x37props.obj" \
	"$(INTDIR)\xapp_live.obj" \
	"$(INTDIR)\xpush_page.obj" \
	"$(INTDIR)\testAppl.res" \
	"..\engine\engine___Win32_PVOD_FOXTEL\engine.lib" \
	"..\scripts\scripts___Win32_PVOD_FOXTEL\scripts.lib" \
	"..\exprojects\xrpc___Win32_PVOD_FOXTEL\xrpc.lib" \
	"..\middleware\middleware___Win32_PVOD_FOXTEL\middleware.lib" \
	"..\EXProjects\pc_osglue___Win32_PVOD_FOXTEL\pc_osglue.lib" \
	"..\exprojects\xremote_msg___Win32_PVOD_FOXTEL\xremote_msg.lib"

"..\Libraries\xapp.exe" : "$(OUTDIR)" $(DEF_FILE) $(LINK32_OBJS)
    $(LINK32) @<<
  $(LINK32_FLAGS) $(LINK32_OBJS)
<<

!ENDIF 


!IF "$(NO_EXTERNAL_DEPS)" != "1"
!IF EXISTS("gui.dep")
!INCLUDE "gui.dep"
!ELSE 
!MESSAGE Warning: cannot find "gui.dep"
!ENDIF 
!ENDIF 


!IF "$(CFG)" == "gui - Win32 PVOD" || "$(CFG)" == "gui - Win32 PVOD FOXTEL"
SOURCE=.\src\add_crid.cpp

"$(INTDIR)\add_crid.obj"	"$(INTDIR)\add_crid.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\catalog_page.cpp

"$(INTDIR)\catalog_page.obj"	"$(INTDIR)\catalog_page.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\Src\catalog_props_list.cpp

"$(INTDIR)\catalog_props_list.obj"	"$(INTDIR)\catalog_props_list.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\color_edit.cpp

"$(INTDIR)\color_edit.obj"	"$(INTDIR)\color_edit.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\color_static_st.cpp

"$(INTDIR)\color_static_st.obj"	"$(INTDIR)\color_static_st.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\com_port.cpp

"$(INTDIR)\com_port.obj"	"$(INTDIR)\com_port.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\conflict_dlg.cpp

"$(INTDIR)\conflict_dlg.obj"	"$(INTDIR)\conflict_dlg.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\delete_confirm.cpp

"$(INTDIR)\delete_confirm.obj"	"$(INTDIR)\delete_confirm.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\edit_crids.cpp

"$(INTDIR)\edit_crids.obj"	"$(INTDIR)\edit_crids.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\event_data.cpp

"$(INTDIR)\event_data.obj"	"$(INTDIR)\event_data.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\event_display_page.cpp

"$(INTDIR)\event_display_page.obj"	"$(INTDIR)\event_display_page.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\hscroll_list_box.cpp

"$(INTDIR)\hscroll_list_box.obj"	"$(INTDIR)\hscroll_list_box.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\init_signup_crids.cpp

"$(INTDIR)\init_signup_crids.obj"	"$(INTDIR)\init_signup_crids.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\Src\log.cpp

!IF  "$(CFG)" == "gui - Win32 PVOD"

CPP_SWITCHES=/nologo /MDd /W3 /Gm /GX /ZI /Od /I ".\\" /I ".\Inc" /I "..\Inc" /I "..\xrpc\sky\inc" /I ".\x37_apis\src" /I ".\x37_apis\inc" /I ".\x37_props\src" /I ".\x37_props\inc" /I "..\..\..\xremote_msg\inc" /I "..\middleware\inc" /I "..\xrpc\inc" /I "..\..\..\inc" /I "..\..\..\pscser\inc" /I "..\..\..\..\include" /I "..\..\..\xrpc\inc" /I "..\..\..\coreporting\opentv\inc" /I "..\engine\inc" /I "..\scripts\inc" /I "..\log_tool" /I ".." /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_AFXDLL" /D "_MBCS" /D "WIN32_NO_STATUS" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XAPP_PROJECT_PVOD" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D "XAPP_PROJECT_USE_RCM" /FR"$(INTDIR)\\" /Fo"$(INTDIR)\\" /Fd"$(INTDIR)\\" /FD /GZ /c 

"$(INTDIR)\log.obj"	"$(INTDIR)\log.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) @<<
  $(CPP_SWITCHES) $(SOURCE)
<<


!ELSEIF  "$(CFG)" == "gui - Win32 PVOD FOXTEL"

CPP_SWITCHES=/nologo /MDd /W3 /Gm /GX /ZI /Od /I ".\\" /I ".\Inc" /I "..\Inc" /I "..\xrpc\foxtel\inc" /I ".\x37_apis\src" /I ".\x37_apis\inc" /I ".\x37_props\src" /I ".\x37_props\inc" /I "..\..\..\xremote_msg\inc" /I "..\middleware\inc" /I "..\xrpc\inc" /I "..\..\..\inc" /I "..\..\..\pscser\inc" /I "..\..\..\..\include" /I "..\..\..\xrpc\inc" /I "..\..\..\coreporting\opentv\inc" /I "..\engine\inc" /I "..\scripts\inc" /I "..\log_tool" /I ".." /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_AFXDLL" /D "_MBCS" /D "WIN32_NO_STATUS" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XAPP_PROJECT_PVOD" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D "XAPP_PROJECT_USE_RCM" /FR"$(INTDIR)\\" /Fo"$(INTDIR)\\" /Fd"$(INTDIR)\\" /FD /GZ /c 

"$(INTDIR)\log.obj"	"$(INTDIR)\log.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) @<<
  $(CPP_SWITCHES) $(SOURCE)
<<


!ENDIF 

SOURCE=.\src\manual_recording.cpp

"$(INTDIR)\manual_recording.obj"	"$(INTDIR)\manual_recording.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\mylist_ctrl.cpp

"$(INTDIR)\mylist_ctrl.obj"	"$(INTDIR)\mylist_ctrl.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\notify.cpp

"$(INTDIR)\notify.obj"	"$(INTDIR)\notify.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\props_parser.cpp

"$(INTDIR)\props_parser.obj"	"$(INTDIR)\props_parser.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\pvr_functions.cpp

"$(INTDIR)\pvr_functions.obj"	"$(INTDIR)\pvr_functions.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\quota.cpp

"$(INTDIR)\quota.obj"	"$(INTDIR)\quota.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\rb_info.cpp

"$(INTDIR)\rb_info.obj"	"$(INTDIR)\rb_info.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\RB_OSD.cpp

"$(INTDIR)\RB_OSD.obj"	"$(INTDIR)\RB_OSD.sbr" : $(SOURCE) "$(INTDIR)"


SOURCE=.\src\sched_page.cpp

"$(INTDIR)\sched_page.obj"	"$(INTDIR)\sched_page.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\script_config.cpp

"$(INTDIR)\script_config.obj"	"$(INTDIR)\script_config.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\scripts.cpp

"$(INTDIR)\scripts.obj"	"$(INTDIR)\scripts.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\segmentation.cpp

"$(INTDIR)\segmentation.obj"	"$(INTDIR)\segmentation.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\Src\setup.cpp

"$(INTDIR)\setup.obj"	"$(INTDIR)\setup.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\signup_add_dlg.cpp

"$(INTDIR)\signup_add_dlg.obj"	"$(INTDIR)\signup_add_dlg.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\signup_check_secondary_props_dlg.cpp

"$(INTDIR)\signup_check_secondary_props_dlg.obj"	"$(INTDIR)\signup_check_secondary_props_dlg.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\signup_crid_list.cpp

"$(INTDIR)\signup_crid_list.obj"	"$(INTDIR)\signup_crid_list.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\signup_hdr_props.cpp

"$(INTDIR)\signup_hdr_props.obj"	"$(INTDIR)\signup_hdr_props.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\signup_update_dlg.cpp

"$(INTDIR)\signup_update_dlg.obj"	"$(INTDIR)\signup_update_dlg.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\StdAfx.cpp

!IF  "$(CFG)" == "gui - Win32 PVOD"

CPP_SWITCHES=/nologo /MDd /W3 /Gm /GX /ZI /Od /I ".\\" /I ".\Inc" /I "..\Inc" /I "..\xrpc\sky\inc" /I ".\x37_apis\src" /I ".\x37_apis\inc" /I ".\x37_props\src" /I ".\x37_props\inc" /I "..\..\..\xremote_msg\inc" /I "..\middleware\inc" /I "..\xrpc\inc" /I "..\..\..\inc" /I "..\..\..\pscser\inc" /I "..\..\..\..\include" /I "..\..\..\xrpc\inc" /I "..\..\..\coreporting\opentv\inc" /I "..\engine\inc" /I "..\scripts\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_AFXDLL" /D "_MBCS" /D "WIN32_NO_STATUS" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XAPP_PROJECT_PVOD" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D "XAPP_PROJECT_USE_RCM" /FR"$(INTDIR)\\" /Fp"$(INTDIR)\gui.pch" /Yc"stdafx.h" /Fo"$(INTDIR)\\" /Fd"$(INTDIR)\\" /FD /GZ /c 

"$(INTDIR)\StdAfx.obj"	"$(INTDIR)\StdAfx.sbr"	"$(INTDIR)\gui.pch" : $(SOURCE) "$(INTDIR)"
	$(CPP) @<<
  $(CPP_SWITCHES) $(SOURCE)
<<


!ELSEIF  "$(CFG)" == "gui - Win32 PVOD FOXTEL"

CPP_SWITCHES=/nologo /MDd /W3 /Gm /GX /ZI /Od /I ".\\" /I ".\Inc" /I "..\Inc" /I "..\xrpc\foxtel\inc" /I ".\x37_apis\src" /I ".\x37_apis\inc" /I ".\x37_props\src" /I ".\x37_props\inc" /I "..\..\..\xremote_msg\inc" /I "..\middleware\inc" /I "..\xrpc\inc" /I "..\..\..\inc" /I "..\..\..\pscser\inc" /I "..\..\..\..\include" /I "..\..\..\xrpc\inc" /I "..\..\..\coreporting\opentv\inc" /I "..\engine\inc" /I "..\scripts\inc" /I "..\log_tool" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_AFXDLL" /D "_MBCS" /D "WIN32_NO_STATUS" /D "XTVSER_CONFIG_PLATFORM_PC" /D "XTVSER_CONFIG_PROJECT_SKY_PLUS" /D "XAPP_PROJECT_PVOD" /D XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE /D "XTVSER_CONFIG_XTV_ROADMAP_5" /D "XAPP_PROJECT_USE_RCM" /FR"$(INTDIR)\\" /Fp"$(INTDIR)\gui.pch" /Yc"stdafx.h" /Fo"$(INTDIR)\\" /Fd"$(INTDIR)\\" /FD /GZ /c 

"$(INTDIR)\StdAfx.obj"	"$(INTDIR)\StdAfx.sbr"	"$(INTDIR)\gui.pch" : $(SOURCE) "$(INTDIR)"
	$(CPP) @<<
  $(CPP_SWITCHES) $(SOURCE)
<<


!ENDIF 

SOURCE=.\src\testappl.cpp

"$(INTDIR)\testappl.obj"	"$(INTDIR)\testappl.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\testAppl.rc

"$(INTDIR)\testAppl.res" : $(SOURCE) "$(INTDIR)"
	$(RSC) $(RSC_PROJ) $(SOURCE)


SOURCE=.\src\testappl_dlg.cpp

"$(INTDIR)\testappl_dlg.obj"	"$(INTDIR)\testappl_dlg.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\tuning_options.cpp

"$(INTDIR)\tuning_options.obj"	"$(INTDIR)\tuning_options.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\x37apis.cpp

"$(INTDIR)\x37apis.obj"	"$(INTDIR)\x37apis.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\x37props.cpp

"$(INTDIR)\x37props.obj"	"$(INTDIR)\x37props.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=..\engine\src\xapp_live.c

"$(INTDIR)\xapp_live.obj"	"$(INTDIR)\xapp_live.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=.\src\xpush_page.cpp

"$(INTDIR)\xpush_page.obj"	"$(INTDIR)\xpush_page.sbr" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


!IF  "$(CFG)" == "gui - Win32 PVOD"

"engine - Win32 PVOD" : 
   cd "\ysudri\Xapp\MNOP18.05j\MNOP\nds\xtvser\tools\xapp_plus\engine"
   $(MAKE) /$(MAKEFLAGS) /F .\engine.mak CFG="engine - Win32 PVOD" 
   cd "..\gui"

"engine - Win32 PVODCLEAN" : 
   cd "\ysudri\Xapp\MNOP18.05j\MNOP\nds\xtvser\tools\xapp_plus\engine"
   $(MAKE) /$(MAKEFLAGS) /F .\engine.mak CFG="engine - Win32 PVOD" RECURSE=1 CLEAN 
   cd "..\gui"

!ELSEIF  "$(CFG)" == "gui - Win32 PVOD FOXTEL"

"engine - Win32 PVOD FOXTEL" : 
   cd "\ysudri\Xapp\MNOP18.05j\MNOP\nds\xtvser\tools\xapp_plus\engine"
   $(MAKE) /$(MAKEFLAGS) /F .\engine.mak CFG="engine - Win32 PVOD FOXTEL" 
   cd "..\gui"

"engine - Win32 PVOD FOXTELCLEAN" : 
   cd "\ysudri\Xapp\MNOP18.05j\MNOP\nds\xtvser\tools\xapp_plus\engine"
   $(MAKE) /$(MAKEFLAGS) /F .\engine.mak CFG="engine - Win32 PVOD FOXTEL" RECURSE=1 CLEAN 
   cd "..\gui"

!ENDIF 

!IF  "$(CFG)" == "gui - Win32 PVOD"

!ELSEIF  "$(CFG)" == "gui - Win32 PVOD FOXTEL"

!ENDIF 

!IF  "$(CFG)" == "gui - Win32 PVOD"

"scripts - Win32 PVOD" : 
   cd "\ysudri\Xapp\MNOP18.05j\MNOP\nds\xtvser\tools\xapp_plus\scripts"
   $(MAKE) /$(MAKEFLAGS) /F .\scripts.mak CFG="scripts - Win32 PVOD" 
   cd "..\gui"

"scripts - Win32 PVODCLEAN" : 
   cd "\ysudri\Xapp\MNOP18.05j\MNOP\nds\xtvser\tools\xapp_plus\scripts"
   $(MAKE) /$(MAKEFLAGS) /F .\scripts.mak CFG="scripts - Win32 PVOD" RECURSE=1 CLEAN 
   cd "..\gui"

!ELSEIF  "$(CFG)" == "gui - Win32 PVOD FOXTEL"

"scripts - Win32 PVOD FOXTEL" : 
   cd "\ysudri\Xapp\MNOP18.05j\MNOP\nds\xtvser\tools\xapp_plus\scripts"
   $(MAKE) /$(MAKEFLAGS) /F .\scripts.mak CFG="scripts - Win32 PVOD FOXTEL" 
   cd "..\gui"

"scripts - Win32 PVOD FOXTELCLEAN" : 
   cd "\ysudri\Xapp\MNOP18.05j\MNOP\nds\xtvser\tools\xapp_plus\scripts"
   $(MAKE) /$(MAKEFLAGS) /F .\scripts.mak CFG="scripts - Win32 PVOD FOXTEL" RECURSE=1 CLEAN 
   cd "..\gui"

!ENDIF 

!IF  "$(CFG)" == "gui - Win32 PVOD"

!ELSEIF  "$(CFG)" == "gui - Win32 PVOD FOXTEL"

!ENDIF 

!IF  "$(CFG)" == "gui - Win32 PVOD"

!ELSEIF  "$(CFG)" == "gui - Win32 PVOD FOXTEL"

!ENDIF 

!IF  "$(CFG)" == "gui - Win32 PVOD"

"xrpc - Win32 PVOD" : 
   cd "\ysudri\Xapp\MNOP18.05j\MNOP\nds\xtvser\tools\xapp_plus\exprojects"
   $(MAKE) /$(MAKEFLAGS) /F .\xrpc.mak CFG="xrpc - Win32 PVOD" 
   cd "..\gui"

"xrpc - Win32 PVODCLEAN" : 
   cd "\ysudri\Xapp\MNOP18.05j\MNOP\nds\xtvser\tools\xapp_plus\exprojects"
   $(MAKE) /$(MAKEFLAGS) /F .\xrpc.mak CFG="xrpc - Win32 PVOD" RECURSE=1 CLEAN 
   cd "..\gui"

!ELSEIF  "$(CFG)" == "gui - Win32 PVOD FOXTEL"

"xrpc - Win32 PVOD FOXTEL" : 
   cd "\ysudri\Xapp\MNOP18.05j\MNOP\nds\xtvser\tools\xapp_plus\exprojects"
   $(MAKE) /$(MAKEFLAGS) /F .\xrpc.mak CFG="xrpc - Win32 PVOD FOXTEL" 
   cd "..\gui"

"xrpc - Win32 PVOD FOXTELCLEAN" : 
   cd "\ysudri\Xapp\MNOP18.05j\MNOP\nds\xtvser\tools\xapp_plus\exprojects"
   $(MAKE) /$(MAKEFLAGS) /F .\xrpc.mak CFG="xrpc - Win32 PVOD FOXTEL" RECURSE=1 CLEAN 
   cd "..\gui"

!ENDIF 

!IF  "$(CFG)" == "gui - Win32 PVOD"

"middleware - Win32 PVOD" : 
   cd "\ysudri\Xapp\MNOP18.05j\MNOP\nds\xtvser\tools\xapp_plus\middleware"
   $(MAKE) /$(MAKEFLAGS) /F .\middleware.mak CFG="middleware - Win32 PVOD" 
   cd "..\gui"

"middleware - Win32 PVODCLEAN" : 
   cd "\ysudri\Xapp\MNOP18.05j\MNOP\nds\xtvser\tools\xapp_plus\middleware"
   $(MAKE) /$(MAKEFLAGS) /F .\middleware.mak CFG="middleware - Win32 PVOD" RECURSE=1 CLEAN 
   cd "..\gui"

!ELSEIF  "$(CFG)" == "gui - Win32 PVOD FOXTEL"

"middleware - Win32 PVOD FOXTEL" : 
   cd "\ysudri\Xapp\MNOP18.05j\MNOP\nds\xtvser\tools\xapp_plus\middleware"
   $(MAKE) /$(MAKEFLAGS) /F .\middleware.mak CFG="middleware - Win32 PVOD FOXTEL" 
   cd "..\gui"

"middleware - Win32 PVOD FOXTELCLEAN" : 
   cd "\ysudri\Xapp\MNOP18.05j\MNOP\nds\xtvser\tools\xapp_plus\middleware"
   $(MAKE) /$(MAKEFLAGS) /F .\middleware.mak CFG="middleware - Win32 PVOD FOXTEL" RECURSE=1 CLEAN 
   cd "..\gui"

!ENDIF 

!IF  "$(CFG)" == "gui - Win32 PVOD"

"pc_osglue - Win32 PVOD" : 
   cd "\ysudri\Xapp\MNOP18.05j\MNOP\nds\xtvser\tools\xapp_plus\EXProjects"
   $(MAKE) /$(MAKEFLAGS) /F .\pc_osglue.mak CFG="pc_osglue - Win32 PVOD" 
   cd "..\gui"

"pc_osglue - Win32 PVODCLEAN" : 
   cd "\ysudri\Xapp\MNOP18.05j\MNOP\nds\xtvser\tools\xapp_plus\EXProjects"
   $(MAKE) /$(MAKEFLAGS) /F .\pc_osglue.mak CFG="pc_osglue - Win32 PVOD" RECURSE=1 CLEAN 
   cd "..\gui"

!ELSEIF  "$(CFG)" == "gui - Win32 PVOD FOXTEL"

"pc_osglue - Win32 PVOD FOXTEL" : 
   cd "\ysudri\Xapp\MNOP18.05j\MNOP\nds\xtvser\tools\xapp_plus\EXProjects"
   $(MAKE) /$(MAKEFLAGS) /F .\pc_osglue.mak CFG="pc_osglue - Win32 PVOD FOXTEL" 
   cd "..\gui"

"pc_osglue - Win32 PVOD FOXTELCLEAN" : 
   cd "\ysudri\Xapp\MNOP18.05j\MNOP\nds\xtvser\tools\xapp_plus\EXProjects"
   $(MAKE) /$(MAKEFLAGS) /F .\pc_osglue.mak CFG="pc_osglue - Win32 PVOD FOXTEL" RECURSE=1 CLEAN 
   cd "..\gui"

!ENDIF 

!IF  "$(CFG)" == "gui - Win32 PVOD"

"xremote_msg - Win32 PVOD" : 
   cd "\ysudri\Xapp\MNOP18.05j\MNOP\nds\xtvser\tools\xapp_plus\exprojects"
   $(MAKE) /$(MAKEFLAGS) /F .\xremote_msg.mak CFG="xremote_msg - Win32 PVOD" 
   cd "..\gui"

"xremote_msg - Win32 PVODCLEAN" : 
   cd "\ysudri\Xapp\MNOP18.05j\MNOP\nds\xtvser\tools\xapp_plus\exprojects"
   $(MAKE) /$(MAKEFLAGS) /F .\xremote_msg.mak CFG="xremote_msg - Win32 PVOD" RECURSE=1 CLEAN 
   cd "..\gui"

!ELSEIF  "$(CFG)" == "gui - Win32 PVOD FOXTEL"

"xremote_msg - Win32 PVOD FOXTEL" : 
   cd "\ysudri\Xapp\MNOP18.05j\MNOP\nds\xtvser\tools\xapp_plus\exprojects"
   $(MAKE) /$(MAKEFLAGS) /F .\xremote_msg.mak CFG="xremote_msg - Win32 PVOD FOXTEL" 
   cd "..\gui"

"xremote_msg - Win32 PVOD FOXTELCLEAN" : 
   cd "\ysudri\Xapp\MNOP18.05j\MNOP\nds\xtvser\tools\xapp_plus\exprojects"
   $(MAKE) /$(MAKEFLAGS) /F .\xremote_msg.mak CFG="xremote_msg - Win32 PVOD FOXTEL" RECURSE=1 CLEAN 
   cd "..\gui"

!ENDIF 


!ENDIF 

