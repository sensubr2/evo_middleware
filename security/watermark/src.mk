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

COMPONENT_C_FILES:=$(SOURCE_OFFSET)src/wm_api.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/wm_task.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/wm_utils.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/wm_common.c

#moved this file out of CIVOL_used condition and added stubs to solve linking error in -0o targets (IVP 64 bit platforms)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/civolution/wm_civolution.c

COMPONENT_CC_DEFINES+=ENABLED_WATER_MARKING_SUPPORT

ifeq ($(filter-out CIVOL_used RWM_CIVOL_used, $(strip $(FEATURE_WATER_MARKING_SUPPORT))),)
 $(echo "FEATURE_WATER_MARKING_SUPPORT CIVOL is used")
 COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/civolution/wm_civolution_if.c
 COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/wm_mem.c
 COMPONENT_CC_DEFINES+=CIVOL_WATER_MARKING_USED

 ifeq (used, $(strip $(FEATURE_WATER_MARKING_CIVOL_DYNAMIC_SUPPORT)))
  $(echo "FEATURE_WATER_MARKING_CIVOL_DYNAMIC_SUPPORT is used")
  COMPONENT_CC_DEFINES+=CIVOL_WATER_MARKING_DYNAMIC_USED
 endif
endif ## FEATURE_WATER_MARKING_SUPPORT == CIVOL_used

ifeq ($(filter-out RWM_used RWM_CIVOL_used, $(strip $(FEATURE_WATER_MARKING_SUPPORT))),)
 $(echo "FEATURE_WATER_MARKING_SUPPORT RWM is used")
 COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/rwm/wm_rwm.c
 COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/rwm/wm_rwm_if.c
 COMPONENT_CC_DEFINES+=RWM_WATER_MARKING_USED
 #COMPONENT_CC_DEFINES+=ENABLE_CALLBACK_TIME_TRACE
 #COMPONENT_CC_DEFINES+=RWM_SELF_POSTING_TEST_WITHOUT_VERIFIER_CHANGE

 ifeq ($(strip $(FEATURE_RWM_IMAGE_FORMAT_PIXMAP_SUPPORT)),used)
  COMPONENT_CC_DEFINES+=WATERMARK_GRAPHICS_CONTIG_MEMORY_SIZE=$(PLATFORM_GRAPHICS_WATERMARK_CONTIG_MEM_SIZE)
 else
  COMPONENT_CC_DEFINES+=WATERMARK_GRAPHICS_CONTIG_MEMORY_SIZE=0
 endif
endif ## FEATURE_WATER_MARKING_SUPPORT == RWM_used

###################
# End of Makefile #
###################

