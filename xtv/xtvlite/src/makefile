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
#  Description  :  Script to compile xdebug component C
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
#  COMPONENT_CC_DEFINES_DEBUG           Common debug flags for this componen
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
COMPONENTS_DIR := ../..

include src.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := xtvlite

#*********************************************************
# Compiler defines for this component
#*********************************************************


COMPONENT_CC_DEFINES :=
COMPONENT_CC_DEFINES_DEBUG := XH_DBG_NORM XDEBUG_LEVEL_FATAL_ENABLE XDEBUG_LEVEL_ERROR_ENABLE XDEBUG_LEVEL_WARNING_ENABLE  XDEBUG_LEVEL_CAUTION_ENABLE XDEBUG_LEVEL_MILESTONE_ENABLE XDEBUG_LEVEL_LOW_REPORT_ENABLE XDEBUG_LEVEL_HIGH_REPORT_ENABLE XDEBUG_LEVEL_ALL_OLD_ENABLE XDEBUG_LEVEL_MSG_ENABLE XDEBUG_LEVEL_API_ENABLE XDEBUG_LEVEL_EVN_ENABLE
COMPONENT_CC_DEFINES_RELEASE :=  XH_DBG_NORM XDEBUG_LEVEL_FATAL_ENABLE XDEBUG_LEVEL_ERROR_ENABLE XDEBUG_LEVEL_WARNING_ENABLE  XDEBUG_LEVEL_CAUTION_ENABLE XDEBUG_LEVEL_MILESTONE_ENABLE XDEBUG_LEVEL_LOW_REPORT_ENABLE XDEBUG_LEVEL_HIGH_REPORT_ENABLE XDEBUG_LEVEL_ALL_OLD_ENABLE XDEBUG_LEVEL_MSG_ENABLE XDEBUG_LEVEL_API_ENABLE XDEBUG_LEVEL_EVN_ENABLE

ifeq  ($(LLT_TESTING), NON_TS)
    COMPONENT_CC_DEFINES += LLT_NON_TS  
else ifeq ($(LLT_TESTING), OTT)
   COMPONENT_CC_DEFINES += LLT_OTT
else ifeq ($(LLT_TESTING), GET_MULTICAST)
   COMPONENT_CC_DEFINES += LLT_GET_MULTICAST 
else ifeq ($(LLT_TESTING), DTT)
   COMPONENT_CC_DEFINES += LLT_DTT
else ifeq ($(LLT_TESTING), DRM)
   COMPONENT_CC_DEFINES += LLT_DRM
ifeq ($(FEATURE_VG_SESSION_SUPPORT),used)
    COMPONENT_CC_DEFINES += LLT_VGV_DRM
else
    COMPONENT_CC_DEFINES += LLT_VERIFIER_DRM
endif
endif
ifeq ($(NDS_BUILD_TYPE), debug)
   COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG)
endif
ifeq ($(NDS_BUILD_TYPE), debug_fld)
   COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG)
endif
ifeq ($(NDS_BUILD_TYPE), release)
    COMPONENT_CC_DEFINES += XDEBUG_CONFIG_DIRECT_PRINTF=printf
   COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_RELEASE)
endif
ifeq ($(LLT_INDEPENDENT_FLM),true)
     COMPONENT_CC_DEFINES +=INDEPENDENT_FLM
endif
COMPONENT_CC_DEFINES += HDISHIM_USED
COMPONENT_CC_DEFINES += SAT_FRONTEND_SUPPORTED
#COMPONENT_CC_DEFINES += PACE_ONLY
#COMPONENT_CC_DEFINES += CABLE_FRONTEND_SUPPORTED

ifeq ($(FEATURE_DRM_OTT_SUPPORT),used)
    COMPONENT_CC_DEFINES += LLT_DRM_OTT
endif

ifeq ($(FEATURE_DRM_PLAYREADY_SUPPORT),used)
    COMPONENT_CC_DEFINES += LLT_DRM_PLAYREADY
endif

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS := ../inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtvharm_g4/target/inc/
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_network_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_HDI_CDI_SHIM_2_0)/code/common/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_CDI)

ifeq ($(XADS), on)
COMPONENT_CC_DEFINES += XTVSER_FEATURE_XADS
endif

ifeq ($(LLT_CLIENT), MS_CUNIT)
	COMPONENT_CC_DEFINES += MS_CUNIT_CLIENT
	COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/mediastreamer/test/cunit/inc
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################


