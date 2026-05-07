#############################################################################
#  Copyright (c) 2013  : NDS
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
#  Description  :  Script to compile Middleware Config component C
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
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  NDS_BUILD_ROOT                       Build root directory
#  NDS_PLATFORM                         Platform name
#  NDS_ROOT                             Root directory
#
##############################################################################
#COMPONENTS_DIR := ../../..
COMPONENTS_DIR:= $(NDS_ROOT)/components

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/core_4_0_libraries.mk
include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := mw_cfg

#*********************************************************
# Compiler defines for this component
#*********************************************************
#COMPONENT_CC_DEFINES :=

ifeq (used, $(strip $(FEATURE_UNIFIED_PLANNER_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_UNIFIED_PLANNER_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_RF_RCU_SUPPORT)))
COMPONENT_CC_DEFINES+=FEATURE_RF_RCU_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_RF4CE_OTA)))
COMPONENT_CC_DEFINES+=FEATURE_RF4CE_OTA
endif

ifeq (used, $(strip $(FEATURE_HOUSEHOLD_FILTER_ENABLED)))
COMPONENT_CC_DEFINES+=FEATURE_HOUSEHOLD_FILTER_ENABLED
endif

ifeq (used, $(strip $(FEATURE_HE_PURCHASE_SUPPORT)))
COMPONENT_CC_DEFINES+=FEATURE_HE_PURCHASE_SUPPORT
endif

ifeq ($(FEATURE_GENERIC_QR_CODE_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_GENERIC_QR_CODE_ENCODE
endif

ifeq ($(strip $(FEATURE_HDMI_CEC_SUPPORT)), used)
COMPONENT_CC_DEFINES+=ENABLE_HDMI_CEC_SUPPORT
endif

ifeq ($(FEATURE_MGW_IPC_SW_DLD_SERVER_SUPPORT), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)/../dld_fg/code
endif

#*********************************************************
# Include paths for this component
#*********************************************************
#COMPONENT_INCLUDE_PATHS :=

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ppm)/../src/code/ppm_local_agent/inc/

ifeq (used, $(strip $(FEATURE_APPSTORE)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_MHC_ACM)
endif
#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


