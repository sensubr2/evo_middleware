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
COMPONENT_NAME:=xdevman_process
ifeq ($(BUILD_SYSTEM), FUSION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
endif
COMPONENT_OUTPUT_PATH=../processes/xdevman
include src.mk

POSIX_SUBSET:=NO

ifeq ($(BUILD_SYSTEM), FUSION)
COMPONENT_CC_DEFINES+=XTVFS_CONFIG_POSIX_IO XTVFS_UNIT XI64IMPLEMENTATION=h XI64_CONST CONST=const  
COMPONENT_CC_DEFINES += USE_FAKE_XDEBUG
else
COMPONENT_CC_DEFINES += EXTERNAL_DISK_TEST
endif
COMPONENT_CC_DEFINES += EXTERNAL_DISK_MERGE_PHASE
#COMPONENT_CC_DEFINES += XTVFS_NOT_KERNEL_TESTS
#COMPONENT_CC_DEFINES += XTVFS_NORMAL_TESTS
COMPONENT_CC_DEFINES += XTVFS_FAST_TESTS

COMPONENT_CC_DEFINES += XTVFS_UNIT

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
COMPONENT_INCLUDE_PATHS += ../../inc
COMPONENT_INCLUDE_PATHS += ../../../xutils/inc
COMPONENT_INCLUDE_PATHS += ../../../xpvr/inc
COMPONENT_INCLUDE_PATHS += ../cunit/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtv_stubs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtv_stubs/TR_iface/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtvser_test_utils/export
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtvser_test_utils/test/test_support
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtv_stubs/src/TR_Stubs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtv_stubs/src/CI_Stubs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtv_stubs/src/ClientDataUtils_Stubs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/pdm/inc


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
COMPONENT_SOURCE_LIBRARIES += xdebug$(DT)

#COMPONENT_SOURCE_LIBRARIES += xstubs_ca
COMPONENT_SOURCE_LIBRARIES += xstubs_middleware
COMPONENT_SOURCE_LIBRARIES += xtvser_test_utils
#COMPONENT_SOURCE_LIBRARIES += xtv_stubs

#COMPONENT_SOURCE_LIBRARIES += xcatalog
#COMPONENT_SOURCE_LIBRARIES += xpvr
#COMPONENT_SOURCE_LIBRARIES += xpsched 
#COMPONENT_SOURCE_LIBRARIES += xinit 
#COMPONENT_SOURCE_LIBRARIES += xtv_version 
#COMPONENT_SOURCE_LIBRARIES += cridres 
#COMPONENT_SOURCE_LIBRARIES += mdi 
#COMPONENT_SOURCE_LIBRARIES += rhl 
#COMPONENT_SOURCE_LIBRARIES += xclient 
#COMPONENT_SOURCE_LIBRARIES += rcm 
#COMPONENT_SOURCE_LIBRARIES += xpush 
#COMPONENT_SOURCE_LIBRARIES += xutils 
COMPONENT_SOURCE_LIBRARIES += deviceman 
#COMPONENT_SOURCE_LIBRARIES += newbdom 
#COMPONENT_SOURCE_LIBRARIES += series
#COMPONENT_SOURCE_LIBRARIES += xdb 
#COMPONENT_SOURCE_LIBRARIES += xsetup 
#COMPONENT_SOURCE_LIBRARIES += rembook 
#COMPONENT_SOURCE_LIBRARIES += bgtask
#COMPONENT_SOURCE_LIBRARIES += xdat
#COMPONENT_SOURCE_LIBRARIES += xutils_high
#COMPONENT_SOURCE_LIBRARIES += xtvfs
COMPONENT_SOURCE_LIBRARIES += xosglue

#ifeq ($(NDS_PROJECT),orchid)
#COMPONENT_SOURCE_LIBRARIES += sqlite
#COMPONENT_SOURCE_LIBRARIES += pdm
#endif



include $(NDS_ROOT)/process.mk

ifeq ($(findstring BCM, $(NDS_PLATFORM)), BCM)
LOCAL_PLATFORM_LD += -Xlinker -static
endif

###################
# End of makefile #
###################

