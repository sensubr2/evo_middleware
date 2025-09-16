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

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := ms_test_mor

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES :=  
COMPONENT_CC_DEFINES_DEBUG :=

ifeq ($(NDS_BUILD_TYPE), debug)
   COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG) 
endif
ifeq ($(NDS_BUILD_TYPE), debug_fld)
   COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG)
endif
ifeq ($(NDS_BUILD_TYPE), release)
   COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_RELEASE)
endif

COMPONENT_CC_DEFINES += HDISHIM_USED
COMPONENT_CC_DEFINES += SAT_FRONTEND_SUPPORTED
COMPONENT_CC_DEFINES += DBG_VIA_PRINTF
COMPONENT_CC_DEFINES += INC_VERIFIER
COMPONENT_CC_DEFINES += USING_TDATE
#COMPONENT_CC_DEFINES += PACE_ONLY
#COMPONENT_CC_DEFINES += CABLE_FRONTEND_SUPPORTED

ifdef CDI_ISSUE_10_SUPPORT
ifeq ($(CDI_ISSUE_10_SUPPORT), true)
COMPONENT_CC_DEFINES+= CDI_ISSUE_10_SUPPORT
else
ifneq ($(CDI_ISSUE_10_SUPPORT), false) 
$(warning "CDI_ISSUE_10_SUPPORT=$(CDI_ISSUE_10_SUPPORT)" is not valid)
endif
endif
endif

ifeq ($(DYNAMIC), on)
COMPONENT_CC_DEFINES += ENABLE_DYNAMIC
endif # DYNAMIC

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS := $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtvharm_g4/target/inc
COMPONENT_INCLUDE_PATHS += ../../inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/hdi4/INC
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/HDI_CDI_SHIM_2_0/code/common/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/ucos_wrap/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/api_4_0/inc/
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/interactiveheaders

#for PDL download we call ms.h and ms_pdl.h from ms_test
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(XTV_PATH)/xtvser//mediastreamer/inc 
#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk


LOCAL_PLATFORM_CC_FLAGS := -Werror $(filter-out -Wshadow, $(LOCAL_PLATFORM_CC_FLAGS))


###################
# End of makefile #
###################


