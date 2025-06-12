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
#  Description  :  Script to compile information_services STORAGE_HELPER library component C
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

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME:=storage_helper_api

ifeq (exists, $(shell [ -f $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk ] && echo exists))
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
else
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
endif

#note:
#src.mk should be added after adding platform dependent defines.
#Line which includes src.mk is moved down.
#src.mk is dependent on STORAGE_USE_LNX_NON_DARWIN_NVRAM_SB macro
#which is defined according to the platform. So, line which includes src.mk is 
#added last.
#

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES :=


#Currently our helper makefile is supporting Linux and Windows OS only.
#Revisit this place for other Operating systems.
ifeq "$(findstring NDS_INTEL_X86_WIN_STBS_,$(NDS_PLATFORM))" "NDS_INTEL_X86_WIN_STBS_"
	ifeq ($(NDS_HOST), linux)
		COMPONENT_CC_DEFINES += _STORAGE_CROSSNT
	else
		COMPONENT_CC_DEFINES += _STORAGE_WIN32
	endif
else
	ifeq ($(filter-out NDS_INTEL_X86_NATIVE NDS_INTEL_X86_LNUX_FLIP_01, $(NDS_PLATFORM)),)
		COMPONENT_CC_DEFINES+= _STORAGE_LINUX
		COMPONENT_CC_DEFINES+= _STORAGE_LINUX_INTEL_NATIVE	
		COMPONENT_CC_DEFINES += _STORAGE_PLATFORM_I386		
	else
		ifeq "$(findstring _LNUX,$(NDS_PLATFORM))" "_LNUX"
			COMPONENT_CC_DEFINES += _STORAGE_LINUX			
			COMPONENT_CC_DEFINES += _STORAGE_LINUX_STB			
		else
			#The below platform is an exception.It is a type-o created by the CC admin team on platform creation.
			# They reckon it is difficult to change it. So we treat this platform name as an exception.
			ifeq ($(NDS_PLATFORM), REF_BCM97231_BCM7231_LNX_01)
				COMPONENT_CC_DEFINES += _STORAGE_LINUX			
				COMPONENT_CC_DEFINES += _STORAGE_LINUX_STB			
			else
			$(error "New Platform - Unable to identify the Operating System")
			endif
		endif 
	endif
endif

#Specify the Architecture
ifeq (mips, $(ARCH))
	COMPONENT_CC_DEFINES += _STORAGE_PLATFORM_MIPS
endif
ifeq (arm, $(ARCH))
	COMPONENT_CC_DEFINES += _STORAGE_PLATFORM_ARM
endif
ifeq (i386, $(ARCH))
	COMPONENT_CC_DEFINES += _STORAGE_PLATFORM_I386
endif
ifeq (i686-cm, $(ARCH))
	COMPONENT_CC_DEFINES += _STORAGE_PLATFORM_X86
endif
ifeq (sh, $(ARCH))
	COMPONENT_CC_DEFINES += _STORAGE_PLATFORM_SH
endif

#Currently our helper makefile is supporting Linux and Windows OS only.
#64-bit integer management is supported on both these opearation systems.
#That's why this macros is enabled by deafult. FOr other OS, revisit this place.
COMPONENT_CC_DEFINES += _HAVE_LONG_LONG
	
#All SkyD platforms use MTD8 partition
ifeq ($(filter-out HMX_BCM_MIPS4K_LNUX_EPVRCAB_01 SKYD_PACE_ST7405_LNUX_01 PACE_BCM_MIPS4K_LNUX_GPVR_02 PACE_BCM_MIPS4K_LNUX_GPVR_01 \
SKYD_PACE866S_BCM7335_LNUX_01 HMX_BCM_MIPS4K_LNUX_EPVRSAT_01 PACE_BCM_MIPS4K_LNUX_PRHD_01, $(NDS_PLATFORM)),)
	COMPONENT_CC_DEFINES += _STORAGE_FLASH_MTD_8	
	COMPONENT_CC_DEFINES += _STORAGE_NVRAMFS_LEGACY
endif

ifeq ($(NDS_PLATFORM), SKIT_SAM990V_BCM7401_LNUX_01)
	COMPONENT_CC_DEFINES += _STORAGE_FLASH_MTD_0	
endif

ifeq ($(NDS_PLATFORM), SKIT_PACE865NS_BCM7335_LNUX_01)
	COMPONENT_CC_DEFINES += _STORAGE_FLASH_MTD_0	
endif

ifeq ($(NDS_PLATFORM), SKIT_PACE3001_BCM7358_LNUX_01)
	COMPONENT_CC_DEFINES += _STORAGE_FLASH_MTD_0
	COMPONENT_CC_DEFINES += _STORAGE_YAFFS_ON_FLASH		
endif

ifeq ($(NDS_PLATFORM), SKIT_BSB890I_BCM7335_LNUX_01)
	COMPONENT_CC_DEFINES += _STORAGE_FLASH_MTD_2	
endif

ifeq ($(NDS_PLATFORM), CANALD_KAONCO1200C_BCM7356_LNUX_01)
	COMPONENT_CC_DEFINES += _STORAGE_FLASH_MTD_2	
endif

ifeq ($(NDS_PLATFORM), SKIT_BSB892I_BCM7335_LNUX_01)
	COMPONENT_CC_DEFINES += _STORAGE_FLASH_MTD_2	
endif

ifeq ($(NDS_PLATFORM), OTT_AWOX_ST7105_LNUX_01)
	COMPONENT_CC_DEFINES += _STORAGE_FLASH_MTD_6	
endif

ifeq ($(NDS_PLATFORM), STAR_KAON3204_BCM7335_LNUX_01)
	COMPONENT_CC_DEFINES += _STORAGE_FLASH_MTD_4	
	COMPONENT_CC_DEFINES += _STORAGE_NVRAMFS_NEW_PAGESIZE=256	
endif

ifeq ($(NDS_PLATFORM), GET_PACED067_BCM7424_LNUX_01)
	COMPONENT_CC_DEFINES += _STORAGE_FLASH_MTD_0	
endif

#_STORAGE_LINUX_FLASH is defined if _STORAGE_FLASH_MTD_ is defined.
#As this is a different case, we are explicitly defining here.
ifeq ($(NDS_PLATFORM), UPCH_SAMVGW_INTELGRV_LNUX_01)
	COMPONENT_CC_DEFINES += _STORAGE_LINUX_FLASH
	COMPONENT_CC_DEFINES += _STORAGE_EXTFS_ON_FLASH	
       COMPONENT_CC_DEFINES += _STORAGE_FLASH_NAME=\"/dev/stl1/1\"	
endif

ifeq ($(NDS_PLATFORM), FUSION_SAMVGW_INTELGRV_LNUX_01)
	COMPONENT_CC_DEFINES += _STORAGE_LINUX_FLASH
	COMPONENT_CC_DEFINES += _STORAGE_EXTFS_ON_FLASH	
       COMPONENT_CC_DEFINES += _STORAGE_FLASH_NAME=\"/dev/stl1/1\"	
endif

#_STORAGE_LINUX_FLASH is defined if _STORAGE_FLASH_MTD_ is defined.
#As this is a different case, we are explicitly defining here.
ifeq ($(NDS_PLATFORM), UPCH_SAMISTB_INTELGRV_LNUX_01)
	COMPONENT_CC_DEFINES += _STORAGE_LINUX_FLASH
	COMPONENT_CC_DEFINES += _STORAGE_EXTFS_ON_FLASH	
       COMPONENT_CC_DEFINES += _STORAGE_FLASH_NAME=\"/dev/mmcblk0p12\"	
endif

ifeq ($(NDS_PLATFORM), UPCH_SAMIPC_INTELGRV_LNUX_01)
	COMPONENT_CC_DEFINES += _STORAGE_LINUX_FLASH
	COMPONENT_CC_DEFINES += _STORAGE_EXTFS_ON_FLASH	
       COMPONENT_CC_DEFINES += _STORAGE_FLASH_NAME=\"/dev/mmcblk0p12\"	
endif

ifeq ($(NDS_PLATFORM), DARWIN_SKYDRX595_BCM97350_LNUX_01)
	COMPONENT_CC_DEFINES += _STORAGE_FLASH_MTD_1	
	COMPONENT_CC_DEFINES += _STORAGE_YAFFS_ON_FLASH	
endif

ifeq ($(NDS_PLATFORM), FUSION_PACE865_BCM7335_LNUX_01)
	COMPONENT_CC_DEFINES += _STORAGE_FLASH_MTD_8	
endif

ifeq ($(NDS_PLATFORM), SUNRISE_PACE865_BCM7335_LNUX_01)
	COMPONENT_CC_DEFINES += _STORAGE_FLASH_MTD_8	
endif

#These are Broadcom reference platforms - 7346, 7425, 7358, 7582, 7231, 7344 which use
#kernel version 2.6.37-2.x, and compiler stbgcc-4.5.3-1.x. and MTD0
ifeq "$(findstring REF_BCM9,$(NDS_PLATFORM))" "REF_BCM9"
	COMPONENT_CC_DEFINES += _STORAGE_FLASH_MTD_0
endif

ifeq ($(NDS_PLATFORM), UPCH_PACE_BCM7335_LNUX_01)
	COMPONENT_CC_DEFINES += _STORAGE_FLASH_MTD_8	
endif

ifeq ($(NDS_PLATFORM), COGECO_ARRISMP2100_BCM7418_LNUX_01)
	COMPONENT_CC_DEFINES += _STORAGE_LINUX_FLASH
	COMPONENT_CC_DEFINES += _STORAGE_UBIFS_ON_FLASH	
    COMPONENT_CC_DEFINES += _STORAGE_FLASH_NAME=\"/dev/ubi0_0\"	
    COMPONENT_CC_DEFINES += _STORAGE_SECONDARY_FLASH_NAME=\"/dev/ubi1_0\"			
endif

ifeq ($(NDS_PLATFORM), COGECO_ARRISMG6325_BCM3325_LNUX_01)
	COMPONENT_CC_DEFINES += _STORAGE_LINUX_FLASH
	COMPONENT_CC_DEFINES += _STORAGE_UBIFS_ON_FLASH	
    COMPONENT_CC_DEFINES += _STORAGE_FLASH_NAME=\"/dev/ubi0_0\"	
    COMPONENT_CC_DEFINES += _STORAGE_SECONDARY_FLASH_NAME=\"/dev/ubi1_0\"			
endif

#Need to revisit this. Evolution projects don't use MTD. Need to contact TELECOLUMBUS.
ifeq ($(NDS_PLATFORM), KAON_BCM_MIPS4K_LNUX_TELECOLUMBUS_02)
	COMPONENT_CC_DEFINES += _STORAGE_FLASH_MTD_2	
	COMPONENT_CC_DEFINES += _STORAGE_CLONE_EXEC
endif

ifeq ($(NDS_PLATFORM), KAON_BCM_MIPS4K_LNUX_TELECOLUMBUS_03)
	COMPONENT_CC_DEFINES += _STORAGE_FLASH_MTD_2	
	COMPONENT_CC_DEFINES += _STORAGE_CLONE_EXEC
endif

#Need to revisit this. Evolution projects don't use MTD. Need to contact SBB.
ifeq ($(NDS_PLATFORM), KAON_BCM_MIPS4K_LNUX_SBB_02)
	COMPONENT_CC_DEFINES += _STORAGE_FLASH_MTD_8	
	COMPONENT_CC_DEFINES += _STORAGE_ESATA_DEVICES_SUPPORTED
endif

ifeq ($(NDS_PLATFORM), OTT_KAON_PNX8491_LNUX_01)
	COMPONENT_CC_DEFINES += _STORAGE_FLASH_MTD_4
endif

#These are very old projects, we are not sure about thier NVRAM file system
ifeq ($(filter-out BCM_BCM_MIPS4K_LNUX_97401CX_01 BCM_BCM_MIPS4K_LNUX_97325_01 STM_STM_ST40_LNUX_MB422_01 \
STM_STM_ST40_LNUX_HDREF_02 NDS_INTEL_X86_NATIVE NDS_INTEL_X86_LNUX_FLIP_01, $(NDS_PLATFORM)),)
	STORAGE_USE_LNX_NON_DARWIN_NVRAM_SB = TRUE
	COMPONENT_CC_DEFINES += _STORAGE_NVRAMFS_LEGACY
endif

#If the projects define MTD partition number, they are using flash and need to define FLASH SUPPORT.
ifeq "$(findstring _STORAGE_FLASH_MTD_,$(COMPONENT_CC_DEFINES))" "_STORAGE_FLASH_MTD_"
	COMPONENT_CC_DEFINES += _STORAGE_LINUX_FLASH
endif

#Evolution projects don't use NVRAM File system
ifeq ($(MIDDLEWARE), core)	
	COMPONENT_CC_DEFINES += _STORAGE_NVRAMFS_NONE
endif

#If no NVRAM File system version is specified, default is V2.0.
#SO if a project doesn't use NVRAMFS then define the macro _STORAGE_NVRAMFS_NONE for it, or
#if the project use legacy version, define _STORAGE_NVRAMFS_LEGACY for it.
ifneq "$(findstring _STORAGE_NVRAMFS,$(COMPONENT_CC_DEFINES))" "_STORAGE_NVRAMFS"
	COMPONENT_CC_DEFINES += _STORAGE_NVRAMFS_V2
endif

#Check for ESATA support
ifeq (PVR_EXTERNAL_DISK,$(findstring PVR_EXTERNAL_DISK,$(FUSION_PROFILE_DEFINES)))
	COMPONENT_CC_DEFINES += _STORAGE_ESATA_DEVICES_SUPPORTED
endif	

#Check for USB support
ifneq (,$(filter USB_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
       COMPONENT_CC_DEFINES += _STORAGE_USB_DEVICES_SUPPORTED 
endif

#Debug support
ifeq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)), debug)
    COMPONENT_CC_DEFINES += _STORAGE_HELPER_DEBUG      # to activate traces
endif

#For evolution projects
ifeq ($(strip $(NDS_BUILD_TYPE)),debug)
    COMPONENT_CC_DEFINES += _STORAGE_HELPER_DEBUG      # to activate traces
endif

ifeq ($(STORAGE_OPTION), mem_help)
    COMPONENT_CC_DEFINES += _STORAGE_MEM_HELP
endif

#These macros are for debugging. They let us know which macros are defined for the platform(both compile and run time).
COMPONENT_CC_DEFINES += _STORAGE_PLATFORM=\"$(NDS_PLATFORM)\"
COMPONENT_CC_DEFINES += _STORAGE_FLASH_SUPPORT=\"$(findstring _STORAGE_LINUX_FLASH,$(COMPONENT_CC_DEFINES))\"
COMPONENT_CC_DEFINES += _STORAGE_MTD_PARTITION=\"$(filter _STORAGE_FLASH_MTD_%,$(COMPONENT_CC_DEFINES))\"
COMPONENT_CC_DEFINES += _STORAGE_ESATA_DEFINED=\"$(findstring _STORAGE_ESATA_DEVICES_SUPPORTED,$(COMPONENT_CC_DEFINES))\"
COMPONENT_CC_DEFINES += _STORAGE_USB_DEFINED=\"$(findstring _STORAGE_USB_DEVICES_SUPPORTED,$(COMPONENT_CC_DEFINES))\"
COMPONENT_CC_DEFINES += _STORAGE_ESATA_PROFILE=\"$(findstring PVR_EXTERNAL_DISK,$(FUSION_PROFILE_DEFINES))\"
COMPONENT_CC_DEFINES += _STORAGE_USB_PROFILE=\"$(findstring USB_SUPPORTED,$(FUSION_PROFILE_DEFINES))\"
COMPONENT_CC_DEFINES += _STORAGE_PLATFORM_ARCH=\"$(filter _STORAGE_PLATFORM_%,$(COMPONENT_CC_DEFINES))\"
COMPONENT_CC_DEFINES += _STORAGE_NVRAMFS_VERSION=\"$(filter _STORAGE_NVRAMFS_%,$(COMPONENT_CC_DEFINES))\"
COMPONENT_CC_DEFINES += _STORAGE_OS=\"$(filter _STORAGE_LINUX _STORAGE_CROSSNT _STORAGE_WIN32,$(COMPONENT_CC_DEFINES))\"


#
#src.mk should be added here only. Don't move src.mk from here.
#src.mk is dependent on STORAGE_USE_LNX_NON_DARWIN_NVRAM_SB macro
#which is defined according to the platform.
#
include src.mk

#src.mk should be included prior to this line
COMPONENT_CC_DEFINES += _STORAGE_NVRAM_FILE=\"$(filter %_sb.c,$(COMPONENT_C_FILES))\"

#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************

#*********************************************************
# Include paths for this component
#*********************************************************

COMPONENT_INCLUDE_PATHS:= \
	$(STORAGE_CDI_INC)										\
	../../../inc	\
	../../../src/inc

ifeq ($(NDS_PLATFORM), PHI_STM_ST20_OS20_GNS_01)
    COMPONENT_INCLUDE_PATHS+=$(VOB_ROOT)/FUSIONOS_INPUT_DEL/DEL_PHI_STM_ST20_OS20_GNS_01/adapt_layer/s9cdi/CDIDrivers/comp/CDII_Common
endif

ifeq ($(NDS_PLATFORM), SAM_STM_ST20_OS20_GNS_01)
    COMPONENT_INCLUDE_PATHS+=$(VOB_ROOT)/FUSIONOS_INPUT_DEL/DEL_SAM_STM_ST20_OS20_GNS_01/adapt_layer/s9cdi/CDIDrivers/comp/CDII_Common
endif


#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################



