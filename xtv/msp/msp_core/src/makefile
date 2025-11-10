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
#  Description  :  Script to compile msp component C, CPP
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

include src.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := msp

#*********************************************************
# Compiler defines for this component
#*********************************************************

ifeq ($(MIDDLEWARE), core)
COMPONENT_CC_DEFINES := MW_CORE
COMPONENT_CC_DEFINES += ENABLE_OECM_DLD_SUPP
endif
ifeq ($(MIDDLEWARE), otv)
COMPONENT_CC_DEFINES := MW_OTV
endif

ifeq ($(NDS_PROJECT), foxtel_pdl)
COMPONENT_CC_DEFINES += EXCLUDE_SUPP_FOR_NON_REGULAR_SESSIONS
COMPONENT_CC_DEFINES += ENABLE_PERSISTENT_RETRY_ATTEMPT_SUPP
COMPONENT_CC_DEFINES += ENABLE_NON_RETRYABLE_ERROR_TO_FATAL_SUPP
COMPONENT_CC_DEFINES += ENABLE_DIGIBOX_MODE_SUPP
COMPONENT_CC_DEFINES += VXWORKS_IP_STACK_USED
COMPONENT_CC_DEFINES += ENABLE_CATALOG_DELETE_CHECK
COMPONENT_CC_DEFINES += ENABLE_REPG_SUPPORT
endif

ifeq ($(NDS_BUILD_TYPE), debug)
COMPONENT_CC_DEFINES += DBG_MODE
endif

ifeq ($(FEATURE_USB_XTVLITE), used)
COMPONENT_CC_DEFINES+=ENABLE_USB_XTVLITE_SUPPORT
endif

ifeq ($(FEATURE_HDD_EXTENDER_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_HDD_EXTENDER_SUPPORT
endif

ifeq ($(FEATURE_XTV_TWO_STEP_INIT), used)
COMPONENT_CC_DEFINES+=ENABLE_TWO_STEP_INIT
endif

ifeq ($(FEATURE_SYNC_AND_GO), used)
COMPONENT_CC_DEFINES += ENABLE_SYNC_AND_GO
COMPONENT_CC_DEFINES += ENABLE_DRM_SUPPORT
COMPONENT_CC_DEFINES += ASYNC_MSP_API
ifeq ($(FEATURE_RB_EVENT_SYNC_AND_GO), used)
COMPONENT_CC_DEFINES += ENABLE_RB_EVENT_SYNC_AND_GO
endif
endif

ifeq ($(FEATURE_IBSI_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_IBSI_SUPPORT
endif

ifeq ($(FEATURE_IP_MULTI_PROCESS_ENV_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_IP_MPF_SUPPORT
endif

ifeq ($(FEATURE_IP_PDL), used)
COMPONENT_CC_DEFINES += ENABLE_PDL_SUPPORT
endif

ifeq ($(UCCS_BR), ON)
COMPONENT_CC_DEFINES += ENABLE_UCCS_SUPPORT
endif

COMPONENT_CC_DEFINES+=MSP_BUILD_TYPE="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=MSP_BUILD_TARGET="\"$(NDS_PLATFORM)\""

COMPONENT_CC_DEFINES_DEBUG:=

ifeq ($(FEATURE_ALL_1),used)

COMPONENT_CC_DEFINES += DBG_MODE

else

ifeq ($(FEATURE_ALL_2),used)

COMPONENT_CC_DEFINES += DBG_MODE

endif
endif

ifeq (used, $(strip $(FEATURE_EMD_SUPPORT)))
COMPONENT_CC_DEFINES += ENABLE_EMD
endif

ifeq (used, $(strip $(FEATURE_VOD_DLD_SUPPORT)))
COMPONENT_CC_DEFINES += FEATURE_VOD_DLD_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_DRM_SUPPORT)))
COMPONENT_CC_DEFINES += FEATURE_DRM_SUPPORT
endif

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS :=
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_msp)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_common_utils)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/ctm_ft/ctm/CTM/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/ctm_ft/ctm/FT/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/ctm_ft/ctm/Internals/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_verifier)
ifeq ($(MIDDLEWARE), core)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/content_util/code/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/DRMA/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_uplayer)
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/
endif

ifeq (used, $(strip $(FEATURE_VOD_DLD_SUPPORT)))
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xpvr/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_avcu)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_uplayer)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_common_utils_http_client)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc_http_wrapper)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_service_provider)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vws)/platform/evo/server/src/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vws)/platform/evo/server/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vws)/platform/common/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vws)/platform/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vws)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vws)/core/nwm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_abr)
endif

ifeq ($(MIDDLEWARE), otv)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/coreporting/opentv/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/caglue/
endif

ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_WIN_STBS_02)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/FusionOSExt/inc
endif

ifeq (used, $(strip $(FEATURE_EMD_SUPPORT)))
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_data_provider)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/pvr/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/native/pvr/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
endif

ifneq (,$(strip $(FEATURE_CORE_SQLITE_VERSION)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/sqlite/$(FEATURE_CORE_SQLITE_VERSION)/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/sqlite/$(FEATURE_CORE_SQLITE_VERSION)/port
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/sqlite/inc
endif
#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################
