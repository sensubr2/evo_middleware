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
#  Description  :  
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




#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to 
# be updated
#*********************************************************
COMPONENTS_DIR:=$(NDS_ROOT)/components
COMPONENT_NAME:= fusion_metadata
#include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk

#
# include the Fusion2 MDI makefile
#
include src.mk

#*********************************************************
# Compiler defines for this component
#*********************************************************

#
# import the defines from metadata src.mk variables to fusion2 variables
#
COMPONENT_CC_DEFINES+=$(CPPDEFINES)
COMPONENT_C_FILES+=$(SRCS)

#
# second flag (INCLUDE_TVC) added temporarily to apply
# its functionality in meta_rsp and meta_mw
# (until now was turned on when IFrame detection is on)
#
COMPONENT_CC_DEFINES+= INCLUDE_TVC \
	META_BUILD_FUSION \
	META_MFS_PLATFORM \
	META_BUILD_IFRAME_AVC_SKYHD \
	META_BUILD_MULTIPLE	\
	
#******************* THIS CODE MUST BE CHANGED WHEN FUSION_DRM_SUPPORTED DEFINEDS *******************


ifeq ($(findstring HOME_NETWORK_STREAMING_SERVER,${FUSION_PROFILE_DEFINES}),HOME_NETWORK_STREAMING_SERVER)
$(warning WARNING metadata: HOME_NETWORK_STREAMING_SERVER)
	COMPONENT_CC_DEFINES += META_RASP_SHARING
endif

# the same "ifeq"s exist also in the src.mk
ifneq ($(findstring FUSION_DRM_SUPPORTED,${FUSION_PROFILE_DEFINES}),)
ifneq ($(findstring HOME_NETWORK_STREAMING_SERVER,${FUSION_PROFILE_DEFINES}),)
$(warning WARNING FUSION_DRM_SUPPORTED)
	COMPONENT_CC_DEFINES += META_BUILD_ES_PES_INDEXING
ifeq ($(findstring FUSION_CA_VIDEOGUARD_SUPPORTED,${FUSION_PROFILE_DEFINES}),FUSION_CA_VIDEOGUARD_SUPPORTED)
$(warning WARNING FUSION_DRM_SUPPORTED and FUSION_CA_VIDEOGUARD_SUPPORTED assuming cogeco)
# we need a flag for cogeco since the modules contexts allocation is compile time 
	COMPONENT_CC_DEFINES += META_COGECO
endif
endif
endif

# the same "ifeq"s exist also in the src.mk
# hack for ETHAN, GET and CANAL_D since DRM is not set yet
ifneq (,$(filter $(NDS_PLATFORM),ETHAN_SKYH410_STMONACO_LNUX_01 DARWIN_SKY97425_BCM7425_LNUX_01 CANALD_KAONCO1200C_BCM7356_LNUX_01 CANALD_KAONCO1200S_BCM7424_LNUX_01 GET_PACED067_BCM7424_LNUX_01))
	COMPONENT_CC_DEFINES += META_BUILD_ES_PES_INDEXING
endif

#scrambled record (darwin & GPVR ...)
ifeq ($(findstring FUSION_CA_VIDEOGUARD_SUPPORTED,${FUSION_PROFILE_DEFINES}),FUSION_CA_VIDEOGUARD_SUPPORTED)
ifneq ($(findstring META_BUILD_ES_PES_INDEXING,${COMPONENT_CC_DEFINES}),META_BUILD_ES_PES_INDEXING)
$(warning FUSION_CA_VIDEOGUARD_SUPPORTED and not META_BUILD_ES_PES_INDEXING)
	COMPONENT_CC_DEFINES += META_CA_VIDEOGUARD
endif	
endif	

ifneq ($(findstring LEGACY_MIGRATION_SNZ_TO_FUSION ,${FUSION_PROFILE_DEFINES}),)
	COMPONENT_CC_DEFINES += META_ENLARGED_PMT
endif
#******************* THIS CODE MUST BE CHANGED WHEN FUSION_DRM_SUPPORTED DEFINEDS *******************
	
ifeq ($(findstring FUSION_DYNAMIC_TSA_SUPPORTED, $(FUSION_PROFILE_DEFINES)), FUSION_DYNAMIC_TSA_SUPPORTED)
COMPONENT_CC_DEFINES += META_AD_SMART
endif

# the same "ifeq"s exist also in the src.mk
VIDEO_GUARD=$(filter FUSION_CA_VIDEOGUARD_SUPPORTED , $(FUSION_PROFILE_DEFINES))
PDL_BDL=$(filter FUSION_BDL_SUPPORTED FUSION_PDL_SUPPORTED , $(FUSION_PROFILE_DEFINES))
ifneq ($(and $(PDL_BDL),$(VIDEO_GUARD)),)
COMPONENT_CC_DEFINES += META_PDL
endif

# the same "ifeq"s exist also in the src.mk
ifneq (, $(filter FUSION_BDL_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
COMPONENT_CC_DEFINES += META_BDL
endif

ifeq ($(NDS_BUILD_TYPE), release)
COMPONENT_CC_DEFINES += XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE
#Below define is not mandatory; Defining below will remove some unnecessory debug code which otherwise also will
#not be printed in release mode
COMPONENT_CC_DEFINES += META_NON_DEBUG
else
#all Fusion MDI logging is via xdebugs; set the relevant level here if we need lesser level of logs.
COMPONENT_CC_DEFINES += XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_MAX
#fowwlowing define is just to print the line when the context is released
COMPONENT_CC_DEFINES += META_PRINT_RELEASE_CONTEXT_LINE
#following is required for declatarion of few variables in the code which are printed;
# Always enable this to get any logs for metadata otherwise compilation problems will be seen,
COMPONENT_CC_DEFINES += META_FULL_MODULE_DEBUG
#commenting this because this is used only for MetaUtlPrintf which is not used in our case since we use directly xdebugs
#COMPONENT_CC_DEFINES += XDEBUG_LAB_COMPILE_LEVEL
# To enable MDI ASSERT	
#COMPONENT_CC_DEFINES+= META_ASSERT_ENABLED
# enable to test MDI with short mblocks
#COMPONENT_CC_DEFINES+= META_MBLOCK_TEST 
# enable extra debug on memory allocation
#COMPONENT_CC_DEFINES+= META_MEMORY_DEBUG
#megha: carange uses diag'; mapped this to printf so below is not needed
#COMPONENT_CC_DEFINES +=CARNG_NON_DEBUG
endif
	

#META_REUSE_WRITE_HANDLES \


ifeq ($(findstring HOME_NETWORK_SHARED_PLANNER_SERVER, $(FUSION_PROFILE_DEFINES)), HOME_NETWORK_SHARED_PLANNER_SERVER)
	COMPONENT_CC_DEFINES += META_SHARED_PLANNER
endif

# ifeq ($(DUMMY_BUILD_OPTION), YES)
# COMPONENT_CC_DEFINES+= DUMMY_BUILD_OPTION
# endif

#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************

#COMPONENT_SOURCE_LIBRARIES:=sim_toolbox_src 

#*********************************************************
# Include paths for this component
#*********************************************************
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
COMPONENT_CC_DEFINES += MFS_MULTIPLE_DISK_SUPPORTED 
COMPONENT_CC_DEFINES += FUSION_POSIX_SUBSET 
COMPONENT_CC_DEFINES += FUSION_MIDDLEWARE 
COMPONENT_CC_DEFINES += MSM_NO_CRASH_ON_ASSERT 

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_fusion_wrapper)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_fusion_mfs)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_xtvfs)/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_fusion_wrapper)/my_inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_fusion_metadata)
#below is required to include the xdebug related files
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc



$(info $$COMPONENT_INCLUDE_PATHS for mdi is [${COMPONENT_INCLUDE_PATHS}])

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

#COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES

#
# msm_libraries.mk is the MSM component makefile for building the
# libraries that each of the MSM sub-components builds
#
#include $(COMPONENTS_DIR)/media_services/msm/src/msm_libraries.mk

#set worining as errors
#COMPONENT_CC_OPTIONS_ADD+= -Werror 
#-Wswitch-enum
#
# libtary.mk is a generic makefile for building libraries
# (it should be included because this makefile builds a library)
#
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
