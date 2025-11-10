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

#This is to get the directory path listing for the different components
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

#This is to get the feature specific macros from customer specific folder
-include $(NDS_ROOT)/projects/$(CUSTOMER)/defines.mk

COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_cmcf)
SOURCE_OFFSET:=src/
include src.mk
include $(SOURCE_OFFSET)common/src.mk


ENABLE_CMCF_TEST:=unused
COMPONENT_CC_DEFINES:=

#**************************************************************************
# If component is build in debug mode then enable default
# debug level for MHC. This needs to exported while
# compiling MHC source files in debug mode.
# Default value for this is '0'.
# Debug levels for MHC are
#       0. No severity is required.
#       1. Anything from which the STB cannot recover.
#       2. Critical errors from which there is no recovery code.
#       3. Intended for errors from which the component can recover.
#       4. Should be used for any unexpected flow.
#       5. To report major events in normal flow.
#       6. Exit level.
#       7. Entry level.
#       8. For return status.
#       9. For checking parameters.
#
#For setting the debug level at debug mode, DIAG_DEBUG_LEVEL value has
#to set at compilation time.
#**************************************************************************
ifeq (debug, $(NDS_BUILD_TYPE))
  ifneq (1, $(DIAG_DEBUG_LEVEL))
    ifneq (2, $(DIAG_DEBUG_LEVEL))
      ifneq (3, $(DIAG_DEBUG_LEVEL))
        ifneq (4, $(DIAG_DEBUG_LEVEL))
          ifneq (5, $(DIAG_DEBUG_LEVEL))
            ifneq (6, $(DIAG_DEBUG_LEVEL))
              ifneq (7, $(DIAG_DEBUG_LEVEL))
                ifneq (8, $(DIAG_DEBUG_LEVEL))
                  ifneq (9, $(DIAG_DEBUG_LEVEL))
                    DIAG_DEBUG_LEVEL:=0
                  endif
                endif
              endif
            endif
          endif
        endif
      endif
    endif
  endif
else
  DIAG_DEBUG_LEVEL:=0
endif

###############
# MH Carousel #
###############
ifeq ($(FEATURE_MHC_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_MHC_SUPPORT
endif

##########################
#      MHSI SUPPORT      #
##########################
ifeq ($(FEATURE_MHSI_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_MHSI_SUPPORT
ifeq ($(FEATURE_IBSI_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_IBSI_SUPPORT
endif
ifeq ($(FEATURE_BFS_SUPPORT),used)
COMPONENT_CC_DEFINES+=SQLITE_OS_BFS
COMPONENT_CC_DEFINES+=ENABLE_BFS_USED
else
COMPONENT_CC_DEFINES+=TEMPFS_USED
endif
endif

##########################
#     HEPC SUPPORT    #
##########################
ifeq ($(FEATURE_HE_PURCHASE_SUPPORT),used)
COMPONENT_CC_DEFINES+= ENABLE_HE_PURCHASE_SUPPORT
endif

ifeq ($(FEATURE_GSA_PURCHASE_HISTORY),used)
COMPONENT_CC_DEFINES+= ENABLE_GSA_PURCHASE_HISTORY_SUPPORT
endif

##########################
#     LIBCURL SUPPORT    #
##########################
ifeq ($(MHC_HTTP_WRAPPER_USES),HTTP_LIBCURL)
COMPONENT_CC_DEFINES+=ENABLE_HTTP_CURL_SUPPORT
endif

##########################
#      RMD SUPPORT      #
##########################
ifeq ($(FEATURE_RICH_METADATA), used)
COMPONENT_CC_DEFINES+=ENABLE_RMD_SUPPORT
endif

ifeq ($(FEATURE_MDM_THUMBNAIL_CACHING), used)
COMPONENT_CC_DEFINES+=ENABLE_MDM_THUMBNAIL_SUPPORT
COMPONENT_CC_DEFINES+=SQLITE_OS_OFS
endif

ifeq ($(FEATURE_CHANNEL_LOGO),IP)
COMPONENT_CC_DEFINES+=ENABLE_MDM_CHANNELLOGO_SUPPORT
COMPONENT_CC_DEFINES+=SQLITE_OS_OFS
endif

#########################
# GLOBAL SEARCH FEATURE #
#########################
ifeq ($(FEATURE_GLOBAL_SEARCH),used)
# When FEATURE_EMD_SUPPORT is enabled, GSA and it's plugins are part of data_provider component.
# No memory allocation should be done for GSA components when EvoDB is on.
ifneq ($(FEATURE_EMD_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_GSA_SUPPORT
endif
endif

ifeq ($(FEATURE_IP_CMDC_CLIENT),used)
COMPONENT_CC_DEFINES+=ENABLE_CMDC_SUPPORT
endif

ifeq ($(FEATURE_IP_CMDC_SI_CLIENT),used)
COMPONENT_CC_DEFINES+=ENABLE_CMDC_SUPPORT
endif

#########################
# UNIFIED PLANNER FEATURE #
#########################
ifeq ($(FEATURE_UNIFIED_PLANNER_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_UNIFIED_PLANNER_SUPPORT
endif

#########################
# NPVR FEATURE #
#########################
ifeq ($(FEATURE_NPVR_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_NPVR_SUPPORT
endif

###############################
# CMCF SYSTEM ITC SUPPORT  #
###############################
ifeq ($(CMCF_INC_SYSTEM_ITC), used)
COMPONENT_CC_DEFINES+=ENABLE_CMCF_SYSTEM_ITC_SUPPORT
endif

###############################
# CMCF SYSTEM STRING SUPPORT  #
###############################
ifeq ($(CMCF_INC_SYSTEM_STRING),used)
COMPONENT_CC_DEFINES+=ENABLE_CMCF_SYSTEM_STRING_SUPPORT
endif

###############################
# CMCF SYSTEM ALARM SUPPORT  #
###############################
ifeq ($(CMCF_INC_SYSTEM_ALARM),used)
COMPONENT_CC_DEFINES+=ENABLE_CMCF_SYSTEM_ALARM_SUPPORT
endif

###############################
# CMCF SYSTEM LOCATOR SUPPORT #
###############################
ifeq ($(CMCF_INC_SYSTEM_LOCATOR),used)
COMPONENT_CC_DEFINES+=ENABLE_CMCF_SYSTEM_LOCATOR_SUPPORT
endif

#####################
# Remote UI Service #
#####################
ifeq ($(FEATURE_UPNP_REMOTE_UI_SERVICE),used)
COMPONENT_CC_DEFINES+=ENABLE_REMOTE_UI_SERVICE
endif


#######################
# UPNP Media Renderer #
#######################
ifeq ($(FEATURE_UPNP_MEDIARENDERER),used)
COMPONENT_CC_DEFINES+=ENABLE_UPNP_MEDIARENDERER
endif

###########################
#UPNP Media Server Support#
###########################
ifeq ($(FEATURE_UPNP_MEDIASERVER),used)
#This define is to enable UMS DM
COMPONENT_CC_DEFINES+=ENABLE_UPNP_MEDIASERVER
endif

###########################
#  Media Center Support   #
###########################

ifeq ($(FEATURE_MEDIA_CENTER),used)
COMPONENT_CC_DEFINES+=ENABLE_METADATA_AGGREGATOR
endif

ifeq ($(FEATURE_MR_DVR_CLIENT_PH2),used)
COMPONENT_CC_DEFINES+=ENABLE_METADATA_AGGREGATOR
endif

##### PANORAMA COREDIAG REMOTE DEBUGGING #####
ifeq ($(FEATURE_REMOTEDIAG_PANORAMA),used)
COMPONENT_CC_DEFINES+=REMOTE_PANORAMA
endif

ifneq (,$(strip $(FEATURE_CORE_SQLITE_VERSION)))
COMPONENT_CC_DEFINES+=ENABLE_CORE_NEW_SQLITE_VERSION
endif

############ VWS INFRA ##############
ifeq ($(FEATURE_VWS_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_VWS_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_NOTIFICATION_SERVICES_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_NOTIFICATION_SERVICES_SUPPORT
endif
#####################################

ifeq ($(FEATURE_DIAL_SERVER),used)
COMPONENT_CC_DEFINES+=ENABLE_DIAL_SERVER
endif

###########################
#Multi Process FW Support #
###########################
ifeq ($(FEATURE_MULTI_PROC_SYSTEM),used)
COMPONENT_CC_DEFINES+=ENABLE_MULTI_PROCESS_FRAMEWORK
COMPONENT_CC_DEFINES+=ENABLE_MEMORY_POOL_HANDLE_INFO
endif

###############
# FOR DUPM #
###############
ifeq ($(FEATURE_CONTENT_USER_RATING),used)
COMPONENT_CC_DEFINES+=ENABLE_DUPM_CMDC_AGENT
endif

ifeq ($(FEATURE_VOD_CATALOGUE_ID_FROM_UPM_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_DUPMC
endif

ifeq ($(FEATURE_ENABLE_ABR_SESSION_MANAGEMENT),used)
COMPONENT_CC_DEFINES+=ENABLE_ABR_SESSION_MANAGEMENT
endif

ifeq ($(FEATURE_MULTIDRM_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_MULTIDRM_SUPPORT
endif
##########################
#  DSAM SUPPORT          #
##########################
ifeq ($(FEATURE_DSAM_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_DSAM_SUPPORT
endif


###################
# For HTTP SERVER #
###################
ifeq ($(FEATURE_HTTP_SERVER),used)
COMPONENT_CC_DEFINES+=ENABLE_HTTP_SERVER
endif

########################
# For HTTP SERVER AGENT#
########################
ifeq ($(FEATURE_HTTP_SERVER_AGENT),used)
COMPONENT_CC_DEFINES+=ENABLE_HTTP_SERVER_AGENT
endif

##################################################################
# For MW As SO, so that it can be loaded in android application. #
##################################################################
ifeq ($(FEATURE_BUILD_MW_AS_SO),used)
COMPONENT_CC_DEFINES+=ENABLE_BUILD_MW_AS_SO
endif

#########################
# ENABLE LOCALSI PLUGIN #
#########################
ifeq ($(FEATURE_LOCALSI_PLUGIN),used)
COMPONENT_CC_DEFINES+=ENABLE_LOCALSI_PLUGIN
endif

###################
# For PCDB Support #
###################
ifeq ($(FEATURE_PCDB_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_PCDB_SUPPORT
endif

ifeq ($(FEATURE_IP_MULTI_PROCESS_ENV_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_IP_MULTI_PROCESS_ENV_SUPPORT
endif

###################
# For ZLIB Util Support #
###################
ifeq ($(FEATURE_VOD_PHASE3),used)
ifeq ($(FEATURE_BFS_SUPPORT),used)
COMPONENT_CC_DEFINES+=ZLIB_MULTI_FS_SUPPORT
else
ifeq ($(FEATURE_TMPFS_SUPPORT),used)
COMPONENT_CC_DEFINES+=ZLIB_MULTI_FS_SUPPORT
endif
endif
endif

#*********************************************************
# For C-Unit config and ITC path is taken from export variable.
#*********************************************************
ifeq ($(BUILD_UNIT_TEST), yes)
ifneq ($(CONFIG_DESTINATION_PATH), )
COMPONENT_CC_DEFINES+=CMCF_CONFIG_DESTINATION_PATH='"$(CONFIG_DESTINATION_PATH)"'
endif
ifneq ($(SYSTEM_ITC_DESTINATION_PATH), )
COMPONENT_CC_DEFINES+=CMCF_SYSTEM_ITC_PATH='"$(SYSTEM_ITC_DESTINATION_PATH)"'
endif
endif


#*********************************************************
# If component is build in debug mode then enable debug
# level for CMC.
#*********************************************************
ifeq (debug, $(NDS_BUILD_TYPE))
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DIAG_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_ENABLE_ASSERT
COMPONENT_CC_DEFINES+=DEBUG_STRINGS_TO_RS232
COMPONENT_CC_DEFINES+=DEBUG
COMPONENT_CC_DEFINES+=SYSTEMUTIL_MUTEX_DEBUG
COMPONENT_CC_DEFINES+=PRINTF_SUPPORTED
else ifeq (debug_selected, $(NDS_BUILD_TYPE))
COMPONENT_CC_DEFINES+=DIAG_ENABLE_ASSERT
else
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=0
endif

ifeq ($(CMCF_D), ON)
COMPONENT_CC_DEFINES+=DEBUG_STRINGS_TO_RS232
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=3

#COMPONENT_CC_DEFINES+=ENABLE_MEMORY_POOL_HANDLE_INFO
#COMPONENT_CC_DEFINES+=ENABLE_MEMMAN_POOL_STATS
endif

###########################
# DAI-SDK DEBUG SUPPORT   #
###########################
ifeq (used, $(FEATURE_DAI_SDK))
ifeq (on, $(ENABLE_LDAI_LOGS))
COMPONENT_CC_DEFINES+=DEBUG_STRINGS_TO_RS232
COMPONENT_CC_DEFINES+=PRINTF_SUPPORTED
endif
endif

###########################
# XDEBUG FEATURE SUPPORT  #
###########################
ifeq ($(CORE_XDEBUG_PATH),XDEBUG)
COMPONENT_CC_DEFINES+=CMCF_ENABLE_XDEBUG_SUPPORT
endif

ifeq ($(FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT),used)
COMPONENT_CC_DEFINES+=CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT
endif


ifeq ($(DRIVERS_API),cdi)
COMPONENT_CC_DEFINES+=CDI
endif

#*********************************************************
# Enables compilation of test code
#*********************************************************
ifeq ($(ENABLE_CMCF_TEST), used)
ifeq ($(USE_BASIC_CUNIT_TESTING),used)
COMPONENT_CC_DEFINES+=CUNIT_USE_BASIC
endif
endif

ifeq ($(CMCF_MEMMAN_MEM_CHECKER),used)
COMPONENT_CC_DEFINES+=ENABLE_MEMORY_CHECKER
ifeq ($(FEATURE_DEBUG_STACK_TRACE),used)
COMPONENT_CC_DEFINES+=ENABLE_MEMORY_CHECKER_STACK_TRACE
endif
endif

ifeq ($(FEATURE_RCE_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_RCE_SUPPORT
endif


#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME :=  cmcf

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_cmcf)/src/common/systemutil/libcomponents/ixml/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_cmcf)/src/common/systemutil/libcomponents/cjson/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_cmcf)/src/common/systemutil/libcomponents/md5
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_cmcf)/src/common/systemutil/libcomponents/xz
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/memman/code

ifneq (,$(strip $(FEATURE_CORE_SQLITE_VERSION)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/sqlite/$(FEATURE_CORE_SQLITE_VERSION)/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/sqlite/$(FEATURE_CORE_SQLITE_VERSION)/code/port
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/sqlite/inc
endif

ifeq (cdi, $(DRIVERS_API))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_FOS)
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_platform_header)
endif

ifeq ($(CMCF_MEMMAN_MEM_CHECKER),used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/cmcf_evolution/src/common/memman/src
endif

ifneq (cdi,$(DRIVERS_API))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf_hdi)
endif

#$(shell ./inc/hdi/config/hexconvert.exe $(LIBRARIES_INCDIR_cmcf_config_source)/mhsi.cfg ./inc/hdi/config/mhsi.h g_mhsi_config)

ifneq (cdi, $(DRIVERS_API))

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)/hdi/config
ifeq ($(NDS_HOST),win32)
$(shell ./inc/hdi/config/hexconvert.exe $(LIBRARIES_INCDIR_cmcf_config_source)/systemstring.cfg ./inc/hdi/config/systemstring_hdi_config.h g_systemstring_config)
else
$(shell ./inc/hdi/config/hexconvert.lnx $(LIBRARIES_INCDIR_cmcf_config_source)/systemstring.cfg ./inc/hdi/config/systemstring_hdi_config.h g_systemstring_config)
endif

ifeq (used, $(FEATURE_MHSI_SUPPORT))
COMPONENT_CC_DEFINES+=ENABLE_MHSI_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)/hdi/config
ifeq ($(NDS_HOST),win32)
$(shell ./inc/hdi/config/hexconvert.exe $(LIBRARIES_INCDIR_cmcf_config_source)/mhsi.cfg ./inc/hdi/config/mhsi.h g_mhsi_config)
else
$(shell ./inc/hdi/config/hexconvert.lnx $(LIBRARIES_INCDIR_cmcf_config_source)/mhsi.cfg ./inc/hdi/config/mhsi.h g_mhsi_config)
endif
endif

#####################################
#      MULTIPLE DONGLE SUPPORT      #
#####################################
ifeq (used, $(FEATURE_MULTIPLE_USB_DONGLES_SUPPORT))
COMPONENT_CC_DEFINES+=ENABLE_MULTIPLE_USB_DONGLES_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)/hdi/config
ifeq ($(NDS_HOST),win32)
$(shell ./inc/hdi/config/hexconvert.exe $(LIBRARIES_INCDIR_cmcf_config_source)/usb_dongle.cfg ./inc/hdi/config/usb_dongle.h g_usb_dongle_config)
else
$(shell ./inc/hdi/config/hexconvert.lnx $(LIBRARIES_INCDIR_cmcf_config_source)/usb_dongle.cfg ./inc/hdi/config/usb_dongle.h g_usb_dongle_config)
endif
endif

ifeq (used, $(FEATURE_MHC_SUPPORT))
COMPONENT_CC_DEFINES+=ENABLE_MHC_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)/hdi/config
ifeq ($(NDS_HOST),win32)
$(shell ./inc/hdi/config/hexconvert.exe $(LIBRARIES_INCDIR_cmcf_config_source)/mhc.cfg ./inc/hdi/config/mhc.h g_mhc_config)
else
$(shell ./inc/hdi/config/hexconvert.lnx $(LIBRARIES_INCDIR_cmcf_config_source)/mhc.cfg ./inc/hdi/config/mhc.h g_mhc_config)
endif
endif

ifeq (used, $(FEATURE_POSIX_ON_HDI_SUPPORT))
COMPONENT_CC_DEFINES+=SUPPORT_POSIX
endif

endif

#Encodings supported in CMCF System String are:
#COMPONENT_CC_DEFINES+=SYSTEMSTRING_ISO_8859_SUPPORT
#COMPONENT_CC_DEFINES+=SYSTEMSTRING_BIG5_SUPPORT
#COMPONENT_CC_DEFINES+=SYSTEMSTRING_ISO_10646_1_SUPPORT
#COMPONENT_CC_DEFINES+=SYSTEMSTRING_KSC5601_1987_SUPPORT
#COMPONENT_CC_DEFINES+=SYSTEMSTRING_GB_2312_1980_SUPPORT
#COMPONENT_CC_DEFINES+=SYSTEMSTRING_UTF8_SUPPORT

#UTF 16 is implemented according to Unicode standards.Enabling it for projects with IP_CMDC_SI_CLIENT feature enabled
#ULive01919052
ifeq ($(FEATURE_IP_CMDC_SI_CLIENT),used)
COMPONENT_CC_DEFINES+=SYSTEMSTRING_UTF16_SUPPORT
endif

ifeq ($(FEATURE_MEDIA_GATEWAY_CLIENT),used)
COMPONENT_CC_DEFINES+=SYSTEMSTRING_BASE64_SUPPORT
endif

ifeq ($(FEATURE_MEDIA_GATEWAY),used)
COMPONENT_CC_DEFINES+=SYSTEMSTRING_BASE64_SUPPORT
endif
# UTF8 is enabled by default
COMPONENT_CC_DEFINES+=SYSTEMSTRING_UTF8_SUPPORT

ifeq (used, $(FEATURE_GLOBAL_SEARCH))
    COMPONENT_CC_DEFINES+=SYSTEMSTRING_ISO_8859_SUPPORT
endif

ifeq (used, $(FEATURE_RICH_METADATA))
    COMPONENT_CC_DEFINES+=SYSTEMSTRING_ISO_8859_SUPPORT
endif

ifeq (used, $(FEATURE_METADATA_IMAGE_CACHING))
    COMPONENT_CC_DEFINES+=SYSTEMSTRING_ISO_8859_SUPPORT
endif

ifeq (used, $(FEATURE_MR_DVR_CLIENT))
    COMPONENT_CC_DEFINES+=SYSTEMSTRING_ISO_8859_SUPPORT
endif

ifeq (used, $(FEATURE_MR_DVR_SERVER))
    COMPONENT_CC_DEFINES+=SYSTEMSTRING_ISO_8859_SUPPORT
endif

ifeq (used, $(FEATURE_UPNP_REMOTE_UI_SERVICE))
    COMPONENT_CC_DEFINES+=SYSTEMSTRING_ISO_8859_SUPPORT
endif

ifeq (used, $(FEATURE_VWS_SUPPORT))
    COMPONENT_CC_DEFINES+=SYSTEMSTRING_ISO_8859_SUPPORT
    COMPONENT_CC_DEFINES+=SYSTEMSTRING_GB_2312_1980_SUPPORT
    COMPONENT_CC_DEFINES+=SYSTEMSTRING_ISO_10646_1_SUPPORT
endif

ifeq (used, $(FEATURE_UPNP_MEDIASERVER))
    COMPONENT_CC_DEFINES+=SYSTEMSTRING_ISO_8859_SUPPORT
    COMPONENT_CC_DEFINES+=SYSTEMSTRING_GB_2312_1980_SUPPORT
    COMPONENT_CC_DEFINES+=SYSTEMSTRING_ISO_10646_1_SUPPORT
endif

ifeq (used, $(FEATURE_UPNP_MEDIARENDERER))
    COMPONENT_CC_DEFINES+=SYSTEMSTRING_ISO_8859_SUPPORT
endif

ifeq ($(CMCF_INC_STDINT), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf_std_int)
endif

ifeq ($(CMCF_INC_STDBOOL), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf_std_bool)
endif

ifneq (cdi, $(DRIVERS_API))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_platform_header)
endif

ifeq ($(CMCF_INC_SYSTEMUTIL_DLIST), used)
COMPONENT_CC_DEFINES+=CMCF_SYSTEMUITIL_DLIST_USE_MUTEX
endif

ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_WIN_STBS_02)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/FusionOSExt/inc
endif


ifeq (used, $(FEATURE_MEDIA_GATEWAY))
    COMPONENT_CC_DEFINES+=ENABLE_MEDIA_GATEWAY
endif

ifeq (used, $(FEATURE_MEDIA_GATEWAY_CLIENT))
    COMPONENT_CC_DEFINES+=ENABLE_MEDIA_GATEWAY_CLIENT
endif
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_cunit)

###############
# ANDROID FEATURE SUPPORT #
###############
ifeq ($(FEATURE_ANDROID_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_ANDROID_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_ipc_fw)/android_shm
endif

ifneq ($(filter $(EVOLUTION_PROCESS_TYPE),QT_PROCESS CMAF_PROCESS),)
COMPONENT_CPP_OPTIONS_ADD += -fPIC
COMPONENT_CC_OPTIONS_ADD += -fPIC
endif

ifeq ($(FEATURE_VOICE_RECOGNITION), used)
COMPONENT_CC_DEFINES+=ENABLE_VOICE_RECOGNITION
endif

ifeq ($(FEATURE_VOICE_COMMAND), used)
COMPONENT_CC_DEFINES+=ENABLE_VOICE_COMMAND
endif

#######################################
#ENABLE or DISABLE BDL TIME PROBE LOGS#
#######################################
ifeq ($(strip $(ENABLE_BDL_PROBE_LOGS)),on)
COMPONENT_CC_DEFINES+=ENABLE_DIAG_BDL_PROBE
endif

ifeq ($(FEATURE_CLOUD_SYNC), used)
COMPONENT_CC_DEFINES+=ENABLE_CLOUD_SYNC
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


