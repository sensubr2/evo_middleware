MDM_FACADE=xtvfsmdmnocontext
BSKY_RECOVERY=
#Default values, 
 	FACADE=
	MPEG_STANDARD=dvb
	PLATFORM=lnx
######################
# XTVFS SUB MODULES  #                              
######################
XTVFS_LIBRARIES_MAKEDIR := $(XTV_PATH)/xtvser/xtvfs
XDEVMAN_LIBRARIES_MAKEDIR := $(INCLUDE_DIR)

LIBRARIES_MAKEDIR_xdevman_format := $(XDEVMAN_LIBRARIES_MAKEDIR)/tools/src
LIBRARIES_OUTDIR_xdevman_format  := $(XDEVMAN_LIBRARIES_MAKEDIR)/tools

LIBRARIES_MAKEDIR_xtvfs := $(XTVFS_LIBRARIES_MAKEDIR)
LIBRARIES_OUTDIR_xtvfs  := $(XTVFS_LIBRARIES_MAKEDIR)/../lib

LIBRARIES_MAKEDIR_$(FACADE) := $(XTVFS_LIBRARIES_MAKEDIR)/$(FACADE)/src
LIBRARIES_OUTDIR_$(FACADE) := $(XTVFS_LIBRARIES_MAKEDIR)/$(FACADE)

LIBRARIES_MAKEDIR_xtvfsmdmfacade := $(XTVFS_LIBRARIES_MAKEDIR)/xtvfsmdmfacade
LIBRARIES_OUTDIR_xtvfsmdmfacade := $(XTVFS_LIBRARIES_MAKEDIR)/xtvfsmdmfacade

LIBRARIES_MAKEDIR_$(MDM_FACADE) := $(XTVFS_LIBRARIES_MAKEDIR)/xtvfsmdmfacade/$(MDM_FACADE)/src
LIBRARIES_OUTDIR_$(MDM_FACADE) := $(XTVFS_LIBRARIES_MAKEDIR)/xtvfsmdmfacade/$(MDM_FACADE)

LIBRARIES_MAKEDIR_mpeg_standard := $(XTVFS_LIBRARIES_MAKEDIR)/mpeg_standard
LIBRARIES_OUTDIR_mpeg_standard := $(XTVFS_LIBRARIES_MAKEDIR)/mpeg_standard

LIBRARIES_MAKEDIR_mpeg_standard_dvb := $(XTVFS_LIBRARIES_MAKEDIR)/mpeg_standard/dvb/src
LIBRARIES_OUTDIR_mpeg_standard_dvb := $(XTVFS_LIBRARIES_MAKEDIR)/mpeg_standard/dvb

LIBRARIES_MAKEDIR_$(MPEG_STANDARD) := $(XTVFS_LIBRARIES_MAKEDIR)/mpeg_standard/$(MPEG_STANDARD)/src
LIBRARIES_OUTDIR_$(MPEG_STANDARD) := $(XTVFS_LIBRARIES_MAKEDIR)/mpeg_standard/$(MPEG_STANDARD)

LIBRARIES_MAKEDIR_ertfs := $(XTVFS_LIBRARIES_MAKEDIR)/ertfs/src
LIBRARIES_OUTDIR_ertfs := $(XTVFS_LIBRARIES_MAKEDIR)/ertfs

LIBRARIES_MAKEDIR_extmanager := $(XTVFS_LIBRARIES_MAKEDIR)/extmanager/src
LIBRARIES_OUTDIR_extmanager := $(XTVFS_LIBRARIES_MAKEDIR)/extmanager

LIBRARIES_MAKEDIR_fat := $(XTVFS_LIBRARIES_MAKEDIR)/fat/src
LIBRARIES_OUTDIR_fat := $(XTVFS_LIBRARIES_MAKEDIR)/fat

LIBRARIES_MAKEDIR_freespace := $(XTVFS_LIBRARIES_MAKEDIR)/freespace/src
LIBRARIES_OUTDIR_freespace := $(XTVFS_LIBRARIES_MAKEDIR)/freespace

LIBRARIES_MAKEDIR_infrastructure := $(XTVFS_LIBRARIES_MAKEDIR)/infrastructure/src
LIBRARIES_OUTDIR_infrastructure := $(XTVFS_LIBRARIES_MAKEDIR)/infrastructure

LIBRARIES_MAKEDIR_powermngr := $(XTVFS_LIBRARIES_MAKEDIR)/powermngr/src
LIBRARIES_OUTDIR_powermngr := $(XTVFS_LIBRARIES_MAKEDIR)/powermngr

LIBRARIES_MAKEDIR_powermngrstub := $(XTVFS_LIBRARIES_MAKEDIR)/powermngrstub/src
LIBRARIES_OUTDIR_powermngrstub := $(XTVFS_LIBRARIES_MAKEDIR)/powermngrstub

LIBRARIES_MAKEDIR_xtvfs_api := $(XTVFS_LIBRARIES_MAKEDIR)/xtvfs_api/src
LIBRARIES_OUTDIR_xtvfs_api := $(XTVFS_LIBRARIES_MAKEDIR)/xtvfs_api

LIBRARIES_MAKEDIR_xtvfs_low := $(XTVFS_LIBRARIES_MAKEDIR)/xtvfs_low/src
LIBRARIES_OUTDIR_xtvfs_low := $(XTVFS_LIBRARIES_MAKEDIR)/xtvfs_low

LIBRARIES_MAKEDIR_xtvfs_low_disk := $(XTVFS_LIBRARIES_MAKEDIR)/xtvfs_low_disk/src
LIBRARIES_OUTDIR_xtvfs_low_disk := $(XTVFS_LIBRARIES_MAKEDIR)/xtvfs_low_disk

LIBRARIES_MAKEDIR_xtvfs_task := $(XTVFS_LIBRARIES_MAKEDIR)/xtvfs_task/src
LIBRARIES_OUTDIR_xtvfs_task := $(XTVFS_LIBRARIES_MAKEDIR)/xtvfs_task

LIBRARIES_MAKEDIR_xtvfs_test_support := $(XTVFS_LIBRARIES_MAKEDIR)/xtvfs_test_support/src
LIBRARIES_OUTDIR_xtvfs_test_support := $(XTVFS_LIBRARIES_MAKEDIR)/xtvfs_test_support
LIBRARIES_MAKEDIR_msd := $(XTVFS_LIBRARIES_MAKEDIR)/msd/src
LIBRARIES_OUTDIR_msd := $(XTVFS_LIBRARIES_MAKEDIR)/msd

LIBRARIES_MAKEDIR_platform := $(XTVFS_LIBRARIES_MAKEDIR)/platform
LIBRARIES_OUTDIR_platform := $(XTVFS_LIBRARIES_MAKEDIR)/platform

LIBRARIES_MAKEDIR_$(PLATFORM) := $(XTVFS_LIBRARIES_MAKEDIR)/platform/$(PLATFORM)/src
LIBRARIES_OUTDIR_$(PLATFORM) := $(XTVFS_LIBRARIES_MAKEDIR)/platform/$(PLATFORM)

LIBRARIES_MAKEDIR_storage_helper_api := STORAGE_HELPER/src/storage_helper/src
LIBRARIES_OUTDIR_storage_helper_api := STORAGE_HELPER/lib

LIBRARIES_MAKEDIR_storage_osi_utilities_api := STORAGE_HELPER/src/storage_utilities/src
LIBRARIES_OUTDIR_storage_osi_utilities_api := STORAGE_HELPER/lib

LIBRARIES_MAKEDIR_utilities_helper_osi_api := UTILITIES_HELPER/src
LIBRARIES_OUTDIR_utilities_helper_osi_api := UTILITIES_HELPER/lib

#LIBRARIES_MAKEDIR_posix := $(XTVFS_LIBRARIES_MAKEDIR)/posix/src
#LIBRARIES_OUTDIR_posix := $(XTVFS_LIBRARIES_MAKEDIR)/posix

#LIBRARIES_MAKEDIR_linuxportinglayer := $(XTVFS_LIBRARIES_MAKEDIR)/linuxportinglayer/src
#LIBRARIES_OUTDIR_linuxportinglayer := $(XTVFS_LIBRARIES_MAKEDIR)/linuxportinglayer
#$(warning WARNING LIBRARIES_MAKEDIR_linuxportinglayer = $(LIBRARIES_MAKEDIR_linuxportinglayer))

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS += ./inc
COMPONENT_INCLUDE_PATHS += ../inc
COMPONENT_INCLUDE_PATHS += $(NDS_KERNEL_PATH)/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/file_systems/xtvfs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTVFS_LIBRARIES_MAKEDIR)/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTVFS_LIBRARIES_MAKEDIR)/platform/$(PLATFORM)/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTVFS_LIBRARIES_MAKEDIR)/infrastructure/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTVFS_LIBRARIES_MAKEDIR)/test/test_support
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/file_systems/xtvfs/test/test_support

include $(COMPONENTS_DIR)/$(XTVFS_LIBRARIES_MAKEDIR)/xtvfs_definitions.mk

COMPONENT_CC_DEFINES +=  _FILE_OFFSET_BITS=64 DONT_UPDATE_FPTR NO_ADR_SPACE XTVFS_CONFIG_POSIX_IO LINUX XDEBUG_CONFIG_DIRECT_PRINTF=printf XTVFS_DONT_REGISTER_XDEBUG
# enable openning 2 devices (containing device and partition device) for the utils
COMPONENT_CC_DEFINES += XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY

COMPONENT_CC_DEFINES_DEBUG += FAT_CHECK DEBUG 
COMPONENT_CC_DEFINES_DEBUG1 +=
COMPONENT_CC_DEFINES_NONDEBUG += MASS_PRODUCTION

ifeq ($(NDS_BUILD_TYPE), debug)
 COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG)  
endif
ifeq ($(NDS_BUILD_TYPE), debug1)
  COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG1) 
endif
ifeq ($(NDS_BUILD_TYPE), debug_fld)
  COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG)  XDEBUG_FLD_COMPILE_LEVEL
endif
ifeq ($(NDS_BUILD_TYPE), nondebug)
 COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_NONDEBUG) 
endif
ifeq ($(NDS_BUILD_TYPE), release)
 COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_NONDEBUG) 
endif

ifneq ($(XTVFS_HIDE), )
	COMPONENT_CC_DEFINES += HIDE_DISK=$(XTVFS_HIDE)
else
	COMPONENT_CC_DEFINES +=
endif
ifneq ($(XTVFS_RELEASE), )
	COMPONENT_CC_DEFINES += RELEASE_DISK=$(XTVFS_RELEASE)
else
	COMPONENT_CC_DEFINES +=
endif

# Handle disk recovery options for BSky. Possible options:
# 1. SR3 - this is the default.
# 2. NO - no recvery at all.
# 3. PARTIAL_SR3 - partial SR3 recovery (no FATs recovery)
# Usage example: make -f xtvfs.make pvr2 BSKY_RECOVERY=PARTIAL_SR3
#ifneq ($(BSKY_RECOVERY), )
#	COMPONENT_CC_DEFINES += BSKY_$(BSKY_RECOVERY)_RECOVERY
#else
#	COMPONENT_CC_DEFINES += BSKY_FULL_RECOVERY
#endif

