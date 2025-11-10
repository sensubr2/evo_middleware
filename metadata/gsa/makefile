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
#  File Name    :  Makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile  Global Search Aggregator library component
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision: 1.1 $$Author: Akshay R $$Date: 14/07/2010 10:40:17 $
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

#This is to get the directory path listing for the different components

-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
    GSA_MIDDLEWARE:=fusion
else
    LIBRARIES_MAKEDIR_plugin := $(LIBRARIES_SRCDIR_gsa)/plugin
    LIBRARIES_OUTDIR_plugin :=  $(LIBRARIES_SRCDIR_gsa)/plugin

    COMPONENTS_DIR:= $(NDS_ROOT)/components
    SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_gsa)
    GSA_MIDDLEWARE:=evolution
endif

SOURCE_OFFSET:=src
PORT_OFFSET:=port
TEST_OFFSET:=test

include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := gsa

#*********************************************************
# List of libraries required by this component:
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
ifneq ($(NDS_BUILD_SYSTEM), FUSION)
ifeq ($(FEATURE_PCDB_SUPPORT),used)
COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES
COMPONENT_SOURCE_LIBRARIES:=plugin
else ifeq ($(FEATURE_LOCALSI_PLUGIN), used)
COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES
COMPONENT_SOURCE_LIBRARIES:=plugin
endif
endif
#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES:=

# This configuration defines will be used only in Evolution.
ifneq ($(NDS_BUILD_SYSTEM), FUSION)
# Default value of GSA maximum content identifier length
COMPONENT_CC_DEFINES+=GSA_DEFAULT_MAX_CONTENT_IDENTIFIER_LEN=64U
endif

ifeq ($(NDS_BUILD_TYPE),debug)
ifneq ($(NDS_BUILD_SYSTEM), FUSION)
DIAG_DEBUG_LEVEL:=9
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DIAG_DEBUG_LEVEL)
endif
COMPONENT_CC_DEFINES+=GSA_COMPONENT_ENABLE_DEBUG_TRACE
endif

ifeq ($(ENABLE_LP64_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_LP64_SUPPORT
endif
#*********************************************************
# Include paths for this component
#*********************************************************
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
	COMPONENT_INCLUDE_PATHS:= \
	$(COMPONENTS_DIR)/system_libraries/diag/inc \
	$(COMPONENTS_DIR)/system_libraries/memman/inc \
	$(COMPONENTS_DIR)/system_libraries/systemcommon/inc \
	$(COMPONENTS_DIR)/system_libraries/systemalarm/inc \
	$(COMPONENTS_DIR)/system_libraries/systemtime/inc \
	$(COMPONENTS_DIR)/system_libraries/systemlocator/inc \
	$(COMPONENTS_DIR)/system_libraries/systemobject/inc \
	$(COMPONENTS_DIR)/system_libraries/systemobject/mock/inc \
	$(COMPONENTS_DIR)/system_libraries/systemlang/inc \
	$(COMPONENTS_DIR)/system_libraries/systemitc/inc \
	$(COMPONENTS_DIR)/system_libraries/systemstring/inc \
	$(COMPONENTS_DIR)/system_libraries/systemutil/inc \
	$(COMPONENTS_DIR)/common_middleware/mh_gsa/inc \
	$(COMPONENTS_DIR)/common_middleware/mh_gsa/src/inc \
	$(COMPONENTS_DIR)/common_middleware/mh_gsa/port/fusion/inc \
	$(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc \
	$(COMPONENTS_DIR)/tests/CUnit-2.0-2/CUnit/Headers \
	$(COMPONENTS_DIR)/system_libraries/systemconfig/inc
else
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_gsa)
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_gsa)/src/inc
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_gsa)/port/evolution/inc
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_msp)
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_common_utils)
	#CMCF Include
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

