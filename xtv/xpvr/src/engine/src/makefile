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
#  Description  :  Script to compile catalog component C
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
COMPONENTS_DIR := ../../..
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := xpvr_engine

#*********************************************************
# Compiler defines for this component
#*********************************************************
ifeq (used, $(strip $(FEATURE_ENABLE_ABR_SESSION_MANAGEMENT)))
COMPONENT_CC_DEFINES+=FEATURE_ENABLE_ABR_SESSION_MANAGEMENT
endif

ifeq (used, $(strip $(FEATURE_MULTIDRM_SUPPORT)))
COMPONENT_CC_DEFINES+=FEATURE_MULTIDRM_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_EMD_SUPPORT)))
COMPONENT_CC_DEFINES+=FEATURE_EMD_SUPPORT
endif

ifeq ($(FEATURE_OPEN_APP_SUPPORT),used)
COMPONENT_CC_DEFINES+=FEATURE_OPEN_APP_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/components/$(LIBRARIES_INCDIR_common_utils)
endif

ifeq (used, $(strip $(FEATURE_ANALYTICS_LOGGER)))
COMPONENT_CC_DEFINES+=FEATURE_ANALYTICS_LOGGER
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_logging_client)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vws)/../src/core/nwm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_AppEngine)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
endif

COMPONENT_CC_DEFINES+=LINT_ERRORS_ONLY=";"
COMPONENT_CC_DEFINES+=LINT_RESTORE=";"
#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/components/$(LIBRARIES_INCDIR_uplayer)
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/components/$(LIBRARIES_INCDIR_dupm)
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/components/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/components/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_data_provider)/src/inc
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_AppEngine)/code
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/components/$(LIBRARIES_INCDIR_mdm)
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/components/$(LIBRARIES_INCDIR_common_utils_http_client)
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/components/$(LIBRARIES_INCDIR_mhc_http_wrapper)
ifeq (used, $(strip $(FEATURE_EMD_SUPPORT)))
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_core_4_0)/sqlite/inc
endif
ifeq ($(FEATURE_EMS_TEST_FRAME_WORK), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/EMS/inc
endif
ifeq ($(SAFEC_LIB_SUPPORT), used)
COMPONENT_CC_DEFINES+=SAFEC_LIB_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ciscosafec/include
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xpvr/xpvr_libraries.mk
include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################


