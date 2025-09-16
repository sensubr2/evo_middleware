#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
#
##############################################################################
#
#  Symbols appearing in this script
#  --------------------------------
#  Name                 Description
#  ----                 -----------
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled,
#                       including relative path
#
##############################################################################

COMPONENT_C_FILES := meta_buf.c meta_fil.c meta_fs.c meta_ind.c meta_man.c meta_mw.c meta_rpl.c meta_rsp.c
COMPONENT_C_FILES += meta_stb.c meta_srv.c meta_sup.c meta_utl.c meta_var.c meta_ver.c meta_mst.c meta_transcode.c

#(syntax: checking if found string is NOT equal to empty string)
ifneq ($(findstring XTVSER_FEATURE_SAM,${PROJECT_DEFINES}),)
COMPONENT_C_FILES += meta_fs_sam.c
else
COMPONENT_C_FILES += meta_fs_xtvfs.c
endif

#(syntax: checking if found string is NOT equal to empty string)
ifneq ($(findstring XTVSER_FEATURE_PVR_WITH_DRM,${PROJECT_DEFINES}),)
  COMPONENT_C_FILES += meta_sublicense_index.c
endif

#(syntax: checking if found string is NOT equal to empty string)
#compile iframe indexing for MPEG4, only if XTVSER_FEATURE_MDI_MPEG4 is present in project_defines
ifneq ($(findstring XTVSER_FEATURE_MDI_MPEG4,${PROJECT_DEFINES}),)
COMPONENT_C_FILES += meta_idv.c
endif

#(syntax: checking if found string is NOT equal to empty string)
#compile es/pes indexing for MPEG2 and Audio only, only if XTVSER_FEATURE_MDI_ES_PES_INDEXING is present in project_defines
ifneq ($(findstring XTVSER_FEATURE_MDI_ES_PES_INDEXING,${PROJECT_DEFINES}),)
COMPONENT_C_FILES += meta_iup.c meta_aud.c
endif

#In case XTVSER_FEATURE_FIT_SUPPORT is found in PROJECT_DEFINES (for getDuration testing tool)
#or in case META_TEST_SUPPORT is defined in compilation command -
#meta_tst.c is compiled (it was done that way to avoid compiling meta_tst.c twice
ifneq (,$(findstring XTVSER_FEATURE_FIT_SUPPORT,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += meta_tst.c
else
ifdef META_TEST_SUPPORT
COMPONENT_C_FILES += meta_tst.c
endif
endif

ifdef XDAT
COMPONENT_C_FILES += meta_xdt.c
endif

ifeq ($(LABRAT), TRUE)
COMPONENT_C_FILES += ../test/labrat/meta_lrt/src/cameta_lrt.c
COMPONENT_C_FILES += ../test/labrat/meta_lrt/src/legacy_lrt.c
COMPONENT_C_FILES += ../test/labrat/meta_lrt/src/meta_lrt.c
COMPONENT_C_FILES += ../test/labrat/meta_lrt/src/metaca_lrt.c
COMPONENT_C_FILES += ../test/labrat/meta_lrt/src/optv_lrt.c
COMPONENT_C_FILES += ../test/labrat/meta_lrt/src/porting_lrt.c
else
COMPONENT_C_FILES += meta_alm.c
endif

#In case BDL is defined, we should have PDL files as well since
#in MDI once the NFF was downloaded in bdl we still process the files using PDL...
# otherwise - just check for PDL.
ifneq ($(findstring XTVSER_FEATURE_BDL,${PROJECT_DEFINES}),)
COMPONENT_C_FILES += meta_bdl.c meta_ext_rasp.c
COMPONENT_C_FILES += meta_pdl.c meta_pdl_prj.c meta_srv_prj.c meta_pmt.c
else # not BDL. Check for PDL
ifeq ($(XTVSER_FEATURE), PDL)
COMPONENT_C_FILES += meta_pdl.c meta_pdl_prj.c meta_srv_prj.c  meta_pmt.c
else
#For china DTH only - use XTVSER_FEATURE_MDI_PDL
ifneq ($(findstring XTVSER_FEATURE_MDI_PDL,${PROJECT_DEFINES}),)
COMPONENT_C_FILES += meta_pdl.c meta_pdl_prj.c meta_srv_prj.c meta_pmt.c
endif
endif
endif

ifeq ($(MIDDLEWARE), core)
COMPONENT_C_FILES += meta_cor.c

#HR20 ISN'T SUPPORTED IN THIS MAKEFILE SINCE THE VALUE 'directv' ADDS ONLY .C FILES FOR DSS.

# this is a place holder - the PROJ_NAME is not finally decided yet and  might be changed
ifeq ($(PROJ_NAME), directv)
COMPONENT_C_FILES += meta_dtc.c npt_mon.c meta_tco.c meta_ids.c
endif

else
ifeq ($(MIDDLEWARE), otv)
COMPONENT_C_FILES += meta_otv.c
else
ifeq ($(MIDDLEWARE), fosh)
COMPONENT_C_FILES += meta_cor.c
else
$(error MIDDLEWARE not defined properly)
endif #MIDDLEWARE = fosh
endif #MIDDLEWARE = otv
endif #MIDDLEWARE = core


###################
# End of Makefile #
###################
