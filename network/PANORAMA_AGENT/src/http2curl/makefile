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
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  builder of RMF Server library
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
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component library
#  COMPONENT_INCLUDE_PATHS              Include path for headers used by this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#  COMPONENT_OUTPUT_PATH                Path where the library will be stored
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  NDS_BUILD_ROOT                       Build root directory
#  NDS_PLATFORM                         Platform name
#  NDS_ROOT                             Root directory
#
##############################################################################

#*********************************************************
# IMPORTANT: Must be the first definition in the file
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := http2curl

# This include must be right after the component name
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk

NDS_CODE_ORIGIN=TI

ifeq ($(NDS_PLATFORM),NDS_INTEL_X86_WIN_STBS_02)
COMPONENT_CC_DEFINES+=WIN32
COMPONENT_CC_DEFINES+=_USE_DIAG
COMPONENT_CC_DEFINES+=snprintf=_snprintf
COMPONENT_CC_DEFINES+=CURL_STATICLIB
COMPONENT_INCLUDE_PATHS += ./win_inc/
endif
ifeq ($(NDS_PLATFORM),NDS_APPLE_ARM7_IOS_01)
COMPONENT_INCLUDE_PATHS += ./ipad_inc/
endif
ifeq ($(NDS_PLATFORM),NDS_INTEL_X86_MAC_01)
COMPONENT_INCLUDE_PATHS += ./mac_inc/
endif
ifeq ($(NDS_PLATFORM),NDS_APPLE_X86_IOS_SIM_01)
COMPONENT_INCLUDE_PATHS += ./ipad_sim_inc/
endif
ifeq ($(NDS_PLATFORM),$(findstring $(NDS_PLATFORM), KDGPVR_SAG_ST7105_LNUX_01 KDGPVR_SAG_ST7105_LNUX_02 KDG_SAM_BCM7405_LNUX_01 NDS_INTEL_X86_LNUX_FLIP_01))
COMPONENT_INCLUDE_PATHS += ./mha_inc/
endif

COMPONENT_INCLUDE_PATHS += ./inc/
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemutil/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/http/inc

COMPONENT_C_FILES := http2curl.c

#*********************************************************
# Libraries (identified by a logical name) that this
# component needs to link into a final executable.
#*********************************************************

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


