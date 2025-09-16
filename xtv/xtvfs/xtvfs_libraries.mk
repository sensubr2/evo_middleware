MDM_FACADE=xtvfsmdmnocontext
BSKY_RECOVERY=

#########################
# PC platforms          #
#########################
ifeq ($(NDS_PLATFORM), nwnp)
 	FACADE=nofacade
	MPEG_STANDARD=dvb
	PLATFORM=ms
	COMPONENT_CC_DEFINES += XTVSER_WINDOWS_ENVIRONMENT	
endif

#########################
# BSkyB platforms       #
#########################
ifeq ($(NDS_PLATFORM), mnop)
 	FACADE=otvwrapper
	MPEG_STANDARD=dvb
	PLATFORM=sky_pvr1
endif
ifeq ($(NDS_PLATFORM), msop)
 	FACADE=otvwrapper
	MPEG_STANDARD=dvb
	PLATFORM=sky_pvr2
endif
ifeq ($(NDS_PLATFORM), msop3)
 	FACADE=otvwrapper
	MPEG_STANDARD=dvb
	PLATFORM=sky_pvr25_pace
endif
ifeq ($(NDS_PLATFORM), mnoa)
	FACADE=otvwrapper
	MPEG_STANDARD=dvb
	PLATFORM=sky_amstrad
endif
ifeq ($(NDS_PLATFORM), mnoa3)
	FACADE=otvwrapper
	MPEG_STANDARD=dvb
	PLATFORM=sky_pvr25_amstrad
endif
ifeq ($(NDS_PLATFORM), msot)
	FACADE=otvwrapper
	MPEG_STANDARD=dvb
	PLATFORM=sky_thomson
endif
ifeq ($(NDS_PLATFORM), msot3)
	FACADE=otvwrapper
	MPEG_STANDARD=dvb
	PLATFORM=sky_pvr26_thomson
endif
ifeq ($(NDS_PLATFORM), mbot)
 	FACADE=otvwrapper
	MPEG_STANDARD=dvb
	PLATFORM=sky_hd
endif
ifeq ($(NDS_PLATFORM), mbop4)
 	FACADE=otvwrapper
	MPEG_STANDARD=dvb
	PLATFORM=sky_hd
endif
ifeq ($(NDS_PLATFORM), mbos4)
 	FACADE=otvwrapper
	MPEG_STANDARD=dvb
	PLATFORM=sky_hd
endif
ifeq ($(NDS_PLATFORM), mcoa)
	FACADE=otvwrapper
	MPEG_STANDARD=dvb
	PLATFORM=sky_dualtv
	COMPONENT_CC_DEFINES += DUAL_TV
endif
ifeq ($(NDS_PLATFORM), mcoa4)
 	FACADE=otvwrapper
	MPEG_STANDARD=dvb
	PLATFORM=sky_hd
endif

#########################
# Sky Italia platforms  #
#########################
ifeq ($(NDS_PLATFORM), isop)
	FACADE=otvwrapper
	MPEG_STANDARD=dvb
	PLATFORM=sky_italia
endif
ifeq ($(NDS_PLATFORM), ibop_sd)
	FACADE=otvwrapper
	MPEG_STANDARD=dvb
	PLATFORM=sky_italia
endif
ifeq ($(NDS_PLATFORM), ibos)
	FACADE=otvwrapper
	MPEG_STANDARD=dvb
	PLATFORM=sky_italia
endif
ifeq ($(NDS_PLATFORM), ibos4)
	FACADE=otvwrapper
	MPEG_STANDARD=dvb
	PLATFORM=sky_italia_hd
COMPONENT_CC_DEFINES += IBOS_FOUR_PLATFORM 
endif
ifeq ($(NDS_PLATFORM), icoa)
	FACADE=otvwrapper
	MPEG_STANDARD=dvb
	PLATFORM=sky_italia_hd
endif
ifeq ($(NDS_PLATFORM), ibop)
	FACADE=otvwrapper
	MPEG_STANDARD=dvb
	PLATFORM=sky_italia_hd
endif
ifeq ($(NDS_PLATFORM), ib2op)
	FACADE=otvwrapper
	MPEG_STANDARD=dvb
	PLATFORM=sky_italia_hd
COMPONENT_CC_DEFINES += IBOS_TWO_OP_ALIGNMENT
endif

#########################
# DTV platforms         #
#########################
ifeq ($(NDS_PLATFORM), dsnh)
 	FACADE=nofacade
	MPEG_STANDARD=dtv132
	PLATFORM=dtv_r15_humax
endif
ifeq ($(NDS_PLATFORM), dsnp)
 	FACADE=nofacade
	MPEG_STANDARD=dtv132
	PLATFORM=dtv_r15_humax
endif
ifeq ($(NDS_PLATFORM), dcnt)
 	FACADE=nofacade
	MPEG_STANDARD=dtv130
	PLATFORM=dtv_r15_conexant
endif
ifeq ($(NDS_PLATFORM), dent)
 	FACADE=nofacade
	MPEG_STANDARD=dtv130
	PLATFORM=dtv_r16_tmm_ellington
endif
ifeq ($(NDS_PLATFORM), lsnp)
 	FACADE=nofacade
	MPEG_STANDARD=dtv132
	PLATFORM=dtv_r15_humax
endif
#########################
# MOR platforms         #
#########################
#ifeq ($(NDS_PLATFORM), SAM_BCM_MIPS4K_LNUX_MOR_01)
# Use the following flag to support family of MOR platforms
ifeq ($(MOR_LINUX_7401), TRUE)
 	FACADE=xtvma_api
	MPEG_STANDARD=dvb
	PLATFORM=lnx
	COMPONENT_CC_DEFINES += XTVFS_LNX_PLATFORM 
endif
ifeq ($(NDS_PLATFORM), p_bcm_mipsr4k_lnux_el)
 	FACADE=xtvma_api
	MPEG_STANDARD=dvb
	PLATFORM=lnx
	COMPONENT_CC_DEFINES += XTVFS_LNX_PLATFORM 
endif
ifeq ($(NDS_PLATFORM), PACE_STM_ST23_LNUX_SKYMX_01)
 	FACADE=xtvma_api
	MPEG_STANDARD=dvb
	PLATFORM=lnx
    COMPONENT_CC_DEFINES += XTVFS_LNX_PLATFORM
endif

#########################
# Yes platforms         #
#########################
ifeq ($(NDS_PLATFORM), dncu)
 	FACADE=nofacade
	MPEG_STANDARD=dvb
	PLATFORM=yes
endif
#########################
# Foxtel platforms      #
#########################
ifeq ($(NDS_PLATFORM), fsop)
 	FACADE=otvwrapper
	MPEG_STANDARD=dvb
	PLATFORM=foxtel
endif
ifeq ($(NDS_PLATFORM), zsop)
 	FACADE=otvwrapper
	MPEG_STANDARD=dvb
	PLATFORM=foxtel
endif
ifeq ($(NDS_PLATFORM), fbop)
 	FACADE=otvwrapper
	MPEG_STANDARD=dvb
	PLATFORM=foxtel_iq2
endif
ifeq ($(NDS_PLATFORM), fb2op)
 	FACADE=otvwrapper
	MPEG_STANDARD=dvb
	PLATFORM=foxtel_iq15
endif
ifeq ($(NDS_PLATFORM), fb3op)
	FACADE=otvwrapper
	MPEG_STANDARD=dvb
	PLATFORM=foxtel_iq3
endif
#########################
# Hot platforms         #
#########################
ifeq ($(NDS_PLATFORM), hboa)
	FACADE=otvwrapper
	MPEG_STANDARD=dvb
	PLATFORM=hot
endif
#########################
# Sky LA platforms      #
#########################
ifeq ($(NDS_PLATFORM), snnu)
	FACADE=nofacade
	MPEG_STANDARD=dvb
	PLATFORM=sky_la
endif
#########################
# Sky Life platforms    #
#########################
ifeq ($(NDS_PLATFORM), snck)
	FACADE=nofacade
	MPEG_STANDARD=dvb
	PLATFORM=sky_life
endif
#########################
# Viasat platforms      #
#########################
ifeq ($(NDS_PLATFORM), vsop)
	FACADE=otvwrapper
	MPEG_STANDARD=dvb
	PLATFORM=viasat
endif
#########################
# TATA Sky platforms    #
#########################
ifeq ($(NDS_PLATFORM), THA03MS)
	FACADE=nofacade
	MPEG_STANDARD=dvb
	PLATFORM=tata
endif

#########################
# MOR HDI PLATFORMS   #
#########################
#FOR TATASKY
ifeq ($(NDS_PLATFORM), HUBD01MS)
FACADE=xtvma_api
MPEG_STANDARD=dvb
PLATFORM=mor-hdi
endif
#FOR HATHWAY
ifeq ($(NDS_PLATFORM), HUAC01ZC)
FACADE=xtvma_api
MPEG_STANDARD=dvb
PLATFORM=mor-hdi
endif
#FOR DOGAN
ifeq ($(NDS_PLATFORM), HUAC04MS)
FACADE=xtvma_api
MPEG_STANDARD=dvb
PLATFORM=mor-hdi
endif
#For GET
ifeq ($(NDS_PLATFORM), KAE01ZC)
FACADE=xtvma_api
MPEG_STANDARD=dvb
PLATFORM=mor-hdi
endif
#FOR CHINA DTH
ifeq ($(NDS_PLATFORM), CAAC01MS)
FACADE=xtvma_api
MPEG_STANDARD=dvb
PLATFORM=mor_hdi
endif
#FOR YesMax II HDI
ifeq ($(NDS_PLATFORM), UEE06MS)
FACADE=xtvma_api
MPEG_STANDARD=dvb
PLATFORM=mor-hdi
endif
######################
# XTVFS SUB MODULES  #
######################
LIBRARIES_MAKEDIR_$(FACADE) := $(XTV_PATH)/xtvser/xtvfs/$(FACADE)/src
LIBRARIES_OUTDIR_$(FACADE) := $(XTV_PATH)/xtvser/xtvfs$(DISK_SIZE)/$(FACADE)

LIBRARIES_MAKEDIR_xtvfsmdmfacade := $(XTV_PATH)/xtvser/xtvfs/xtvfsmdmfacade
LIBRARIES_OUTDIR_xtvfsmdmfacade := $(XTV_PATH)/xtvser/xtvfs$(DISK_SIZE)/xtvfsmdmfacade

LIBRARIES_MAKEDIR_$(MDM_FACADE) := $(XTV_PATH)/xtvser/xtvfs/xtvfsmdmfacade/$(MDM_FACADE)/src
LIBRARIES_OUTDIR_$(MDM_FACADE) := $(XTV_PATH)/xtvser/xtvfs$(DISK_SIZE)/xtvfsmdmfacade/$(MDM_FACADE)

LIBRARIES_MAKEDIR_mpeg_standard := $(XTV_PATH)/xtvser/xtvfs/mpeg_standard
LIBRARIES_OUTDIR_mpeg_standard := $(XTV_PATH)/xtvser/xtvfs$(DISK_SIZE)/mpeg_standard

LIBRARIES_MAKEDIR_$(MPEG_STANDARD) := $(XTV_PATH)/xtvser/xtvfs/mpeg_standard/$(MPEG_STANDARD)/src
LIBRARIES_OUTDIR_$(MPEG_STANDARD) := $(XTV_PATH)/xtvser/xtvfs$(DISK_SIZE)/mpeg_standard/$(MPEG_STANDARD)

LIBRARIES_MAKEDIR_ertfs := $(XTV_PATH)/xtvser/xtvfs/ertfs/src
LIBRARIES_OUTDIR_ertfs := $(XTV_PATH)/xtvser/xtvfs$(DISK_SIZE)/ertfs

LIBRARIES_MAKEDIR_extmanager := $(XTV_PATH)/xtvser/xtvfs/extmanager/src
LIBRARIES_OUTDIR_extmanager := $(XTV_PATH)/xtvser/xtvfs$(DISK_SIZE)/extmanager

LIBRARIES_MAKEDIR_fat := $(XTV_PATH)/xtvser/xtvfs/fat/src
LIBRARIES_OUTDIR_fat := $(XTV_PATH)/xtvser/xtvfs$(DISK_SIZE)/fat

LIBRARIES_MAKEDIR_freespace := $(XTV_PATH)/xtvser/xtvfs/freespace/src
LIBRARIES_OUTDIR_freespace := $(XTV_PATH)/xtvser/xtvfs$(DISK_SIZE)/freespace

LIBRARIES_MAKEDIR_infrastructure := $(XTV_PATH)/xtvser/xtvfs/infrastructure/src
LIBRARIES_OUTDIR_infrastructure := $(XTV_PATH)/xtvser/xtvfs$(DISK_SIZE)/infrastructure

LIBRARIES_MAKEDIR_powermngr := $(XTV_PATH)/xtvser/xtvfs/powermngr/src
LIBRARIES_OUTDIR_powermngr := $(XTV_PATH)/xtvser/xtvfs$(DISK_SIZE)/powermngr

LIBRARIES_MAKEDIR_xtvfs_api := $(XTV_PATH)/xtvser/xtvfs/xtvfs_api/src
LIBRARIES_OUTDIR_xtvfs_api := $(XTV_PATH)/xtvser/xtvfs$(DISK_SIZE)/xtvfs_api

LIBRARIES_MAKEDIR_xtvfs_low := $(XTV_PATH)/xtvser/xtvfs/xtvfs_low/src
LIBRARIES_OUTDIR_xtvfs_low := $(XTV_PATH)/xtvser/xtvfs$(DISK_SIZE)/xtvfs_low

LIBRARIES_MAKEDIR_xtvfs_low_disk := $(XTV_PATH)/xtvser/xtvfs/xtvfs_low_disk/src
LIBRARIES_OUTDIR_xtvfs_low_disk := $(XTV_PATH)/xtvser/xtvfs$(DISK_SIZE)/xtvfs_low_disk

LIBRARIES_MAKEDIR_msd := $(XTV_PATH)/xtvser/xtvfs/msd/src
LIBRARIES_OUTDIR_msd := $(XTV_PATH)/xtvser/xtvfs$(DISK_SIZE)/msd

LIBRARIES_MAKEDIR_xtvfs_task := $(XTV_PATH)/xtvser/xtvfs/xtvfs_task/src
LIBRARIES_OUTDIR_xtvfs_task := $(XTV_PATH)/xtvser/xtvfs$(DISK_SIZE)/xtvfs_task

LIBRARIES_MAKEDIR_platform := $(XTV_PATH)/xtvser/xtvfs/platform
LIBRARIES_OUTDIR_platform := $(XTV_PATH)/xtvser/xtvfs$(DISK_SIZE)/platform

LIBRARIES_MAKEDIR_xtvma_api := $(XTV_PATH)/xtvser/xtvfs/xtvma_api/src
LIBRARIES_OUTDIR_xtvma_api := $(XTV_PATH)/xtvser/xtvfs$(DISK_SIZE)/xtvma_api

LIBRARIES_MAKEDIR_xtvfs_test_support := $(XTV_PATH)/xtvser/xtvfs/xtvfs_test_support/src
LIBRARIES_OUTDIR_xtvfs_test_support := $(XTV_PATH)/xtvser/xtvfs$(DISK_SIZE)/xtvfs_test_support


LIBRARIES_MAKEDIR_$(PLATFORM) := $(XTV_PATH)/xtvser/xtvfs/platform/$(PLATFORM)/src
LIBRARIES_OUTDIR_$(PLATFORM) := $(XTV_PATH)/xtvser/xtvfs$(DISK_SIZE)/platform/$(PLATFORM)


COMPONENT_INCLUDE_PATHS += ../inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include
COMPONENT_INCLUDE_PATHS += ./inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xtvfs/platform/$(PLATFORM)/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xtvfs/infrastructure/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xtvfs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xtvfs/test/test_support
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xtvfs/powermngr/inc

ifeq ($(NDS_BUILD_TYPE), debug)
 COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG)  XDEBUG_LAB_COMPILE_LEVEL  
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

# set warnings as errors
ifneq ($(ENABLE_LP64_SUPPORT), used)
ifeq ($(BUILD_SYSTEM), MOR)
COMPONENT_CC_OPTIONS_ADD+=-Werror
endif
endif
ifeq ($(NDS_PLATFORM), nwnp)
COMPONENT_CC_OPTIONS_ADD+=/WX
# in vs8 ignore warnings of unsafe function
ifeq ($(VS), _vs8)
COMPONENT_CC_OPTIONS_ADD+=/wd4996
endif
endif

include $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xtvfs/xtvfs_definitions.mk


