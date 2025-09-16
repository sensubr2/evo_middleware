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
#  Description  :  Script to compile xtvfs_utils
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
#  COMPONENT_OUTPUT_PATH                Path where the library will be stored
#  BUILD_SYSTEM                         FUSION for fusion/darwin build system
#  INCLUDE_DIR                          directory in COMPONENTS_DIR for subcomponents include files
#  XTVFS_BUILD_DIR                      Target directory, where to copy the utility
#  XTVFS_UTIL_DIR                       NDS subdirectory, where the utility is build 
#  CLEARTOOL                            command to call cleartool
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

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
BUILD_SYSTEM := FUSION
else
BUILD_SYSTEM := XTV6
endif


export BUILD_SYSTEM INCLUDE_DIR COMPONENT_CC_DEFINES

$(warning WARNING NDS_PLATFORM = $(NDS_PLATFORM))
$(warning WARNING BUILD_SYSTEM = $(BUILD_SYSTEM))


ifneq ($(BUILD_SYSTEM), FUSION)
endif
#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to 
# be updated
#*********************************************************

export COMPONENT_NAME

COMPONENT_NAME:=xtvfs_utils
COMPONENT_OUTPUT_PATH:=/processes/

#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_OPTIONS_ADD    :=
COMPONENT_CC_OPTIONS_REMOVE :=


#
# some default variables that define which source files will be compiled
#
ENABLE_DISK=true
ENABLE_PVR=true

#
# include list of source files
#
ifeq ($(BUILD_SYSTEM), FUSION)
	include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
	#for FUSION compilation, XTVFS_3TB is used to pass information about > 2 TB support.
	# if < 2TB  then XTVFS_3TB = 2TB
	# if > 2TB  then XTVFS_3TB = 3TB
	ifeq ($(XTVFS_3TB), 3TB)
		COMPONENT_CC_DEFINES += XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB
	endif
endif
include src.mk


#
# import the defines from mediastreamer src.mk variables to fusion2 variables
#
include ../../xtvfs_definitions.mk


COMPONENT_CC_DEFINES+=$(CPPDEFINES) 
COMPONENT_INCLUDE_PATHS+=$(CPPINCLUDES)
COMPONENT_C_FILES+=$(addprefix src/, $(SRCS))

COMPONENT_CC_DEFINES+=XTVFS_CONFIG_POSIX_IO
COMPONENT_CC_DEFINES+=XTVSER_FEATURE_XTVFS_TEST_SUPPORT 

#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************
# main comp
#COMPONENT_SOURCE_LIBRARIES+=xtvfs linuxportinglayer
COMPONENT_SOURCE_LIBRARIES := \
    mpeg_standard \
    ertfs \
    extmanager \
    fat \
    freespace \
    infrastructure \
    powermngr \
    xtvfs_api \
    xtvfs_low \
    xtvfs_low_disk \
    xtvfs_test_support \
    msd\
    lnx

#    linuxportinglayer \
#    xtvfs_task \

COMPONENT_CC_DEFINES+=XTVFS_LNX_PLATFORM
ifeq ($(NDS_BUILD_TYPE), debug)
    COMPONENT_CC_DEFINES += XDEBUG_LAB_COMPILE_LEVEL 
else
	ifeq ($(NDS_BUILD_TYPE), release_dbg)
		COMPONENT_CC_DEFINES += XDEBUG_LEVEL_FATAL_ENABLE XDEBUG_LEVEL_ERROR_ENABLE XDEBUG_LEVEL_WARNING_ENABLE
	else
		COMPONENT_CC_DEFINES += XTVFS_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE
	endif
endif

#*********************************************************
# Include paths for this component
#*********************************************************
ifeq ($(BUILD_SYSTEM), FUSION)
INCLUDE_DIR := file_systems/xtvfs/src
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/file_systems/xtvfs/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/file_systems/xtvfs/src/export
COMPONENT_CC_DEFINES+=FUSION
else
INCLUDE_DIR := $(XTV_PATH)/xtvser/xtvfs
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
endif

# set warnings as errors
ifeq ($(BUILD_SYSTEM), nwnp)
COMPONENT_CC_OPTIONS_ADD+=/WX
# in vs8 ignore warnings of unsafe function
ifeq ($(VS), _vs8)
COMPONENT_CC_OPTIONS_ADD+=/wd4996
endif
# not nwnp (FUSION/MOR)
else
ifneq ($(ENABLE_LP64_SUPPORT), used)
COMPONENT_CC_OPTIONS_ADD+=-Werror
endif
endif

export COMPONENT_CC_OPTIONS_ADD

COMPONENT_HELPER_LIBS=none
#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************


ifeq ($(findstring bcm, $(NDS_PLATFORM)), bcm)
    ifeq ($(NDS_HOST), linux)
        NFS_BUILD_DIR:=/mnt/ms/stb_storage/7401_fs/build/$(USER)
    else
        ifeq ($(NDS_HOST), win32)
            NFS_BUILD_DIR=//homenet/mnt_ms/stb_storage/7401_fs/build/$(USER)
        endif
   endif 
endif

ifeq ($(BUILD_SYSTEM), FUSION)
    XTVFS_BUILD_DIR := $(NDS_ROOT)/../lib/SAM_BCM_MIPS4K_DARWIN_LNUX_02/linux/$(NDS_BUILD_TYPE)
	XTVFS_UTIL_DIR := bin/$(COMPONENT_NAME)
	CLEARTOOL := /usr/atria/bin/cleartool
else
    PLATFORM_PROCESS_LIBRARIES := \
       -all $(NDS_ROOT)/platforms/$(NDS_PLATFORM)/lib/toto$(PLATFORM_LIB_SUFFIX) \
       $(NDS_ROOT)/platforms/$(NDS_PLATFORM)/lib/libc$(PLATFORM_LIB_SUFFIX) \
       $(NDS_ROOT)/platforms/$(NDS_PLATFORM)/lib/atol$(PLATFORM_LIB_SUFFIX)

    XTVFS_BUILD_DIR:=$(NFS_BUILD_DIR)
	XTVFS_UTIL_DIR := 
	CLEARTOOL := echo
endif




include $(NDS_ROOT)/process.mk

ifeq ($(findstring bcm, $(NDS_PLATFORM)), bcm)
LOCAL_PLATFORM_LD += -Xlinker -static
endif

###################
# End of makefile #
###################
