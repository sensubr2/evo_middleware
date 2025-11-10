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
COMPONENT_NAME:=fusion_mfs
#include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk   									<vignesh>
#include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include src.mk

#*****************************************************************************
# Compiler defines for this component
#*****************************************************************************

#
# Import the defines from MFS src.mk variables to FUSION2 variables
# (that is why the include of src.mk must be done beforehand)
#
COMPONENT_CC_DEFINES+=$(CPPDEFINES)

ifeq ($(NDS_BUILD_TYPE), release)
COMPONENT_CC_DEFINES += XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE
else
COMPONENT_CC_DEFINES += XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_MAX
#following is required to print the vfile and shrec file data once it is read;
COMPONENT_CC_DEFINES += MFS_DEBUG
endif

COMPONENT_CC_DEFINES += MFS_MULTIPLE_DISK_SUPPORTED

ifeq ($(findstring MFS_ENABLE_MOCK,${NDS_DEFINES}),MFS_ENABLE_MOCK)
COMPONENT_CC_DEFINES += CUNIT_METADATA_MOCKS
COMPONENT_CC_DEFINES += CUNIT_PFM_MOCKS
COMPONENT_CC_DEFINES += LEGACY_MIGRATION
endif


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

COMPONENT_C_FILES+=$(SRCS)

#*****************************************************************************
# List of sub-libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*****************************************************************************


#*****************************************************************************
# Include paths for this component
#*****************************************************************************

	
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/api_4_0/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi4/INC
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_xtvfs)/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_fusion_wrapper)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_fusion_wrapper)/my_inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_fusion_metadata)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_fusion_mfs)
#below is required to include the xdebug related files
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc

$(info $$COMPONENT_INCLUDE_PATHS for mfs is [${COMPONENT_INCLUDE_PATHS}])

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
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


