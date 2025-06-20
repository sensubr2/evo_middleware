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
COMPONENT_C_FILES :=
COMPONENT_C_FILES += rnc.c rnc_stub.c

ifeq ($(RNC_MK_CFG_USE_MW_ADAPTOR), YES)
COMPONENT_CC_DEFINES+=USE_EVO_MW_ADAPTOR
COMPONENT_C_FILES += mw_adpt.c
COMPONENT_C_FILES += mw_adpt_task.c
COMPONENT_C_FILES += appeng_tms.c
COMPONENT_C_FILES += dp_tms.c
COMPONENT_C_FILES += ppm_tms.c
COMPONENT_C_FILES += mgw_tms.c
ifeq ($(strip $(FEATURE_CMAF)), used)
COMPONENT_C_FILES += cmaf_tms.c
endif
COMPONENT_C_FILES += settings_tms.c
ifeq ($(strip $(FEATURE_UNIFIED_CONFLICT_HANDLING)), used)
COMPONENT_C_FILES += urcm_tms.c
endif
endif
ifeq ($(strip $(FEATURE_PANORAMA_ENABLE_SOFT_LAUNCH)), used)
COMPONENT_CC_DEFINES += ENABLE_RNC_UTIL_SOFT_LAUNCH
COMPONENT_C_FILES += soft_launch.c
endif

ifeq ($(FEATURE_XTV_TWO_STEP_INIT), used)
COMPONENT_CC_DEFINES+= FEATURE_XTV_TWO_STEP_INIT
COMPONENT_CC_DEFINES+= EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
endif

ifeq ($(FEATURE_LINEAR_DAI), used)
COMPONENT_C_FILES += ldai_tms.c
endif

ifeq ($(FEATURE_DAI_SDK), used)
COMPONENT_C_FILES += ldai_tms.c
endif

ifeq ($(IRIS_CLIENT), used)
COMPONENT_C_FILES += ldai_tms.c
endif

###################
# End of Makefile #
###################
