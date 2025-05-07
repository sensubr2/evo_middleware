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

ifeq ($(findstring DARWIN, $(NDS_PLATFORM)), DARWIN)
BUILD_SYSTEM := FUSION
endif

ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_NATIVE)
BUILD_SYSTEM := FUSION
endif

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
COMPONENT_NAME:=pcdb
COMPONENT_OUTPUT_PATH=../processes/pcdb
include src.mk

POSIX_SUBSET:=NO

FEATURE_RICH_METADATA_STORAGE_IN_DISK:=used
PROJECT_FEATURE+=FEATURE_RICH_METADATA_STORAGE_IN_DISK:=used

FEATURE_LIVE_DB_SUPPORT:=used
PROJECT_FEATURE+=FEATURE_LIVE_DB_SUPPORT:=used

# to be used for GSA test cases
#FEATURE_GLOBAL_SEARCH:=used
#PROJECT_FEATURE+=FEATURE_GLOBAL_SEARCH:=used
export PROJECT_FEATURE:=$(PROJECT_FEATURE)
#
# import the defines from mediastreamer src.mk variables to fusion2 variables
#
COMPONENT_CC_DEFINES+=$(CPPDEFINES) 
COMPONENT_INCLUDE_PATHS+=$(CPPINCLUDES)
#*********************************************************
# More Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/tools/CUnit-2.1-0/CUnit/Headers
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/tools/CUnit-2.1-0/CUnit/Sources/Framework
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/tools/CUnit-2.1-0/Headers

COMPONENT_INCLUDE_PATHS += .
COMPONENT_INCLUDE_PATHS += ../inc
COMPONENT_INCLUDE_PATHS += ../cunit/inc
COMPONENT_INCLUDE_PATHS += ../cunit/inc/cmcf_gsa
COMPONENT_INCLUDE_PATHS += ../cunit/inc/psclite
COMPONENT_INCLUDE_PATHS += ../../../inc/mor
COMPONENT_INCLUDE_PATHS += ../../../inc
COMPONENT_INCLUDE_PATHS += ../../../pcdb/inc
COMPONENT_INCLUDE_PATHS += ../../../pcdb/export
COMPONENT_INCLUDE_PATHS += ../../../pcdb/test/cunit/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xutils/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xdebug/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xpsched/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xosglue/posix/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xosglue/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xosglue/export
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xosglue/general/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xcatalog/export/mor
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtv_stubs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtv_stubs/TR_iface/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtvser_test_utils/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtvser_test_utils/test/test_support
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtv_stubs/src/TR_Stubs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtv_stubs/src/CI_Stubs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtv_stubs/src/ClientDataUtils_Stubs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtv_stubs/src/ManualTimeUtils_Stubs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtv_stubs/src/ManualSetup_Stubs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xstubs_middleware/inc
#COMPONENT_INCLUDE_PATHS += C:/Program\ Files/Microsoft\ SDKs/Windows/v6.0A/include

COMPONENT_C_FILES+=$(addprefix src/, $(SRCS))

COMPONENT_CC_DEFINES += XQUOTA_USE_XTVFS_HIDDEN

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

COMPONENT_SOURCE_LIBRARIES :=
COMPONENT_SOURCE_LIBRARIES += pcdb
#COMPONENT_SOURCE_LIBRARIES += xstubs_middleware
COMPONENT_SOURCE_LIBRARIES += tools_cunit
#COMPONENT_SOURCE_LIBRARIES += xdebug$(DT)
#COMPONENT_SOURCE_LIBRARIES += xtvser_test_utils
COMPONENT_SOURCE_LIBRARIES += xosglue

include $(NDS_ROOT)/process.mk

$(shell /bin/sh copy_db.sh)

ifeq ($(findstring BCM, $(NDS_PLATFORM)), BCM)
LOCAL_PLATFORM_LD += -Xlinker -static
endif

###################
# End of makefile #
###################



