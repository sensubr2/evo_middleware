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
#  Description  :  Script to define C source files for compiling smp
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
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  SOURCE_OFFSET                        Offset from the source location
#
##############################################################################

COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/ca_diags.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/casmtask.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/data.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/font.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/fprnt.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/init.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/misc.c

ifneq ($(strip $(MHDK_STBS)), used)
  COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/cacore.c
endif

ifeq ($(FEATURE_STORE_DRM_DATA_IN_FLASH), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/drm_flash.c
endif


COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/mem.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/n3t007.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/ndsibip.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/pmtclass.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/utils.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/ver_i_nl.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/ca_card.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/casmott.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/j3_stubs.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/ca_crypto.c

ifeq ($(FEATURE_DRM_SUPPORT), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/ca_drm_license.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/vg_drm.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/vg_common.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/vg_dsam.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/sac_support.c
ifeq ($(FEATURE_SECURE_HOME_NETWORK_SUPPORT), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/vg_drmsac4.c
endif
else
ifeq ($(FEATURE_DRM_MAINTENANCE_OBJECT_SUPPORT), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/vg_drm.c
endif
endif

ifeq ($(FEATURE_VG_SESSION_SUPPORT), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/vg_response.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/vg_constructor.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/vg_freelist.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/vg_mpeg_dvb.c
ifeq ($(FEATURE_VGC_SESSION_SUPPORT), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/vgc_session.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/vgc_request.c
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/vg_session.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/vg_request.c
endif
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/mpeg_dvb.c
endif

ifeq ($(FEATURE_STORE_VERIFIER_DATA_IN_FLASH), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/verifier_flash.c
endif

#For multiprocess this file is not required as VGC API Init done from VGC_Session.c
ifneq (used, $(strip $(FEATURE_MULTI_PROC_SYSTEM)))
ifeq ($(findstring ENABLE_VGC_SUPPORT,$(COMPONENT_CC_DEFINES)),ENABLE_VGC_SUPPORT)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/vgc_init.c
endif
endif

ifeq ($(FEATURE_NEW_FP_HANDLING), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/vgc_fprnt.c
endif

ifeq ($(FEATURE_VGC_CA_OSD_INFO_SUPPORT), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/vgc_osd.c
endif

ifeq ($(FEATURE_MW_PARENTAL_HANDLING), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/vgc_parental.c
endif

ifneq ($(SVP), on)
ifeq ($(SUPPORT_CDM_v15), on)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)core/code/vg_drm_hardening.c
endif
endif

##FOR_PCLINT=ca_diags.c
##FOR_PCLINT=casmtask.c
##FOR_PCLINT=data.c
##FOR_PCLINT=font.c
##FOR_PCLINT=fprnt.c
##FOR_PCLINT=init.c
##FOR_PCLINT=mem.c
##FOR_PCLINT=misc.c
##FOR_PCLINT=mpeg_dvb.c
##FOR_PCLINT=n3t007.c
##FOR_PCLINT=ndsibip.c
##FOR_PCLINT=pmtclass.c
##FOR_PCLINT=utils.c
##FOR_PCLINT=ver_i_nl.c
##FOR_PCLINT=ca_card.c

###################
# End of Makefile #
###################
