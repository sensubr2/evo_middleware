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
ifeq ($(BUILD_SYSTEM), )
BUILD_SYSTEM := XTV6

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
BUILD_SYSTEM := FUSION
endif

ifeq ($(findstring DARWIN, $(NDS_PLATFORM)), DARWIN)
BUILD_SYSTEM := FUSION
endif

ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_NATIVE)
BUILD_SYSTEM := FUSION
endif
endif

export BUILD_SYSTEM INCLUDE_DIR COMPONENT_CC_DEFINES COMPONENTS_DIR XTVFS_COMPONENTS_DIR

$(warning WARNING NDS_PLATFORM = $(NDS_PLATFORM))
$(warning WARNING BUILD_SYSTEM = $(BUILD_SYSTEM))

ifeq ($(BUILD_SYSTEM), MOR)
  XTVFS_COMPONENTS_DIR := $(NDS_ROOT)/components/xtv
else
  ifeq ($(COMPONENTS_DIR), )
    XTVFS_COMPONENTS_DIR:=$(NDS_ROOT)/components
    COMPONENTS_DIR:=$(XTVFS_COMPONENTS_DIR) 
  else
    XTVFS_COMPONENTS_DIR:=$(COMPONENTS_DIR)
  endif
endif
$(warning WARNING XTVFS_COMPONENTS_DIR = $(XTVFS_COMPONENTS_DIR))
$(warning WARNING COMPONENTS_DIR = $(COMPONENTS_DIR))

COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES
#*********************************************************
# Compiler defines for this component
#*********************************************************
ifeq ($(BUILD_SYSTEM), FUSION)
COMPONENT_CC_OPTIONS_ADD    := -g 
COMPONENT_CC_OPTIONS_REMOVE := -static
else
COMPONENT_CC_OPTIONS_ADD    := -g -static
COMPONENT_CC_OPTIONS_REMOVE :=
endif
#
# include list of source files
#
COMPONENT_NAME:=xtvfs_process
ifeq ($(BUILD_SYSTEM), FUSION)
TEST_KERN_LIB := YES
NDS_TEST_KERN_LIB := YES
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
endif
COMPONENT_OUTPUT_PATH=../processes/xtvfs
include src.mk

POSIX_SUBSET:=NO

ifeq ($(BUILD_SYSTEM), FUSION)
	COMPONENT_CC_DEFINES+=XTVFS_UNIT XI64IMPLEMENTATION=h XI64_CONST CONST=const  
	COMPONENT_CC_DEFINES += USE_FAKE_XDEBUG  FUSION XDEBUG_LAB_COMPILE_LEVEL XTVFS_PROC_FEATURE
	COMPONENT_INCLUDE_PATHS+=$(XTVFS_COMPONENTS_DIR)/file_systems/xtvfs/inc 
	COMPONENT_INCLUDE_PATHS+=$(XTVFS_COMPONENTS_DIR)/file_systems/xtvfs/src/infrastructure/inc 
	COMPONENT_INCLUDE_PATHS+=$(XTVFS_COMPONENTS_DIR)/file_systems/xtvfs/src/platform/lnx/inc 
else
	ifeq ($(BUILD_SYSTEM), MOR)
    # enable openning 2 devices for dats test and expansion disk test
		COMPONENT_CC_DEFINES += MOR_TEST
	else
		COMPONENT_CC_DEFINES += XTVFS_DISK_EMULATION_ENABLE
	endif
endif
COMPONENT_CC_DEFINES += ROOT_DIR_CPY_TEST

COMPONENT_CC_DEFINES += XDEBUG_CONFIG_DIRECT_PRINTF=printf
COMPONENT_CC_DEFINES += EXTERNAL_DISK_TEST

COMPONENT_CC_DEFINES += XTVFS_UNIT

#
# import the defines from mediastreamer src.mk variables to fusion2 variables
#
COMPONENT_CC_DEFINES+=$(CPPDEFINES) 
COMPONENT_INCLUDE_PATHS+=$(CPPINCLUDES)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS+= ../inc
COMPONENT_C_FILES+=$(addprefix src/, $(SRCS))

ifeq ($(NDS_BUILD_TYPE), debug)
    COMPONENT_CC_DEFINES += DEBUG
    COMPONENT_CC_DEFINES += XDEBUG_LAB_COMPILE_LEVEL
endif

ifeq ($(NDS_BUILD_TYPE), release_dbg)
    COMPONENT_CC_DEFINES += DEBUG
    COMPONENT_CC_DEFINES += XDEBUG_LEVEL_MILESTONE_ENABLE XDEBUG_LEVEL_WARNING_ENABLE XDEBUG_LEVEL_ERROR_ENABLE XDEBUG_LEVEL_FATAL_ENABLE
endif

COMPONENT_CC_DEFINES+=GMS_IN_COMPONENT_MODE

COMPONENT_SOURCE_LIBRARIES += tools_cunit
ifeq ($(BUILD_SYSTEM), FUSION)
COMPONENT_SOURCE_LIBRARIES += fs_fos
COMPONENT_SOURCE_LIBRARIES += xi64
COMPONENT_INCLUDE_PATHS+=$(XTVFS_COMPONENTS_DIR)/file_systems/xtvfs/inc 
else
COMPONENT_SOURCE_LIBRARIES += xosglue
COMPONENT_SOURCE_LIBRARIES += xdat
COMPONENT_SOURCE_LIBRARIES += xtvfs
COMPONENT_SOURCE_LIBRARIES += xdebug$(DT)
COMPONENT_SOURCE_LIBRARIES += xutils
COMPONENT_CC_DEFINES += NWNP_XUTILS_COMPONENT_COMPILES
COMPONENT_SOURCE_LIBRARIES += xstubs_middleware
endif

ifeq ($(BUILD_SYSTEM), MOR)
COMPONENT_SOURCE_LIBRARIES += ucos_wrap
endif

ifeq ($(BUILD_SYSTEM), FUSION)
include $(XTVFS_COMPONENTS_DIR)/file_systems/xtvfs/test/cunit/cunit_libraries.mk
else
include $(XTVFS_COMPONENTS_DIR)/xtvser/xtvfs/test/cunit/cunit_libraries.mk
endif

$(warning WARNING COMPONENT_INCLUDE_PATHS = $(COMPONENT_INCLUDE_PATHS))
include $(NDS_ROOT)/process.mk

ifeq ($(findstring BCM, $(NDS_PLATFORM)), BCM)
ifneq ($(BUILD_SYSTEM), FUSION)
LOCAL_PLATFORM_LD += -Xlinker -static
endif
endif

###################
# End of makefile #
###################

