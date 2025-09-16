##############################################################################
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
#  Type of file :  sub-component level makefile
#  Description  :  makefile for MFS (sub-component of MSM)
#
##############################################################################
#
#  Modification History
#  --------------------
#
#  Preliminary version
#
##############################################################################
#
#  Symbols defined in this script
#  ------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component library
#
#  COMPONENT_INCLUDE_PATHS              Include paths for headers used by this 
#										component
#
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#										(will be passed to the compiler)
#
#  COMPONENT_SOURCE_LIBRARIES           Sub-libraries (identified by a logical 
#										name) that this component needs to 
#										link into a final executable (this
#										sub-libraries must be listed in 
#										msm_libraries.mk)
#
#  COMPONENTS_DIR						Relative path to the components
#										directory from the location of the
#										makefile
#
#  COMPONENT_C_FILES                    Space-separated list of .c files to
#										be compiled (adding /src as prefix)
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  NDS_ROOT                             Root directory
#
#  CPPDEFINES							Compiler flags list; consist of
#										variables received from the makefile 
#										that called us AND compiler flags
#										needed specifically for this component
#
#  SRCS									Space-separated list of .c source 
#										files for this component
#
##############################################################################

#
# src.mk contains a list of .c source files for this component
#
#*****************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#*****************************************************************************
#*****************************************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and msm_libraries.mk may also need to 
# be updated
#*****************************************************************************
COMPONENTS_DIR:=$(NDS_ROOT)/components
COMPONENT_NAME:=fusion_mediastreamer

#*****************************************************************************
# Compiler defines for this component
#*****************************************************************************

#
# Import the defines from MFS src.mk variables to FUSION2 variables
# (that is why the include of src.mk must be done beforehand)
#

#megha:no need to set this; what we need is SYSTEM_TYPE_FUSION  to be defined for this fusion compoennet
#SYSTEM_TYPE=fusion
#megha: No need to set this to true; but this is required by src.mk otherwise it throws the makefile error ; as such below is needed only as component cc define 
USING_DEVICES=true
#megha: No need to set this to true; below is needed only as component cc define 
#ENABLE_DISK=true
#megha: No need to set this; it is anyhow set to false ;  this is required by src.mk otherwise it throws the makefile error; so commenting there as well
#ENABLE_FT=false
ENABLE_PVR=true
MDI_INTERFACE=fusion
ENABLE_NETWORK_CLIENT=false
ENABLE_NETWORK_SERVER=false
MS_PORT=fusion
MS_PORT_VFS=mfs
#megha: no need to set this ; for fusion code fusion config manager is to be inckluded; commenting below since this conflicts with IVP mediastreamer config
#MS_PORT_CONFIG_MGR=fusion

#megha: changed cdi proxy to link to icdip
#CDI_PROXY=fusion2_mpm
CDI_PROXY=icdip
#megha: changed middleware to core
#MIDDLEWARE=fusion2
MIDDLEWARE=core

MS_MEM_ALLOC=fusion2_memman
MS_PROJECT=fusion
NET_LAYER=rtp
IPDG=real
NET_STACK=cdi
HIGH_API=msmcon

CDI_VERSION=issue4_4
MS_POLLING_VIDEO_DECODER=false
XTVFS_READ_WORKAROUND=true
CDI_ISSUE_10_SUPPORT=true
DISABLE_MONITOR=true
MS_PORT_CONFIG_TO_MEM=false
MS_ENABLE_SESSION=true

ENABLE_SECONDARY_SCRAMBLING=false

MS_ENABLE_DRM=false#			# Any DRM profile (NAGRA or VIDEOGUARD)
MS_ENABLE_DRM_WITH_GPDMA=false#         # NAGRA DRM profile with GPDMA (UPC)
MS_ENABLE_DRM_WITH_CRYPTO_DMA=false#    # Any DRM profile without GPDMA (COGECO,VOO)


COMPONENT_CC_DEFINES+=$(CPPDEFINES)


#from fusion compilation
COMPONENT_CC_DEFINES += APP_MGMT_SIGNAL_24_7_SERVICE_TYPE_82H 
COMPONENT_CC_DEFINES += APP_MGMT_SIGNAL_ETV_OTV_TRIGGER_MOD 
COMPONENT_CC_DEFINES += APP_MGMT_SIGNAL_RECOMMENDATION_OTV_PROMO_MOD 
COMPONENT_CC_DEFINES += CAPTION_TELETEXT_LEGACY_LAYOUT 
COMPONENT_CC_DEFINES += CAPTION_TELETEXT_TIRESIAS_FONT 
COMPONENT_CC_DEFINES += CAROUSEL_MHC 
COMPONENT_CC_DEFINES += CA_VIDEOGUARD_COPY_CONTROL_VIA_CCI 
COMPONENT_CC_DEFINES += CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH 
COMPONENT_CC_DEFINES += CA_VIDEOGUARD_PARENTAL_RESTRICT 
COMPONENT_CC_DEFINES += FRONT_END_SAT 
COMPONENT_CC_DEFINES += FRONT_END_SAT_SCANNING 
COMPONENT_CC_DEFINES += FUSION_APP_MGMT_SUPPORTED 
COMPONENT_CC_DEFINES += FUSION_CA_VIDEOGUARD_SUPPORTED 
COMPONENT_CC_DEFINES += FUSION_HEADEND_METADATA_SUPPORTED 
COMPONENT_CC_DEFINES += FUSION_HOME_NETWORK_SUPPORTED 
COMPONENT_CC_DEFINES += FUSION_METADATA_SUPPORTED 
COMPONENT_CC_DEFINES += FUSION_NDS_SERIALIZATION_SUPPORTED 
COMPONENT_CC_DEFINES += FUSION_NETWORK_SUPPORTED 
COMPONENT_CC_DEFINES += FUSION_PDL_SUPPORTED 
COMPONENT_CC_DEFINES += FUSION_PVOD_SUPPORTED 
COMPONENT_CC_DEFINES += FUSION_PVR_SUPPORTED 
COMPONENT_CC_DEFINES += FUSION_USER_ACTIVITY_SUPPORTED 
COMPONENT_CC_DEFINES += FUSION_VIDEOGUARD_NOTIFY_SUPPORTED 
COMPONENT_CC_DEFINES += HEADEND_METADATA_CMDC_CMC 
COMPONENT_CC_DEFINES += HEADEND_METADATA_EXTENDED_SCHEDULE_DEPTH 
COMPONENT_CC_DEFINES += HOME_NETWORK_MEDIA_RENDERER 
COMPONENT_CC_DEFINES += HOME_NETWORK_PLANNER_SERVER 
COMPONENT_CC_DEFINES += HOTPLUG_SUPPORT 
COMPONENT_CC_DEFINES += IPPV 
COMPONENT_CC_DEFINES += METADATA_SI_XSI_SSR 
COMPONENT_CC_DEFINES += NETWORK_CONFIGURE_LAN 
COMPONENT_CC_DEFINES += PDL_NDS_SECURE_AUTH 
COMPONENT_CC_DEFINES += PDL_SUPPORT_REMOTE_BOOKING_EMM 
COMPONENT_CC_DEFINES += PLAYER_PIN_HANDLING_A 
COMPONENT_CC_DEFINES += POWER_SAVING_AUTO_POWER_DOWN 
COMPONENT_CC_DEFINES += PVOD_LINEAR_TRANSPORT 
COMPONENT_CC_DEFINES += PVR_CHECK_XTV_STATUS 
COMPONENT_CC_DEFINES += PVR_CLASSIC_REVIEW_BUFFER 
COMPONENT_CC_DEFINES += SERIES_IMPLICIT_SERIES_DELETION 
COMPONENT_CC_DEFINES += SERIES_LINK_EVENTS_PRE_SIGNUP_START_TIME 
COMPONENT_CC_DEFINES += SERIES_SYNCHRONIZE_BOOKINGS_WITH_SIGNUPS 
COMPONENT_CC_DEFINES += SI_SERVICE_SCAN_XSI 
COMPONENT_CC_DEFINES += SOFTWARE_DOWNLOAD_NDS_LOADER 
COMPONENT_CC_DEFINES += SRM_ELEMENTARY_STREAMS_SELECTION_C 
COMPONENT_CC_DEFINES += SRM_USE_PI_SCHEDULE_FLAG_FOR_AVAILABILITY 
COMPONENT_CC_DEFINES += USB_SUPPORTED 
COMPONENT_CC_DEFINES += USER_ACTIVITY_AMS 
COMPONENT_CC_DEFINES += USER_ACTIVITY_ATR 
COMPONENT_CC_DEFINES += USER_ACTIVITY_SSP 
COMPONENT_CC_DEFINES += WIFI_SUPPORTED 
COMPONENT_CC_DEFINES += WLM_SUPPORTED 

ifeq ($(NDS_BUILD_TYPE), release)
COMPONENT_CC_DEFINES+= XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE
else	
#for ioctl debugs to appear
COMPONENT_CC_DEFINES +=MS_IOCTL_DEBUG=true
COMPONENT_CC_DEFINES+= XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_MAX
endif

ifeq ($(NDS_BUILD_TYPE), release)
#for release build watchdog is not needed
COMPONENT_CC_DEFINES += DISABLE_WATCHDOG
else
#megha: for  now disable watchdog for ms
COMPONENT_CC_DEFINES += DISABLE_WATCHDOG
endif

COMPONENT_CC_DEFINES += OTV_CAROUSEL_SUPPORTED 
COMPONENT_CC_DEFINES += XSI_SUPPORTED
COMPONENT_CC_DEFINES += NO_LAE 
COMPONENT_CC_DEFINES += GFX_IMAGE_NO_DITHERING 
COMPONENT_CC_DEFINES += GFX_PAINTER_NO_ARGB16_4444 
COMPONENT_CC_DEFINES += GFX_PAINTER_NO_ARGB16_4444_PREMULT 
COMPONENT_CC_DEFINES += GFX_PAINTER_NO_RGB16_565 
COMPONENT_CC_DEFINES += GFX_PAINTER_NO_SURFACE_RW 
COMPONENT_CC_DEFINES += MSCQ175308 
COMPONENT_CC_DEFINES += CA_CALLBACK 
COMPONENT_CC_DEFINES += COMPILE_AE_INCLUDED 
COMPONENT_CC_DEFINES += GIRGIT_RE 
COMPONENT_CC_DEFINES += GIRGIT_RE_FUSION 
COMPONENT_CC_DEFINES += EvolutionPVR 
COMPONENT_CC_DEFINES += FEATURE_HDSUPPORT 
COMPONENT_CC_DEFINES += GRE_SKIT 
COMPONENT_CC_DEFINES += FEATURE_OPTIMIZED_SERVICE_LIST 
COMPONENT_CC_DEFINES += SIM_PLUGIN_ENABLE_XSI 
COMPONENT_CC_DEFINES += P7401 
COMPONENT_CC_DEFINES += _XOPEN_SOURCE=600 
COMPONENT_CC_DEFINES += LEGACY_MIGRATION_SUPPORT 
COMPONENT_CC_DEFINES += SKYNZ_KAONNS1120_BCM7356_LNUX_01 
COMPONENT_CC_DEFINES += CPTC_FOR_CUNIT_ONLY 
COMPONENT_CC_DEFINES += ITERATION_7 
COMPONENT_CC_DEFINES += ITERATION_8 
COMPONENT_CC_DEFINES += ITERATION_9 
COMPONENT_CC_DEFINES += ITERATION_10 
COMPONENT_CC_DEFINES += MAGELLAN 
COMPONENT_CC_DEFINES += DMS_USE_FDM 
COMPONENT_CC_DEFINES += NEW_SFM_INTERFACE 
COMPONENT_CC_DEFINES += USE_UFDMFS 
COMPONENT_CC_DEFINES += USE_FDM_MEDIACONN 
COMPONENT_CC_DEFINES += FDM_FDMFS_MULTIPROC 
#megha: commenting below three since these are project defines and should not be getting used in mediastreamer; checked~~~~
#COMPONENT_CC_DEFINES += USE_DSMCC 
#COMPONENT_CC_DEFINES += DSMCC=10 
#COMPONENT_CC_DEFINES += DSMCC_SERVICE_GATEWAY_CHANGES_REGISTER_BROKEN 
COMPONENT_CC_DEFINES += FUSION_PROFILE 
COMPONENT_CC_DEFINES += CQ174490_AVMIXER_CORRUPTION_7401 
COMPONENT_CC_DEFINES += MEMMAN_TRUSTED_CLIENT 
COMPONENT_CC_DEFINES += CQ173135_REMOVE_HDCP_EVENTS 
COMPONENT_CC_DEFINES += NDS_APP_TYPE_GAUDI 
COMPONENT_CC_DEFINES += NO_JVM_INCLUDED 
COMPONENT_CC_DEFINES += MEMMAN_DUMP_FULL_ONCE 
COMPONENT_CC_DEFINES += CQ380004_USE_STB_SW_01 
COMPONENT_CC_DEFINES += MSCQ468212_WORKAROUND 
COMPONENT_CC_DEFINES += MSCQ550407_3DEPG

#actual MS componenet defines picked from fusion
COMPONENT_CC_DEFINES +=FIFO_NAME=\"/fifo/ms_fifo\"
COMPONENT_CC_DEFINES +=MS_USES_ES_FILTERS
COMPONENT_CC_DEFINES +=MS_USE_AUDIO_DECODER_DISCARD_CONTROL
COMPONENT_CC_DEFINES +=MS_USE_FRAME_DECODED
COMPONENT_CC_DEFINES +=DISABLE_MONITOR
COMPONENT_CC_DEFINES +=MS_LITTLE_ENDIAN
COMPONENT_CC_DEFINES +=XTVFS_CONFIG_POSIX_IO
#megha: below should be defined for mediastreamer form fusion; if the define is used commonly for fusion componenets move it to the outer makefile of fusion componenets
COMPONENT_CC_DEFINES +=SYSTEM_TYPE_FUSION
#megfha: below is reuired f since demux, decoder devices are used; the same FS is used in IVP mediastreamer as well. so define here
COMPONENT_CC_DEFINES +=USING_DEVICES
#megha: below should be enabled for disk access
COMPONENT_CC_DEFINES +=ENABLE_DISK

COMPONENT_CC_DEFINES +=CDI_ISSUE_10_SUPPORT

COMPONENT_CC_DEFINES +=CONFIG_FILE=\"/NDS/config/fusion_ms.CFG\"

COMPONENT_CC_DEFINES +=XTVFS_READ_WORKAROUND
COMPONENT_CC_DEFINES +=ENABLE_PVR
COMPONENT_CC_DEFINES +=MS_PLAY_GET_POSITION_WORKAROUND
COMPONENT_CC_DEFINES +=FUSION_MDI
COMPONENT_CC_DEFINES +=MS_ENABLE_SESSION
COMPONENT_CC_DEFINES +=POSIX_AND_CDI
COMPONENT_CC_DEFINES +=FUSION_POSIX_SUBSET
COMPONENT_CC_DEFINES +=FUSION_MIDDLEWARE
COMPONENT_CC_DEFINES +=MSM_NO_CRASH_ON_ASSERT

#megha: below may need to be defined for our IVP  to ensure there is no IPC to range manager; may need to have a relook on this; this is not done in fusion
#COMPONENT_CC_DEFINES +=MSM_NO_IPC

COMPONENT_C_FILES+=$(SRCS)

#*****************************************************************************
# List of sub-libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*****************************************************************************

#
#All sub-libraries are defined in the MSM's makefile
#
#COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES

#COMPONENT_SOURCE_LIBRARIES+=xi64
#COMPONENT_SOURCE_LIBRARIES+=xosglue
#COMPONENT_SOURCE_LIBRARIES+=fs_fos

#*****************************************************************************
# Include paths for this component
#*****************************************************************************

#COMPONENT_INCLUDE_PATHS:= \
#	$(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc \
#	$(COMPONENTS_DIR)/system_resource_management/pdm/inc \
#	$(COMPONENTS_DIR)/cmcf_evolution/inc \
#	$(COMPONENTS_DIR)/media_services/mcm/inc \
#	$(COMPONENTS_DIR)/media_services/mdm/inc \
#	$(COMPONENTS_DIR)/media_services/msm/src/mfs/inc \
#	$(COMPONENTS_DIR)/media_services/msm/inc \
#	$(COMPONENTS_DIR)/media_services/msm/src/shared/inc \
#	$(COMPONENTS_DIR)/information_services/dbengine/inc \
#	$(COMPONENTS_DIR)/media_services/msm/src/mfs/test/cunit/inc 
	
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_fusion_wrapper)/my_inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_fusion_wrapper)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_fusion_mfs)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_fusion_mediastreamer)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_fusion_metadata)
#megha: below required for linking cdiserver to core SHIm
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/HDI_CDI_SHIM_2_0/code/common/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/cdi_proxy/inc/
#below is required to include the xdebug related files
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
#*****************************************************************************
# DO NOT EDIT BELOW THIS LINE
#*****************************************************************************

#
# msm_libraries.mk is the MSM component makefile for building the
# libraries that each of the MSM sub-components builds
#
#include $(COMPONENTS_DIR)/media_services/msm/src/msm_libraries.mk   									<vignesh>

#
# libtary.mk is a generic makefile for building libraries
# (it should be included because this makefile builds a library)
#
include src.mk
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


