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

COMPONENTS_DIR := ../..
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

include src.mk
#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := flm

#*********************************************************
# Compiler defines for this component
#*********************************************************

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

COMPONENT_CC_DEFINES+=FLM_BUILD_TYPE="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=FLM_BUILD_TARGET="\"$(NDS_PLATFORM)\""


ifeq ($(APP),ffextract)
COMPONENT_CC_DEFINES += APP_FFEXTRACT
endif

ifeq ($(FEATURE_ALL_1),used)

COMPONENT_CC_DEFINES+=FLM_DBG

else

ifeq ($(FEATURE_ALL_2),used)

COMPONENT_CC_DEFINES+=FLM_DBG

endif
endif

ifeq ($(FEATURE_IP_ABR_STREAMING),used)
COMPONENT_CC_DEFINES+=ENABLE_ABR_LIVE_STREAMING
endif

ifeq ($(FEATURE_IP_HTTP_TS_PLAYBACK),used)
COMPONENT_CC_DEFINES+=ENABLE_HTTP_PLAYER
endif

ifeq ($(FEATURE_NONTS_PLAYBACK),used)
COMPONENT_CC_DEFINES+=ENABLE_HTTP_NONTS_PLAYBACK
endif

ifeq ($(FEATURE_IP_PDL),used)
COMPONENT_CC_DEFINES+=ENABLE_PDL_SUPPORT
endif

ifeq ($(FEATURE_IP_MULTI_PROCESS_ENV_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_IP_MPF_SUPPORT
endif


ifeq (debug, $(NDS_BUILD_TYPE))
COMPONENT_CC_DEFINES+=FLM_DBG
endif
ifeq (debug_selected, $(NDS_BUILD_TYPE))
## in debug_selected mode the debugs should be enable through debug_defines.mk
include $(NDS_ROOT)/debug_defines.mk
endif

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS :=
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/ctm_ft/ctm/Externals/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_flm)
ifeq ($(MIDDLEWARE), core)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS +=$(NDS_ROOT)/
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
