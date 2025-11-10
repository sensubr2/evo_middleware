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
COMPONENT_NAME := servmon

#*********************************************************
# Compiler defines for this component
#*********************************************************
#COMPONENT_CC_DEFINES :=
ifeq ($(FEATURE_PVR_SUPPORT),used)
#ULive01753172: Need to make below switch behaviour as genericfor all PVR project
COMPONENT_CC_DEFINES+=HANDLE_PMT_UPDATE_DURING_RECORD
endif

ifeq ($(FEATURE_FP_LED_MULTIBLINK),used)
COMPONENT_CC_DEFINES+=ENABLE_FP_LED_MULTIBLINK
endif

ifeq ($(FEATURE_USB_CAM),used)
COMPONENT_CC_DEFINES+=ENABLE_USBCAM_SUPPORT
endif


#*********************************************************
# Include paths for this component
#*********************************************************
#COMPONENT_INCLUDE_PATHS :=
ifeq ($(DVBT2_CUNIT_TEST_ENABLE), used)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/servmon/test/dvbt2_test
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/servmon/code
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/cunit/code
endif
ifeq ($(FEATURE_CLOSED_CAPTIONS),used)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/captions/code
endif
ifeq ($(FEATURE_USB_CAM),used)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/xtvsupt/code
endif

ifeq ($(RCE_CUNIT_TEST_ENABLE), used)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/servmon/test/GrabScreen_test
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/servmon/code
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/cunit/code
endif

ifeq ($(FEATURE_REMOTEDIAG_PANORAMA),used)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_panorama_agent_server)/evo
endif

ifeq ($(FEATURE_USE_AVCU_WITH_LIBCURL),used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_avcu)
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################


