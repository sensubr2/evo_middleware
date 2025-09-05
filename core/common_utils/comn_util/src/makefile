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
#  Description  :  Script to compile common_utils component C, CPP
#                  sources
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
#  COMPONENT_CC_DEFINES_DEBUG           Common debug flags for this component
#  COMPONENT_OUTPUT_PATH                Path where the library will be stored
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c", ".cpp" files to be compiled
#  NDS_BUILD_ROOT                       Build root directory
#  NDS_PLATFORM                         Platform name
#  NDS_ROOT                             Root directory
#
##############################################################################
ifeq ($(NDS_PROJECT), foxtel_pdl)
prologue: all cp_libs

.PHONY: cp_libs
cp_libs:
	@echo "Copying $(COMPONENT_NAME) $(NDS_PLATFORM) libraries to $(NDS_PLATFORM) tree"
	@echo "from $(NDS_BUILD_ROOT)$(NDS_PLATFORM)/$(COMPONENT_NAME)/$(COMPONENT_NAME)$(PLATFORM_LIB_SUFFIX)"
	$(COMMANDS_MKDIR) $(NDS_ROOT)/$(NDS_PLATFORM)/$(NDS)/$(COMPONENT_NAME)/libs
	$(COMMANDS_CP) "$(NDS_BUILD_ROOT)$(NDS_PLATFORM)/$(COMPONENT_NAME)/$(COMPONENT_NAME)$(PLATFORM_LIB_SUFFIX)" $(NDS_ROOT)/$(NDS_PLATFORM)/$(NDS)/$(COMPONENT_NAME)/libs/$(COMPONENT_NAME)_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)

endif
COMPONENTS_DIR := ../..

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

include $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_common_utils)/common_utils_libraries.mk
include src.mk
#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := comn_util

#*********************************************************
# Compiler defines for this component
#*********************************************************

ifeq ($(MIDDLEWARE), core)
COMPONENT_CC_DEFINES := MW_CORE
ifeq ($(DRIVERS_API), cdi)
ifneq ($(D2D),ON)
COMPONENT_CC_DEFINES += PRINTF_SUPPORTED
endif
endif
endif

ifeq ($(MIDDLEWARE), otv)
COMPONENT_CC_DEFINES := MW_OTV
endif


ifeq ($(NDS_BUILD_TYPE), debug)
COMPONENT_CC_DEFINES += DBG_MODE
endif

ifeq (used, $(strip $(FEATURE_IP_DMP_NAVIGATOR)))
COMPONENT_CC_DEFINES += ENABLE_DLNA_SUPPORT
endif

ifeq ($(FEATURE_IP_PDL), used)
COMPONENT_CC_DEFINES += ENABLE_PDL_SUPPORT
endif

ifeq ($(FEATURE_SYNC_AND_GO), used)
COMPONENT_CC_DEFINES += ENABLE_SYNC_AND_GO
endif

ifeq ($(FEATURE_IP_HTTP_TS_PLAYBACK), used)
COMPONENT_CC_DEFINES += ENABLE_FLM_SUPPORT
endif

ifeq ($(FEATURE_NONTS_PLAYBACK), used)
COMPONENT_CC_DEFINES += ENABLE_FLM_SUPPORT
endif

ifeq ($(FEATURE_MEDIA_EXTENDER), used)
COMPONENT_CC_DEFINES += ENABLE_NAVIGATOR_SUPPORT
endif

ifeq ($(FEATURE_IP_ABR_STREAMING),used)
COMPONENT_CC_DEFINES+=ENABLE_FLM_SUPPORT
endif

COMPONENT_CC_DEFINES+=COMMON_UTILS_BUILD_TYPE="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=COMMON_UTILS_BUILD_TARGET="\"$(NDS_PLATFORM)\""

COMPONENT_CC_DEFINES_DEBUG :=

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS :=

ifeq ($(NDS_PROJECT), foxtel_pdl)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/../tools/vxworks-6.1/target/h
endif

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_common_utils)
ifeq ($(MIDDLEWARE), core)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
endif
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/

ifeq ($(SAFEC_LIB_SUPPORT), used)
COMPONENT_CC_DEFINES += SAFEC_LIB_SUPPORT
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/ciscosafec/include
endif

ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_WIN_STBS_02)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/FusionOSExt/inc
endif
#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################
