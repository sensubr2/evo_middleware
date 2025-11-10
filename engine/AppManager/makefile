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
#  File Name    :  Makefile
#  Version      :
#  Author       :  Vinod Kumar Mishra
#  Type of file :  makefile
#  Description  :  Script to compile AppManager library component
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision:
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

##This is to get the directory path listing for the different components
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

#This is to get the feature specific macros from customer specific folder
-include $(NDS_ROOT)/projects/$(CUSTOMER)/defines.mk

COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_appmanager)
SOURCE_OFFSET:=code/

include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME :=  appmanager

#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES:=
COMPONENT_CC_DEFINES+=APPMGR_BUILD_TYPE="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=APPMGR_BUILD_TARGET="\"$(NDS_PLATFORM)\""
COMPONENT_CC_DEFINES+=$(ENGINE_CONFIGURATION_DEFINES)
COMPONENT_CC_DEFINES+=COMP_ID="g_appmgr_comp_id"

ifeq ($(ENABLE_LP64_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_LP64_SUPPORT
endif

# Defines Generic to platform for this component
#*********************************************************

# Define Specific to platform for this component
#*********************************************************
ifeq ($(strip $(PLATFORM_API)), 40)
COMPONENT_CC_DEFINES+=API=40
endif
ifeq ($(strip $(PLATFORM_HDI)), 40)
COMPONENT_CC_DEFINES+=HDI=40
endif
ifeq ($(strip $(PLATFORM_CPU)), CPU_BIG_ENDIAN)
COMPONENT_CC_DEFINES+=CPU_BIG_ENDIAN
endif
ifeq ($(strip $(PLATFORM_CPU)), CPU_LITTLE_ENDIAN)
COMPONENT_CC_DEFINES+=CPU_LITTLE_ENDIAN
endif

ifeq ($(NDS_BUILD_TYPE), debug)
COMPONENT_CC_DEFINES+=DEBUG
COMPONENT_CC_DEFINES+=_DEBUG
endif

# java debugging for EPG
ifeq (used, $(strip $(FEATURE_MCHAI_DEBUGGER)))
COMPONENT_CC_DEFINES+= FEATURE_MCHAI_DEBUGGER
endif

##### Feature Specific Defines for this component #######
#*********************************************************


	ifeq ($(strip $(FEATURE_MULTIPLE_SURFACE_CANVAS)), used)
  	COMPONENT_CC_DEFINES+=FEATURE_MULTIPLE_SURFACE_CANVAS
	endif

# FEATURE_ALL started
ifeq ($(FEATURE_ALL), on)
#COMPONENT_CC_DEFINES+= FEATURE_LUMINOSITY_CONTROL
COMPONENT_CC_DEFINES+= FEATURE_IP_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_APPLICATION_SIGNING
COMPONENT_CC_DEFINES+= FEATURE_EPG_FREEZE_ON_ITV_TRANSITION
COMPONENT_CC_DEFINES+= FEATURE_OVERLAY_APP
COMPONENT_CC_DEFINES+= FEATURE_LONG_REPEAT_KEY_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_AUTO_STANDBY
COMPONENT_CC_DEFINES+= FEATURE_LEGACY_AND_ADV_BROWSER_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_METADATA_IMAGE_CACHING
COMPONENT_CC_DEFINES+= FEATURE_APPSTORE
COMPONENT_CC_DEFINES+= FEATURE_CMAF
# Else of Feature All
else

#*************************************************
# Luminosity Control FEATURE Support
#*************************************************
ifeq (used, $(strip $(FEATURE_LUMINOSITY_CONTROL)))
COMPONENT_CC_DEFINES+= FEATURE_LUMINOSITY_CONTROL
endif

# IP FEATURE Support Releated
#*************************************************
ifeq (used, $(strip $(FEATURE_IP_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_IP_SUPPORT
COMPONENT_CC_DEFINES+= RETURN_PATH_SUPPORTED
endif

ifeq (used, $(strip $(FEATURE_PSTN_CALLBACK)))
COMPONENT_CC_DEFINES+= FEATURE_PSTN_CALLBACK
COMPONENT_CC_DEFINES+= RETURN_PATH_SUPPORTED
endif

#*********************************************************
# Application Signing FEATURE Support Releated
#*************************************************
ifeq (used, $(strip $(FEATURE_APPLICATION_SIGNING)))
COMPONENT_CC_DEFINES+= FEATURE_APPLICATION_SIGNING
endif

#*********************************************************
# Netfront Browser  feature Support Releated
#*************************************************
ifeq (used, $(strip $(FEATURE_NETFRONT_BROWSER)))
COMPONENT_CC_DEFINES+= FEATURE_NETFRONT_BROWSER
endif

#*********************************************************
# WebKit Browser  feature Support Releated
#*************************************************
ifeq (used, $(strip $(FEATURE_WEBKIT_BROWSER)))
COMPONENT_CC_DEFINES+= FEATURE_WEBKIT_BROWSER
endif

#*********************************************************
# OPENGL feature Support required for blink browser
#*************************************************
ifeq ($(strip $(FEATURE_DV3_OPENGL_MULTI_PROC)), used)
COMPONENT_CC_DEFINES+=ENABLE_DV3_OPENGL_MULTI_PROC_MODE
endif

#*********************************************************
# NETFLIX Application feature Support Related
#*************************************************
ifeq (used, $(strip $(FEATURE_NETFLIX_APP)))
COMPONENT_CC_DEFINES+= FEATURE_NETFLIX_APP
endif
#*********************************************************
# COBALT Application feature Support Related
#*************************************************
ifeq (used, $(strip $(FEATURE_COBALT_APP)))
COMPONENT_CC_DEFINES+= FEATURE_COBALT_APP
endif
#*********************************************************
# overlay application feature Support Releated
#*************************************************
ifdef FEATURE_OVERLAY_APP
ifdef PLATFORM_MAX_ALLOWED_MESSAGE_COMMUNICATION
COMPONENT_CC_DEFINES+=MAX_ALLOWED_MESSAGE_COMMUNICATION=$(strip $(PLATFORM_MAX_ALLOWED_MESSAGE_COMMUNICATION))
endif
endif

#*********************************************************
# HID feature Support Releated
#*************************************************
ifeq (used, $(strip $(FEATURE_HID_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_HID_SUPPORT
endif


#*********************************************************
# Internal event QUEUE implementation
#*************************************************
ifdef PLATFORM_MAX_ALLOWED_INTERNAL_QUEUE_EVENTS
COMPONENT_CC_DEFINES+=MAX_MAX_ALLOWED_INTERNAL_QUEUE_EVENTS=$(strip $(PLATFORM_MAX_ALLOWED_INTERNAL_QUEUE_EVENTS))
endif

ifdef PLATFORM_MAX_ALLOWED_INTERNAL_QUEUE_SIZE
COMPONENT_CC_DEFINES+=MAX_ALLOWED_INTERNAL_QUEUE_SIZE=$(strip $(PLATFORM_MAX_ALLOWED_INTERNAL_QUEUE_SIZE))
endif

#*********************************************************
# EPG Freeze FEATURE Support Related
#*************************************************
ifeq (used, $(strip $(FEATURE_EPG_FREEZE_ON_ITV_TRANSITION)))
COMPONENT_CC_DEFINES+= FEATURE_EPG_FREEZE_ON_ITV_TRANSITION
endif

ifeq (used, $(strip $(FEATURE_OVERLAY_APP)))
COMPONENT_CC_DEFINES+= FEATURE_OVERLAY_APP
endif


ifeq (used, $(strip $(FEATURE_LEGACY_AND_ADV_BROWSER_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_LEGACY_AND_ADV_BROWSER_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_FLASH_ENGINE)))
COMPONENT_CC_DEFINES+= FEATURE_FLASH_ENGINE
endif

ifeq (used, $(strip $(FEATURE_ENHANCED_KEY_HANDLING)))
COMPONENT_CC_DEFINES+= FEATURE_ENHANCED_KEY_HANDLING
endif

ifeq (used, $(strip $(FEATURE_LONG_REPEAT_KEY_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_LONG_REPEAT_KEY_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_METADATA_IMAGE_CACHING)))
COMPONENT_CC_DEFINES+= FEATURE_METADATA_IMAGE_CACHING
endif

ifeq (used, $(strip $(FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION)))
COMPONENT_CC_DEFINES+=FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
endif

# AUTO STANDBY FEATURE Support Releated
#*************************************************
ifeq (used, $(strip $(FEATURE_AUTO_STANDBY)))
COMPONENT_CC_DEFINES+= FEATURE_AUTO_STANDBY
endif

#*************************************************
# INTERACTIVE HOURGLASS Disable Feature
#*************************************************
ifeq (used, $(strip $(FEATURE_DISABLE_INTERACTIVE_HOURGLASS)))
COMPONENT_CC_DEFINES+= FEATURE_DISABLE_INTERACTIVE_HOURGLASS
endif

ifeq (used, $(strip $(FEATURE_ANIMAGIK)))
COMPONENT_CC_DEFINES+= FEATURE_ANIMAGIK
endif

ifeq (3, $(strip $(FEATURE_ANIMAGIK_VERSION)))
COMPONENT_CC_DEFINES+= FEATURE_ANIMAGIK_V3
endif

ifeq (used, $(strip $(FEATURE_APPSTORE)))
COMPONENT_CC_DEFINES+= FEATURE_APPSTORE
endif
endif

ifeq ($(PLATFORM_GRAPHICS_TWO_SURFACE_MODEL), used)
COMPONENT_CC_DEFINES+=PLATFORM_GRAPHICS_TWO_SURFACE_MODEL
endif

ifeq ($(NDS_BUILD_TYPE), debug)
COMPONENT_CC_DEFINES+=_DEBUG
endif


ifeq ($(FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR), used)
COMPONENT_CC_DEFINES+= FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR
endif

#MULTIPROCESS FEATURE Support Related
#**************************************************
ifeq (used, $(strip $(FEATURE_MULTI_PROC_SYSTEM)))
COMPONENT_CC_DEFINES+= FEATURE_MULTI_PROC_SYSTEM
COMPONENT_CC_DEFINES+= ENABLE_MULTI_PROCESS_FRAMEWORK
endif

ifeq ($(FEATURE_ANDROID_PROFILE),used)
COMPONENT_CC_DEFINES+=FEATURE_ANDROID_PROFILE
endif

#NGB-H FEATURE Support Related
#**************************************************
ifeq ($(FEATURE_NGBH_SUPPORT),used)
COMPONENT_CC_DEFINES+=FEATURE_NGBH_SUPPORT
endif
#/TN
ifeq ($(FEATURE_CMAF),used)
COMPONENT_CC_DEFINES+= FEATURE_CMAF
endif

ifeq ($(FEATURE_GENIE_SUPPORT), used)
COMPONENT_CC_DEFINES+= FEATURE_GENIE_SUPPORT
endif
ifeq ($(FEATURE_VWS_SUPPORT),used)
COMPONENT_CC_DEFINES+= FEATURE_VWS_SUPPORT
endif

ifeq ($(FEATURE_NATIVE_FP),used)
COMPONENT_CC_DEFINES+= FEATURE_NATIVE_FP
endif

ifeq ($(ITV_EXCLUSIVE_FONT),used)
COMPONENT_CC_DEFINES+= ITV_EXCLUSIVE_FONT
endif

ifeq (used, $(strip $(FEATURE_DIAL_SERVER)))
COMPONENT_CC_DEFINES+= ENABLE_DIAL_SERVER
endif

ifeq (used, $(FEATURE_CMAF_2_0))
COMPONENT_CC_DEFINES+= FEATURE_CMAF_2_0
ifeq (used, $(strip $(FEATURE_JVM_FOR_CMAF)))
COMPONENT_CC_DEFINES+= FEATURE_JVM_FOR_CMAF
endif
endif

ifeq ($(CMAF_LOGS_ENABLE), ON)
COMPONENT_CC_DEFINES+=ENABLE_CMAF_LOGS
endif

#MULTIPLE APP CLIENTS Support Related
#**************************************************
ifeq ($(FEATURE_MULTIPLE_APP_CLIENTS_SUPPORT),used)
COMPONENT_CC_DEFINES+=FEATURE_MULTIPLE_APP_CLIENTS_SUPPORT
endif

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_interactiveheaders)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/davinci/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/services/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ipc_fw)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ipc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_process_config)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_appmanager)/code
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_appmanager)/code/appmgr_rpc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_blinkbrowser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/system/code
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_MHC_ACM)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vws)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vws)/platform/common/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vws)/platform/evo/utils/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vws)/platform/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_cmcf)/src/common/systemutil/libcomponents/cjson/inc

ifeq ($(USE_OSAL_INTERFACE_API),used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_OSAL)
endif

ifeq (used, $(strip $(FAETURE_CLEAR_VIEW_MODE_WEBKIT)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
endif


ifeq (used, $(strip $(FEATURE_ANIMAGIK)))
ifeq (3, $(strip $(FEATURE_ANIMAGIK_VERSION)))
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_animagik)/v3_0/include
#COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_animagik)/v3_0/include
else
#COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_animagik)/v2_0/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_animagik)/v2_0/include
endif
endif
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)

ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_WIN_STBS_02)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/FusionOSExt/inc
endif

ifeq (used, $(strip $(FEATURE_GENIE_SUPPORT)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/geniesupport/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)/../genie/code
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_notification_services)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_rnc)

ifeq (used, $(strip $(FEATURE_ANDROID_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_ANDROID_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_ipc_fw)/android_shm
endif

##############################################################
#FEATURE_WATER_MARKING_SUPPORT FEATURE Support Related       #
# To support FEATURE_CIVOLUTION_ONE_STEP_WATERMARKING,       #
# make FEATURE_WATER_MARKING_SUPPORT=CIVOL_used in defines.mk#
##############################################################
ifeq (used, $(findstring used, $(FEATURE_WATER_MARKING_SUPPORT)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_watermark)
COMPONENT_CC_DEFINES+=ENABLED_WATER_MARKING_SUPPORT
ifeq ($(strip $(FEATURE_WATER_MARKING_SUPPORT)),CIVOL_used)
COMPONENT_CC_DEFINES+=CIVOL_WATER_MARKING_USED
else
ifeq ($(strip $(FEATURE_WATER_MARKING_SUPPORT)),RWM_used)
COMPONENT_CC_DEFINES+=RWM_WATER_MARKING_USED
endif
endif
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

