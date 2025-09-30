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
#  Description  :  Script to compile information_services SIM library component C 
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

-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to 
# be updated
#*********************************************************
COMPONENT_NAME:=network_helper_api

ifeq (exists, $(shell [ -f $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk ] && echo exists))
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
else
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
endif

# Ensure PLATFORMS_TOOLS_ROOT exists (set to VOB_ROOT if it does not already exist)
ifeq (,$(PLATFORMS_TOOLS_ROOT))
  LOCAL_MSG := PLATFORMS_TOOLS_ROOT does not exist, so setting VOB_ROOT as PLATFORMS_TOOLS_ROOT path!
  $(call WARNING,LOCAL_MSG) 
  PLATFORMS_TOOLS_ROOT:=$(VOB_ROOT)
endif

HELPERS_CONFIG_PATH :=

ifeq ($(MIDDLEWARE), core)
HELPERS_CONFIG_PATH += $(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)/helpers_config.mk
else
HELPERS_CONFIG_PATH += $(PLATFORMS_TOOLS_ROOT)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/helpers_config.mk
endif

#check for the presence of helpers_config.mk
LOCAL_MSG := Looking for the helpers_config.mk in the path $(HELPERS_CONFIG_PATH)
$(call WARNING,LOCAL_MSG)

ifneq (,$(wildcard $(HELPERS_CONFIG_PATH)))
  include $(HELPERS_CONFIG_PATH)
  LOCAL_MSG := helpers_config.mk found in the path $(HELPERS_CONFIG_PATH)
  $(call WARNING,LOCAL_MSG)
  LOCAL_MSG := HELPER_CUSTOMIZATION_DEFINES defined in the helpers_config.mk is : $(HELPER_CUSTOMIZATION_DEFINES)
  $(call WARNING,LOCAL_MSG)
else
        LOCAL_MSG := helpers_config.mk not found : default HELPER_CUSTOMIZATION_DEFINES = $(HELPER_CUSTOMIZATION_DEFINES)
        $(call WARNING,LOCAL_MSG)
endif



#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
NDS_CODE_ORIGIN=TF

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES        :=
COMPONENT_CC_DEFINES += $(HELPER_CUSTOMIZATION_DEFINES)

ifeq "$(findstring NDS_INTEL_X86_WIN_STBS_,$(NDS_PLATFORM))" "NDS_INTEL_X86_WIN_STBS_"
    COMPONENT_CC_DEFINES+= _WIN_OS
    ifeq "$(findstring NDS_INTEL_X86_WIN_STBS_02,$(NDS_PLATFORM))" "NDS_INTEL_X86_WIN_STBS_02"
        COMPONENT_CC_DEFINES+= _WIN_OS_2
    endif
else
    ifeq "$(findstring STM_ST20_OS20,$(NDS_PLATFORM))" "STM_ST20_OS20"
        COMPONENT_CC_DEFINES+= _BSD_OS
    else
        COMPONENT_CC_DEFINES+= _LNX_OS
    endif
endif
ifeq ($(filter-out NDS_INTEL_X86_NATIVE NDS_INTEL_X86_LNUX_FLIP_01, $(NDS_PLATFORM)),)
    COMPONENT_CC_DEFINES+= _LNX_INTEL_NATIVE
endif

ifeq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)), debug)
    COMPONENT_CC_DEFINES += _NETWORK_HELPER_DEBUG      # to activate traces
endif

#For evolution projects
ifeq ($(strip $(NDS_BUILD_TYPE)),debug)
    COMPONENT_CC_DEFINES += _NETWORK_HELPER_DEBUG      # to activate traces
endif

ifeq ($(ENABLE_LP64_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_LP64_SUPPORT
endif

COMPONENT_CC_OPTIONS_ADD    :=
COMPONENT_CC_OPTIONS_REMOVE :=

#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************
COMPONENT_SOURCE_LIBRARIES+=

#*********************************************************
# Include paths for this component
#*********************************************************

COMPONENT_INCLUDE_PATHS:= \
	../inc                \
	../src/inc            

#MSCQ1724724: Enhance the Network Helper makefile to add the CDI_INC  include path for Evo projects
ifeq ($(MIDDLEWARE), core)	
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_CDI)
endif
#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include src.mk
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
