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
COMPONENT_NAME:=sam
ifeq ($(BUILD_SYSTEM), FUSION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
endif
COMPONENT_OUTPUT_PATH=../processes/sam
include src.mk

POSIX_SUBSET:=NO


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
COMPONENT_INCLUDE_PATHS += ../cunit/inc
COMPONENT_INCLUDE_PATHS += ../../inc
COMPONENT_INCLUDE_PATHS += ../../../xosglue/posix/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/pcdb/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtv_stubs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtv_stubs/TR_iface/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtvser_test_utils/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtvser_test_utils/test/test_support
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtv_stubs/src/TR_Stubs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtv_stubs/src/CI_Stubs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtv_stubs/src/ClientDataUtils_Stubs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtv_stubs/src/ManualTimeUtils_Stubs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtv_stubs/src/ManualSetup_Stubs/inc
#COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xstubs_middleware/inc

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/mediastreamer/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xtvfs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/ara/client/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/ara/server/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/ara/common/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/sam/test/cunit/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/sam/export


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

COMPONENT_SOURCE_LIBRARIES := sam
COMPONENT_SOURCE_LIBRARIES += tools_cunit
COMPONENT_SOURCE_LIBRARIES += xdebug$(DT)
COMPONENT_SOURCE_LIBRARIES += xtvser_test_utils
COMPONENT_SOURCE_LIBRARIES += xstubs_middleware
COMPONENT_SOURCE_LIBRARIES += xosglue

include $(NDS_ROOT)/process.mk

ifeq ($(findstring BCM, $(NDS_PLATFORM)), BCM)
LOCAL_PLATFORM_LD += -Xlinker -static
endif

###################
# End of makefile #
###################

