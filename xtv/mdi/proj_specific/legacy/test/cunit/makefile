#############################################################################
#  Copyright (c) 2006  : NDS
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
#                   Compiler defines for this component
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
BUILD_SYSTEM := XTV6


export BUILD_SYSTEM INCLUDE_DIR COMPONENT_CC_DEFINES

$(warning WARNING NDS_PLATFORM = $(NDS_PLATFORM))
$(warning WARNING BUILD_SYSTEM = $(BUILD_SYSTEM))

COMPONENTS_DIR:=$(NDS_ROOT)/components

COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES
#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_OPTIONS_ADD    :=
COMPONENT_CC_OPTIONS_REMOVE :=
#
# include list of source files
#
COMPONENT_NAME:=mdi_process

COMPONENT_OUTPUT_PATH=../processes/mdi
include src.mk

POSIX_SUBSET:=NO

#
# import the defines from mediastreamer src.mk variables to fusion2 variables
#
COMPONENT_CC_DEFINES+=$(CPPDEFINES) 
COMPONENT_INCLUDE_PATHS+=$(CPPINCLUDES)

#(syntax: checking if found string is NOT equal to empty string)
#define META_BUILD_ES_PES_INDEXING only if XTVSER_FEATURE_MDI_ES_PES_INDEXING is present in project_defines
ifneq ($(findstring XTVSER_FEATURE_MDI_ES_PES_INDEXING,${PROJECT_DEFINES}),)
COMPONENT_CC_DEFINES += META_BUILD_ES_PES_INDEXING
endif

#(syntax: checking if found string is NOT equal to empty string)
#define META_BUILD_PACKET_ACQUISITION only if XTVSER_FEATURE_MDI_PACKET_ACQUISITION is present in project_defines
ifneq ($(findstring XTVSER_FEATURE_MDI_PACKET_ACQUISITION,${PROJECT_DEFINES}),)
COMPONENT_CC_DEFINES += META_BUILD_PACKET_ACQUISITION
endif

ifneq ($(findstring XTVSER_FEATURE_MDI_MPEG4,${PROJECT_DEFINES}),)
COMPONENT_CC_DEFINES += META_BUILD_IFRAME_AVC_SKYHD
endif

ifneq ($(findstring XTVSER_FEATURE_BDL,${PROJECT_DEFINES}),)
  COMPONENT_CC_DEFINES += META_BDL 
endif

#(syntax: checking if found string is NOT equal to empty string)
ifneq ($(findstring XTVSER_FEATURE_PVR_WITH_DRM,${PROJECT_DEFINES}),)
  COMPONENT_CC_DEFINES += META_SUPPORT_STORE_DRM_DATA
endif

#*********************************************************
# More Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/mdi/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/mdi/export
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/mdi/test/cunit/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtv_stubs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtv_stubs/TR_iface/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtvser_test_utils/export
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtv_stubs/src/TR_Stubs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtv_stubs/src/CI_Stubs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xstubs_middleware/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/tools/CUnit-2.1-0/CUnit/Headers


COMPONENT_C_FILES+=$(addprefix src/, $(SRCS))

ifneq ($(NDS_BUILD_TYPE), release)
    COMPONENT_CC_DEFINES += DEBUG
endif

ifeq ($(NDS_BUILD_TYPE), debug)
  COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG) XDEBUG_LAB_COMPILE_LEVEL
  ifeq ($(NDS_PLATFORM),mbot)
	COMPONENT_CC_OPTIONS_ADD=--quit_after_warnings
  endif
endif
ifeq ($(NDS_BUILD_TYPE), debug_fld)
  COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG) XDEBUG_FLD_COMPILE_LEVEL
endif

COMPONENT_SOURCE_LIBRARIES += tools_cunit
COMPONENT_SOURCE_LIBRARIES += xosglue
COMPONENT_SOURCE_LIBRARIES += xdat
COMPONENT_SOURCE_LIBRARIES += mdi
COMPONENT_SOURCE_LIBRARIES += rhl
COMPONENT_SOURCE_LIBRARIES += xtvfs
COMPONENT_SOURCE_LIBRARIES += xdebug$(DT)
COMPONENT_SOURCE_LIBRARIES += xstubs_middleware

include $(NDS_ROOT)/process.mk

ifeq ($(findstring BCM, $(NDS_PLATFORM)), BCM)
LOCAL_PLATFORM_LD += -Xlinker -static
endif

###################
# End of makefile #
###################

