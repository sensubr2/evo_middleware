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

#.EXPORT_ALL_VARIABLES:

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
include src.mk
COMPONENT_NAME:=xtvfs_format
ifeq ($(BUILD_SYSTEM), FUSION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
endif
COMPONENT_OUTPUT_PATH=../processes/xtvfs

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
COMPONENT_CC_DEFINES+=XTVFS_CONFIG_POSIX_IO 
#BSKY_NO_RECOVERY

#
# import the defines from mediastreamer src.mk variables to fusion2 variables
#
COMPONENT_CC_DEFINES+=$(CPPDEFINES) 
COMPONENT_INCLUDE_PATHS+=$(CPPINCLUDES)
COMPONENT_C_FILES+=$(addprefix src/, $(SRCS))

ifneq ($(NDS_BUILD_TYPE), release)
    COMPONENT_CC_DEFINES += DEBUG
endif

ifeq ($(NDS_PLATFORM), nwnp)
PLATFORM = ms
else
PLATFORM = lnx
endif

COMPONENT_SOURCE_LIBRARIES := \
    xosglue$(BOXTYPE)$(IP) \
    mpeg_standard \
    ertfs \
    extmanager \
    fat \
    freespace \
    infrastructure \
    powermngr \
    xtvfs_api \
    xtvfs_low \
    xtvfs_task \
    $(PLATFORM)

COMPONENT_SOURCE_LIBRARIES += tools_cunit
COMPONENT_SOURCE_LIBRARIES += xdebug$(DT)


$(warning WARNING PLATFORM = $(PLATFORM))
include $(COMPONENTS_DIR)/xtvser/xtvfs/test/cunit/cunit_libraries.mk
XTVFS_LIBRARIES_MAKEDIR = $(XTV_PATH)/xtvser/xtvfs
include $(COMPONENTS_DIR)/xtvser/xtvfs/XtvfsFormat/test/cunit/libraries.mk
$(warning WARNING PLATFORM = $(PLATFORM))

include $(NDS_ROOT)/process.mk
#*********************************************************
# Include paths for this component
#*********************************************************
ifeq ($(BUILD_SYSTEM), FUSION)
INCLUDE_DIR := file_systems/xtvfs/src
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/file_systems/xtvfs/inc
else
INCLUDE_DIR := $(XTV_PATH)/xtvser/xtvfs
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/xtv/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/xtv/xtvser/inc
endif


ifeq ($(findstring BCM, $(NDS_PLATFORM)), BCM)
LOCAL_PLATFORM_LD += -Xlinker -static
endif

###################
# End of makefile #
###################

