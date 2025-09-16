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
#  Description  :  Script to compile xtvfs component C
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
#  BUILD_SYSTEM                         FUSION for fusion/darwin build system
#  INCLUDE_DIR                          directory in COMPONENTS_DIR for subcomponents include files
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
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
BUILD_SYSTEM := FUSION
else
BUILD_SYSTEM := XTV6
endif

COMPONENT_NAME:=xtvfs

ifeq ($(NDS_PLATFORM_ENDIAN), BigEndian)
  LINUX_KERNEL_PATH:=Linux_Kernel_Workdir_be
else
  LINUX_KERNEL_PATH:=Linux_Kernel_Workdir
endif

export BUILD_SYSTEM INCLUDE_DIR

ifeq ($(BUILD_SYSTEM), FUSION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
LEAN_XTVFS_FEATURE := on

else
COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES
COMPONENTS_DIR := ..
include $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xtvfs/xtvfs_libraries.mk
endif
include src.mk

#ifeq ($(CODE_DEF), XTVSER_FEATURE_LEAN_XTVFS)
#    LEAN_XTVFS_FEATURE := on
#endif

#*********************************************************
# Compiler defines for this component
#*********************************************************
include xtvfs_definitions.mk


#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************
ifneq ($(FEATURE_DAI_ZAPPER), used)
COMPONENT_SOURCE_LIBRARIES := \
    ertfs \
    extmanager \
    fat \
    freespace \
    msd \
    infrastructure
endif

$(warning Naama: COMPONENT_SOURCE_LIBRARIES= $(COMPONENT_SOURCE_LIBRARIES))

ifndef XTVSER_LEAN_FEATURE
ifneq ($(FEATURE_DAI_ZAPPER), used)
COMPONENT_SOURCE_LIBRARIES +=    powermngr
endif
endif

ifneq ($(FEATURE_DAI_ZAPPER), used)
COMPONENT_SOURCE_LIBRARIES +=    xtvfs_api \
    xtvfs_low \
    xtvfs_task
endif

# the following ifeq will not work for MOR cunit, since CODE_DEF is not supportted in make_MOR script defined by CM.
# until it will be changed, a second ifeq is added to allow the definition of in compile_MOR_cunit.sh
ifeq ($(findstring XTVSER_FEATURE_XTVFS_TEST_SUPPORT, $(PROJECT_DEFINES)), XTVSER_FEATURE_XTVFS_TEST_SUPPORT)
    COMPONENT_SOURCE_LIBRARIES += xtvfs_test_support
else
# this part should be removed when CODE_DEF will be defined for MOR
    ifeq ($(findstring XTVSER_FEATURE_XTVFS_TEST_SUPPORT, $(NDS_DEFINES)), XTVSER_FEATURE_XTVFS_TEST_SUPPORT)
        COMPONENT_SOURCE_LIBRARIES += xtvfs_test_support
    endif
endif

ifeq ($(BUILD_SYSTEM), FUSION)
COMPONENT_SOURCE_LIBRARIES += \
    mpeg_standard/dvb \
    KernelPortingLayer \
    XTVFS_CMA_Wrapper \
    BlockDeviceAdapter \
    platform/klnx


COMPONENT_C_FILES += $(foreach dir, $(COMPONENT_SOURCE_LIBRARIES), $(foreach file, $(shell ls $(dir)/src/*.c), $(file)))

else
ifneq ($(FEATURE_DAI_ZAPPER), used)
COMPONENT_SOURCE_LIBRARIES += xtvfsmdmfacade mpeg_standard platform xtvfs_low_disk $(FACADE)
endif
endif

ifeq ($(FEATURE_DAI_ZAPPER), used)
COMPONENT_SOURCE_LIBRARIES += platform infrastructure
endif

#default vlaue of XTVFS_MAX_TASKS_COUNT stands at 20 which is defined in xtvfsconf.h
#otherwise project defined value in defines.mk will be used.
ifeq ($(MediaGateway), on)
COMPONENT_CC_DEFINES+=XTVFS_MAX_TASKS_COUNT=40 
endif

COMPONENT_CC_DEFINES += XTVFS_TASK

# code below take care of the support of disk size > 2 TB in Fusion
# if 3TB is mandatory the "ifeq ($(XTVFS_3TB), 3TB)" needs to be removed
# similar conditions can be added for nwnp and Evolution:
# nwnp ->   ifeq ($(NDS_PLATFORM), nwnp)
# Evolution ->  ifeq ($(DRIVERS_API), cdi)
ifeq ($(BUILD_SYSTEM), FUSION)
	#for FUSION compilation, XTVFS_3TB is used to pass information about > 2 TB support.
	# if < 2TB  then XTVFS_3TB = 2TB
	# if > 2TB  then XTVFS_3TB = 3TB
	ifeq ($(XTVFS_3TB), 3TB)
		COMPONENT_CC_DEFINES += XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB
	endif
endif


#*********************************************************
# Include paths for this component
#*********************************************************
ifeq ($(BUILD_SYSTEM), FUSION)
INCLUDE_DIR := file_systems/xtvfs/src
COMPONENT_INCLUDE_PATHS:= \
    $(COMPONENTS_DIR)/file_systems/xtvfs/inc/      \
    $(COMPONENTS_DIR)/file_systems/xtvfs/src/inc/  \
    $(COMPONENTS_DIR)/file_systems/xtvfs/src/export/  \
    $(foreach dir, $(COMPONENT_SOURCE_LIBRARIES), $(COMPONENTS_DIR)/file_systems/xtvfs/src/$(dir)/inc)
else
INCLUDE_DIR := $(XTV_PATH)/xtvser/xtvfs
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(INCLUDE_DIR)/platform/lnx/inc
endif

$(warning COMPONENT_INCLUDE_PATHS = $(COMPONENT_INCLUDE_PATHS))

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
ifneq ($(BUILD_SYSTEM), FUSION)
include $(NDS_ROOT)/library.mk
else
# FUSION only till the end
LIBRARIES_MAKEDIR_xtvfs := file_systems/xtvfs/src
LIBRARIES_OUTDIR_xtvfs  := file_systems/xtvfs/lib
LIBRARIES_MAKEDIR_xtvfs_be := file_systems/xtvfs/src
LIBRARIES_OUTDIR_xtvfs_be  := file_systems/xtvfs/lib

COMPONENT_CC_DEFINES += _FILE_OFFSET_BITS=64 DONT_UPDATE_FPTR NO_ADR_SPACE XTVFS_CONFIG_POSIX_IO
COMPONENT_CC_DEFINES += XHDDLOWSETDEVICE_STUB XHDDLOWDMA_STUB BSKY_FULL_RECOVERY
COMPONENT_CC_DEFINES += XDEBUG_CONFIG_DIRECT_PRINTF=printk XTVFS_NO_IMPLEMENTATION_CONNECTION_MANAGER_AND_DRIVERS_STUBS
COMPONENT_CC_DEFINES += FUSION XHDDLOWATA_STUB
#use for disabling kernel loc use in XTVFS for kernels older than 2.6.39. For newer it is disabled automatically 
#COMPONENT_CC_DEFINES += NO_KERNEL_LOC 


ifeq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)), debug)
    COMPONENT_CC_DEFINES += XDEBUG_LAB_COMPILE_LEVEL
else
    ifeq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)), release_dbg)
        COMPONENT_CC_DEFINES += XDEBUG_LEVEL_FATAL_ENABLE XDEBUG_LEVEL_ERROR_ENABLE XDEBUG_LEVEL_WARNING_ENABLE
    else
        COMPONENT_CC_DEFINES += XTVFS_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE
    endif
endif

# at this point, the proc is not available in release version 
# cause of security considerations. 
ifneq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)), release)
    COMPONENT_CC_DEFINES += XTVFS_PROC_FEATURE 
endif

#Take partition start from VFS:
COMPONENT_CC_DEFINES += PARTITION_START=-1
#DEBUG_SEMA XPORT_DEBUG

ifneq ($(ENABLE_LP64_SUPPORT), used)
ccflags-y += -Wall
#-g
COMPONENT_CC_OPTIONS_ADD := -Wall
endif

export  ccflags-y

ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_NATIVE)
    ifeq (,$(strip $(NDS_KERNEL_PATH)))
        $(error ERRROR: NDS_KERNEL_PATH is not set)
    endif
    KERNEL_PATH=$(NDS_KERNEL_PATH)
    LINUX_ARCH= x86
    COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
endif
ifeq ($(BUILD_SYSTEM), FUSION)
$(warning WARNING NDS_PLATFORM = $(NDS_PLATFORM))
  #ORCHID_MIGRATION_RECOVERY_SCHEME
    #unknown darwin
    ifeq ($(NDS_PLATFORM), SAM_BCM_MIPS4K_LNUX_DARWIN_02)
        COMPONENT_CC_DEFINES += ORCHID_MIGRATION_RECOVERY_SCHEME
    endif
    #for hound (samsung STB)
    ifeq ($(NDS_PLATFORM), SAM_BCM_MIPS4K_LNUX_DARWIN_03)
        COMPONENT_CC_DEFINES += ORCHID_MIGRATION_RECOVERY_SCHEME
    endif
    #BSKYB_SAM_BCM7401_LNUX_01
    ifeq ($(NDS_PLATFORM), BSKYB_SAM_BCM7401_LNUX_01)
        COMPONENT_CC_DEFINES += ORCHID_MIGRATION_RECOVERY_SCHEME
    endif	
    #unknown darwin
    ifeq ($(NDS_PLATFORM), AMS_NXP_ARM9_LNUX_DARWIN_01)
        COMPONENT_CC_DEFINES += ORCHID_MIGRATION_RECOVERY_SCHEME
    endif
    #amstrad 890
    ifeq ($(NDS_PLATFORM), AMS_NXP_ARM9_LNUX_DARWIN_03)
        COMPONENT_CC_DEFINES += ORCHID_MIGRATION_RECOVERY_SCHEME
    endif
    #amstrad 780
    ifeq ($(NDS_PLATFORM), AMS_BCM_MIPS4K_LNUX_DARWIN_01)
        COMPONENT_CC_DEFINES += ORCHID_MIGRATION_RECOVERY_SCHEME
        COMPONENT_CC_DEFINES += FUSION_CONFIG_DRX780
    endif
    ifeq ($(NDS_PLATFORM), BSKYB_AMS_BCM7335_LNUX_01)
        COMPONENT_CC_DEFINES += ORCHID_MIGRATION_RECOVERY_SCHEME
    endif
    #pace 7401
    ifeq ($(NDS_PLATFORM), PACE_BCM_MIPS4K_LNUX_DARWIN_02)
        COMPONENT_CC_DEFINES += ORCHID_MIGRATION_RECOVERY_SCHEME
    endif
    ifeq ($(NDS_PLATFORM), BSKYB_PACE_BCM7401_LNUX_01)
        COMPONENT_CC_DEFINES += ORCHID_MIGRATION_RECOVERY_SCHEME
    endif
    #hermes
    ifeq ($(NDS_PLATFORM), TMM_BCM_MIPS4K_LNUX_DARWIN_02)
        COMPONENT_CC_DEFINES += ORCHID_MIGRATION_RECOVERY_SCHEME
    endif
   #SKIT Samsung 990V     
    ifeq ($(NDS_PLATFORM), SKIT_SAM990V_BCM7401_LNUX_01)
        COMPONENT_CC_DEFINES += ORCHID_MIGRATION_RECOVERY_SCHEME
    endif
  #NORMAL_RECOVERY_SCHEME
   #unknown
    ifeq ($(NDS_PLATFORM), PACE_BCM_MIPS4K_LNUX_GPVR_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif
    #GPVR 7335 pace
    ifeq ($(NDS_PLATFORM), PACE_BCM_MIPS4K_LNUX_GPVR_02)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif
    ifeq ($(NDS_PLATFORM), FUSION_PACE865_BCM7335_LNUX_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif
    ifeq ($(NDS_PLATFORM), STM_STM_ST23_LNUX_HDK7105_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif
  #GPVR 7401 pace
    ifeq ($(NDS_PLATFORM), PACE_BCM_MIPS4K_LNUX_F2_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif
    #UPCH_PACE_BCM7335_LNUX_01 or UPCH_SAMVGW_INTELGRV_LNUX_01
    ifeq ($(findstring UPCH, $(NDS_PLATFORM)), UPCH)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif
  #SUNRISE
    ifeq ($(NDS_PLATFORM), SUNRISE_PACE865_BCM7335_LNUX_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif
  #HMX_BCM_MIPS4K_LNUX_EPVRCAB_01
    ifeq ($(NDS_PLATFORM), HMX_BCM_MIPS4K_LNUX_EPVRCAB_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif 
  #HMX_BCM_MIPS4K_LNUX_EPVRSAT_01
    ifeq ($(NDS_PLATFORM), HMX_BCM_MIPS4K_LNUX_EPVRSAT_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif 
  #BCM_BCM_MIPS4K_LNUX_97335_01_KPORT
    ifeq ($(NDS_PLATFORM), BCM_BCM_MIPS4K_LNUX_97335_01_KPORT)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif 
  #REF_BCM97346_BCM7346_LNUX_01 -  
  #SUNRISE project for integrating new cdi reference designs with Fusion
    ifeq ($(NDS_PLATFORM), REF_BCM97346_BCM7346_LNUX_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif 
  #REF_BCM97425_BCM7425_LNUX_01 -  much like the above 
    ifeq ($(NDS_PLATFORM), REF_BCM97425_BCM7425_LNUX_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif  
  #COGECO_ARRISMG6325_BCM3325_LNUX_01 
    ifeq ($(NDS_PLATFORM), COGECO_ARRISMG6325_BCM3325_LNUX_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif  
  #SKYD_PACE_ST7405_LNUX_01
    ifeq ($(NDS_PLATFORM), SKYD_PACE_ST7405_LNUX_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif
  #SKYD_PACE866S_BCM7335_LNUX_01
    ifeq ($(NDS_PLATFORM), SKYD_PACE866S_BCM7335_LNUX_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif
  #SKIT_BSB890I_BCM7335_LNUX_01
    ifeq ($(NDS_PLATFORM), SKIT_BSB890I_BCM7335_LNUX_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif
  #SKIT_PACE865NS_BCM7335_LNUX_01 
    ifeq ($(NDS_PLATFORM), SKIT_PACE865NS_BCM7335_LNUX_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif
  #SKIT_PACE5002_BCM7355_LNUX_01 
    ifeq ($(NDS_PLATFORM), SKIT_PACE5002_BCM7355_LNUX_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif

#GET_PACED067_BCM7424_LNUX_01 
    ifeq ($(NDS_PLATFORM), GET_PACED067_BCM7424_LNUX_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif    
    #GET_PACED067_BCM7424_LNUX_02 - GET Pace B7424 Headed IP GW 
    ifeq ($(NDS_PLATFORM), GET_PACED067_BCM7424_LNUX_02)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif  	
    #GET_PACEDZC3000NGT_BCM7230_LNUX_01 - GET Pace B7230 Zapper  
    ifeq ($(NDS_PLATFORM), GET_PACEDZC3000NGT_BCM7230_LNUX_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif 
    #CANALD_KAONCO1200C_BCM7356_LNUX_01 
    ifeq ($(NDS_PLATFORM), CANALD_KAONCO1200C_BCM7356_LNUX_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif
    #CANALD_KAONCO1200S_BCM7424_LNUX_01
    ifeq ($(NDS_PLATFORM), CANALD_KAONCO1200S_BCM7424_LNUX_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif
    #FUSION_SAMVGW_INTELGRV_LNUX_01
    ifeq ($(NDS_PLATFORM), FUSION_SAMVGW_INTELGRV_LNUX_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif
   #REF_STMORLY_STMORLY_LNUX_01 
    ifeq ($(NDS_PLATFORM), REF_STMORLY_STMORLY_LNUX_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif
    #VOO_CISCOISB8K_BCM7241_LNUX_01
    ifeq ($(NDS_PLATFORM), VOO_CISCOISB8K_BCM7241_LNUX_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif
    #REF_BCM97241_BCM7241_LNUX_01	
    ifeq ($(NDS_PLATFORM), REF_BCM97241_BCM7241_LNUX_01)
	COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif
    #DARWIN_SKY97425_BCM7425_LNUX_01
    ifeq ($(NDS_PLATFORM), DARWIN_SKY97425_BCM7425_LNUX_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif
    #DARWIN_SKY97445_BCM7445_LNUX_01
    ifeq ($(NDS_PLATFORM), DARWIN_SKY97445_BCM7445_LNUX_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif	
    # DARWIN_SKY97445_BCM7445_LNUX_02
    ifeq ($(NDS_PLATFORM),  DARWIN_SKY97445_BCM7445_LNUX_02)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif	

    #ZIGGO_CISCOISB9K_BCM7422_LNUX_01
    ifeq ($(NDS_PLATFORM), ZIGGO_CISCOISB9K_BCM7422_LNUX_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif
    #REF_STMB2064_STMH239_LNUX_01
    ifeq ($(NDS_PLATFORM), REF_STMB2064_STMH239_LNUX_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif
    #REF_BCM97425_BCM7425_LNUX_03
    ifeq ($(NDS_PLATFORM), REF_BCM97425_BCM7425_LNUX_03)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif
    #SKYNZ-PACE-B7401
    ifeq ($(NDS_PLATFORM), SKYNZ_PACE850NNZ_BCM7401_LNUX_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif
    #OTT_CISCOPDS3241_BCM7230_LNUX_01
    ifeq ($(NDS_PLATFORM), OTT_CISCOPDS3241_BCM7230_LNUX_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif
    # VGW_CISCOG8_BCM7425_LNUX_01
    ifeq ($(NDS_PLATFORM), VGW_CISCOG8_BCM7425_LNUX_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif
	# REF_BCM97445_BCM7445_LNUX_01
    ifeq ($(NDS_PLATFORM), REF_BCM97445_BCM7445_LNUX_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif
	# ETHAN_SKYH410_STMONACO_LNUX_01
    ifeq ($(NDS_PLATFORM), ETHAN_SKYH410_STMONACO_LNUX_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif
	#ETHAN_SKYH412_XWING_LNUX_01
    ifeq ($(NDS_PLATFORM), ETHAN_SKYH412_XWING_LNUX_01)
        COMPONENT_CC_DEFINES += NORMAL_RECOVERY_SCHEME
    endif


 # fails compilation for unknown platform
    ifneq ($(findstring ORCHID_MIGRATION_RECOVERY_SCHEME, $(COMPONENT_CC_DEFINES)), ORCHID_MIGRATION_RECOVERY_SCHEME)
        ifneq ($(findstring NORMAL_RECOVERY_SCHEME, $(COMPONENT_CC_DEFINES)), NORMAL_RECOVERY_SCHEME)
            $(warning WARNING COMPONENT_CC_DEFINES = $(COMPONENT_CC_DEFINES))
            $(warning WARNING NDS_PLATFORM = $(NDS_PLATFORM))
            $(error : no recovery scheme for this platform!)
        endif
    endif

endif

ifeq ($(BUILD_SYSTEM), FUSION)
    ifeq (,$(strip $(NDS_KERNEL_PATH)))
        ifeq ($(NDS_PLATFORM), SAM_BCM_MIPS4K_LNUX_DARWIN_02)
            FID := FUSIONOS_INPUT_DEL
        else
            FID := FUSIONOS_INPUT_DEL_2
        endif
        KERNEL_PATH=$(wildcard $(VOB_ROOT)/$(FID)/DEL_$(NDS_PLATFORM)/$(LINUX_KERNEL_PATH))
        ifeq (,$(strip $(KERNEL_PATH)))
            KERNEL_PATH= $(VOB_ROOT)/$(FID)/DEL_$(NDS_PLATFORM)/Linux_Kernel
        endif
    else
        KERNEL_PATH=$(NDS_KERNEL_PATH)
    endif
endif

COMPONENT_CC_DEFINES += LINUX

PROCESS_OR_LIBRARY_OUTPUT_PATH  :=  $(NDS_BUILD_ROOT)/file_systems/xtvfs/lib

include $(NDS_ROOT)/module.mk
endif
###################
# End of makefile #
###################
