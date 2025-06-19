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
#  Description  :  Script to compile smp component C sources and libraries into an executable.
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version.
#
##############################################################################
#
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME           		     Name of the component process
#  COMPONENT_INCLUDE_PATHS             Include path for header files used by this component
#  COMPONENT_CC_DEFINES                  Compiler defines for this component this component
#  COMPONENTS_DIR                       	     Component root directory
#  NDS_BUILD_TYPE_TMP_INITAL            Initial of build type
#  NDS_BUILD_TYPE_TMP                        Type of build
#  COMPONENT_LIBRARY_NAME               Library name which is overwriting the component name RCS_ID_STR
#
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 		Description
#  ----                                		 -----------
#  NDS_PROJECT                          	Project name
#  NDS_BUILD_TYPE                       	Type of build
#  PLATFORM_IDENTIFIER                  What chipset is being compiled
#  NDS_ROOT                             	Root of cygwin drive
#
##############################################################################

#This is to get the directory path listing for the different components
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
-include $(NDS_ROOT)/projects/$(CUSTOMER)/defines.mk

COMPONENTS_DIR:=$(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)
SOURCE_OFFSET:=

include src.mk

MY_DEBUG_DEFINE_FILE:=$(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)/my_debug_defines.mk
MY_DEBUG_DEFINE_FILE_EXISTS:= $(shell if [ -f $(MY_DEBUG_DEFINE_FILE) ]; then echo exists; fi;)
ifeq ($(MY_DEBUG_DEFINE_FILE_EXISTS),exists)
include $(MY_DEBUG_DEFINE_FILE)
else
include $(NDS_ROOT)/debug_defines.mk
endif

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME:=storage_util


#**************************************************************************
# If component is build in debug mode then enable default
# debug level for STORAGE UTTIL . This needs to exported while
# compiling STORAGE UTTIL source files in debug mode.
# Default value for this is '1'.
# Debug levels for NAV are
#	0. No severity is required.
#	1. Anything from which the STB cannot recover and Critical Logs.
#	2. All Nvram message.
#	3. Entry level.
#	4. Exit level.
#**************************************************************************
STORAGE_UTIL_DEBUG_LEVEL=1

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES:=

COMPONENT_CC_DEFINES+=API=40

ifeq (debug, $(NDS_BUILD_TYPE))
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=9
COMPONENT_CC_DEFINES+=ENABLE_STORAGE_UTIL_DBG
COMPONENT_CC_DEFINES+=STORAGE_UTIL_DEBUG_LEVEL=$(STORAGE_UTIL_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=ENABLE_CORE_DBG
else
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=0
endif

# generic for storage util
COMPONENT_CC_DEFINES+= MW_CORE
COMPONENT_CC_DEFINES+=$(CUSTOMER)
COMPONENT_CC_DEFINES+=NVRAM_MANAGER_SUPPORTED
COMPONENT_CC_DEFINES+=XTVSER_CONFIG_PROJECT_NCU
# the below lines has to be removed once the all the
#project config are allied to STORAGEUTIL_CONFIGURATION
COMPONENT_CC_DEFINES+=$(ENGINE_CONFIGURATION_DEFINES)
COMPONENT_CC_DEFINES+=$(STORAGEUTIL_CONFIGURATION_DEFINES)

COMPONENT_CC_DEFINES+=PSC_LOCK_SUPPORT=1
COMPONENT_CC_DEFINES+=$(CUSTOMER)
ifeq ($(BOX_TYPE), zapper)
COMPONENT_CC_DEFINES+=FEATURE_BOOKED_PROGRAMS_IN_NVRAM
endif

ifeq ($(NDS_BUILD_TYPE), debug)
COMPONENT_CC_DEFINES+=DEBUG
COMPONENT_CC_DEFINES+=_DEBUG
endif

ifeq ($(XDEBUG), ON)
ifeq ($(BUILD_TYPE), debug)
COMPONENT_CC_DEFINES+= FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT
else
ifeq ($(NDS_BUILD_TYPE), debug)
ifeq ($(BUILD_TYPE), debug_selected)
COMPONENT_CC_DEFINES+= FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT
endif
endif
endif
endif

ifeq ($(SAFEC_LIB_SUPPORT), used)
COMPONENT_CC_DEFINES+= ENABLE_SAFEC_LIB_SUPPORT
endif

# FEATURE_ALL defines started
ifeq ($(FEATURE_ALL), on)

COMPONENT_CC_DEFINES+= FEATURE_BISS
COMPONENT_CC_DEFINES+= FEATURE_GENERIC_QR_CODE_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_CALLER_ID_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_DU_TARGETING
COMPONENT_CC_DEFINES+= FEATURE_EPGE_NVRAM_MAPPER
COMPONENT_CC_DEFINES+= FEATURE_HDSUPPORT
COMPONENT_CC_DEFINES+= FEATURE_IP_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_OPTIMIZED_SERVICE_LIST
COMPONENT_CC_DEFINES+= FEATURE_IP_PDL
COMPONENT_CC_DEFINES+= FEATURE_PSTN_CALLBACK
COMPONENT_CC_DEFINES+= FEATURE_REMOTE_BOOKING
COMPONENT_CC_DEFINES+= FEATURE_ALL_SUBTITLING_SERVICES
COMPONENT_CC_DEFINES+= FEATURE_FFS
COMPONENT_CC_DEFINES+= FEATURE_GIRGIT_1_0
COMPONENT_CC_DEFINES+= FEATURE_GIRGIT_MANAGER
COMPONENT_CC_DEFINES+= FEATURE_PASSIVE_STANDBY
COMPONENT_CC_DEFINES+= FEATURE_PLUGGABLE_DEVICE
COMPONENT_CC_DEFINES+= FEATURE_AUTO_STANDBY
COMPONENT_CC_DEFINES+= FEATURE_SELECT_NETWORK_INTERFACE
COMPONENT_CC_DEFINES+= FEATURE_WIFI_USB_CLIENT_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_GLOBAL_SEARCH
COMPONENT_CC_DEFINES+= FEATURE_UNIFIED_CONTENT_IDENTIFIER
COMPONENT_CC_DEFINES+= FEATURE_EPG_ADS
COMPONENT_CC_DEFINES+= FEATURE_ACCOUNT_BALANCE
COMPONENT_CC_DEFINES+= FEATURE_ENABLE_GROUP_HISTORY
COMPONENT_CC_DEFINES+= FEATURE_ENABLE_SUBSCRIPTION_HISTORY
COMPONENT_CC_DEFINES+= FEATURE_NGBH_SUPPORT
COMPONENT_CC_DEFINES+= ENABLE_ADV_REMIND_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_TIME_BASED_BLOCK
COMPONENT_CC_DEFINES+= FEATURE_AUTO_EDID_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_DYNAMIC_CHANNEL_LISTING_USING_BOUQUET
COMPONENT_CC_DEFINES+= FEATURE_NW_USER_PREF_WITHOUT_REBOOT
else

ifeq (used, $(strip $(FEATURE_AUTO_EDID_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_AUTO_EDID_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_DYNAMIC_CHANNEL_LISTING_USING_BOUQUET)))
COMPONENT_CC_DEFINES+= FEATURE_DYNAMIC_CHANNEL_LISTING_USING_BOUQUET
endif

ifeq (used, $(strip $(FEATURE_GIRGIT_MANAGER)))
COMPONENT_CC_DEFINES+= FEATURE_GIRGIT_MANAGER
endif

ifeq (used, $(strip $(FEATURE_GIRGIT_1_0)))
COMPONENT_CC_DEFINES+= FEATURE_GIRGIT_1_0
endif

ifeq (used, $(strip $(FEATURE_USB_XTVLITE)))
COMPONENT_CC_DEFINES+= FEATURE_USB_XTVLITE
#COMPONENT_CC_DEFINES+= FEATURE_BOOKED_PROGRAMS_IN_NVRAM
endif

ifeq (used, $(strip $(FEATURE_BOOKED_PROGRAMS_IN_NVRAM)))
COMPONENT_CC_DEFINES+= FEATURE_BOOKED_PROGRAMS_IN_NVRAM
endif

ifeq (used, $(strip $(FEATURE_EPGE_NVRAM_TLV_FORMAT)))
COMPONENT_CC_DEFINES+= FEATURE_EPGE_NVRAM_TLV_FORMAT
endif

ifeq (used, $(strip $(FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT)))
COMPONENT_CC_DEFINES+=FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
endif

ifeq (used, $(strip $(EPGE_TLV_NVRAM_MAPPER)))
COMPONENT_CC_DEFINES+= EPGE_TLV_NVRAM_MAPPER
endif

ifeq (USED, $(strip $(EPGE_TLV_NVRAM_MAPPER)))
COMPONENT_CC_DEFINES+= EPGE_TLV_NVRAM_MAPPER
endif

ifeq ($(FILE_SYSTEM), FFS)
COMPONENT_CC_DEFINES+= FEATURE_FFS
endif

ifeq ($(FILE_SYSTEM), JFFS)
COMPONENT_CC_DEFINES+= FEATURE_FFS
endif

ifeq (used, $(strip $(FEATURE_EPGE_LEGACY_JAVA_NVRAM_MAPPER)))
COMPONENT_CC_DEFINES+= FEATURE_EPGE_LEGACY_JAVA_NVRAM_MAPPER
endif

ifeq (used, $(strip $(FEATURE_EPGE_NONJEPG_NVRAM_MAPPER)))
COMPONENT_CC_DEFINES+= FEATURE_EPGE_NONJEPG_NVRAM_MAPPER
endif

ifeq (used, $(strip $(FEATURE_AUTO_STANDBY)))
COMPONENT_CC_DEFINES+= FEATURE_AUTO_STANDBY
endif

ifeq (used, $(strip $(FEATURE_WIFI_USB_CLIENT_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_WIFI_USB_CLIENT_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_PLUGGABLE_DEVICE
endif

ifeq (used, $(strip $(FEATURE_WIFI_CLIENT_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_WIFI_USB_CLIENT_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_PLUGGABLE_DEVICE
endif

ifeq ($(FEATURE_USB_XTVLITE), used)
COMPONENT_CC_DEFINES+= FEATURE_PLUGGABLE_DEVICE
endif

ifeq ($(FEATURE_USB_ETHERNET_DONGLE), used)
COMPONENT_CC_DEFINES+= FEATURE_PLUGGABLE_DEVICE
endif

ifeq ($(FEATURE_JUNGO_USB), used)
COMPONENT_CC_DEFINES+= FEATURE_PLUGGABLE_DEVICE
endif


ifeq (used, $(strip $(FEATURE_SELECT_NETWORK_INTERFACE)))
COMPONENT_CC_DEFINES+= FEATURE_SELECT_NETWORK_INTERFACE
endif

ifeq (used, $(strip $(FEATURE_PASSIVE_STANDBY)))
COMPONENT_CC_DEFINES+= FEATURE_PASSIVE_STANDBY
endif

ifeq (used, $(strip $(FEATURE_HDSUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_HDSUPPORT
endif

ifeq (used, $(strip $(FEATURE_AUTO_FAVOURITES)))
COMPONENT_CC_DEFINES+= FEATURE_AUTO_FAVOURITES
endif

ifeq ($(FEATURE_SKIPPED_SERVICE),used)
COMPONENT_CC_DEFINES+=FEATURE_SKIPPED_SERVICE
endif

ifeq (used, $(strip $(FEATURE_IP_PDL)))
COMPONENT_CC_DEFINES+= FEATURE_IP_PDL
COMPONENT_CC_DEFINES+= FEATURE_IP_PDL_UNRESOLVED
endif

ifeq (used, $(strip $(FEATURE_REMOTE_BOOKING)))
ifeq (used, $(strip $(FEATURE_IP_PDL)))
COMPONENT_CC_DEFINES+= FEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT
endif
endif

ifeq (used, $(strip $(FEATURE_GLOBAL_SEARCH)))
COMPONENT_CC_DEFINES+= FEATURE_GLOBAL_SEARCH
endif

ifeq (used, $(strip $(FEATURE_REMOTE_BOOKING)))
COMPONENT_CC_DEFINES+= FEATURE_REMOTE_BOOKING
endif

ifeq (used, $(strip $(FEATURE_BISS)))
COMPONENT_CC_DEFINES+= FEATURE_BISS
endif

ifeq (used, $(strip $(FEATURE_GENERIC_QR_CODE_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_GENERIC_QR_CODE_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_CALLER_ID_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_CALLER_ID_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_EPGE_CUSTOM_NVRAM_MAPPER)))
COMPONENT_CC_DEFINES+= FEATURE_EPGE_CUSTOM_NVRAM_MAPPER
endif

ifeq (used, $(strip $(FEATURE_PSTN_CALLBACK)))
COMPONENT_CC_DEFINES+= FEATURE_PSTN_CALLBACK
COMPONENT_CC_DEFINES+=RETURN_PATH_SUPPORTED
endif

ifneq (unused, $(strip $(FEATURE_ALL_SUBTITLING_SERVICES)))
COMPONENT_CC_DEFINES+= FEATURE_ALL_SUBTITLING_SERVICES
endif

ifeq (used, $(strip $(FEATURE_DU_TARGETING)))
COMPONENT_CC_DEFINES+= FEATURE_DU_TARGETING
endif

ifeq (used, $(strip $(FEATURE_GIRGIT_MANAGER)))
COMPONENT_CC_DEFINES+= FEATURE_GIRGIT_MANAGER
endif


ifeq (used, $(strip $(FEATURE_GIRGIT_1_0)))
COMPONENT_CC_DEFINES+= FEATURE_GIRGIT_1_0
endif

ifeq (used, $(strip $(FEATURE_IP_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_IP_SUPPORT
COMPONENT_CC_DEFINES+= RETURN_PATH_SUPPORTED
endif

ifeq (used, $(strip $(FEATURE_EPGE_NVRAM_MAPPER)))
COMPONENT_CC_DEFINES+= FEATURE_EPGE_NVRAM_MAPPER
endif


ifeq (used, $(strip $(FEATURE_OPTIMIZED_SERVICE_LIST)))
COMPONENT_CC_DEFINES+= FEATURE_OPTIMIZED_SERVICE_LIST
endif

ifeq (used, $(strip $(FEATURE_TIME_BASED_BLOCK)))
COMPONENT_CC_DEFINES+= FEATURE_TIME_BASED_BLOCK
endif

ifeq (used, $(strip $(FEATURE_GLOBAL_SEARCH)))
COMPONENT_CC_DEFINES+= FEATURE_UNIFIED_CONTENT_IDENTIFIER
else
ifeq (used, $(strip $(FEATURE_RICH_METADATA)))
COMPONENT_CC_DEFINES+= FEATURE_UNIFIED_CONTENT_IDENTIFIER
else
ifeq (used, $(strip $(FEATURE_METADATA_IMAGE_CACHING)))
COMPONENT_CC_DEFINES+= FEATURE_UNIFIED_CONTENT_IDENTIFIER
else
ifeq (IP, $(strip $(FEATURE_CHANNEL_LOGO)))
COMPONENT_CC_DEFINES+= FEATURE_UNIFIED_CONTENT_IDENTIFIER
else
ifeq (BROADCAST, $(strip $(FEATURE_CHANNEL_LOGO)))
COMPONENT_CC_DEFINES+= FEATURE_UNIFIED_CONTENT_IDENTIFIER
else
ifeq (used, $(strip $(FEATURE_WISHLIST)))
COMPONENT_CC_DEFINES+= FEATURE_UNIFIED_CONTENT_IDENTIFIER
endif
endif
endif
endif
endif
endif

ifeq (used, $(strip $(FEATURE_EPG_ADS)))
COMPONENT_CC_DEFINES+= FEATURE_EPG_ADS
endif

ifeq (used, $(strip $(FEATURE_ACCOUNT_BALANCE)))
COMPONENT_CC_DEFINES+= FEATURE_ACCOUNT_BALANCE
endif
ifeq (used, $(strip $(FEATURE_ENABLE_GROUP_HISTORY)))
COMPONENT_CC_DEFINES+= FEATURE_ENABLE_GROUP_HISTORY
COMPONENT_CC_DEFINES+= FEATURE_UNIFIED_CONTENT_IDENTIFIER
endif

ifeq (used, $(strip $(FEATURE_ENABLE_SUBSCRIPTION_HISTORY)))
COMPONENT_CC_DEFINES+= FEATURE_ENABLE_SUBSCRIPTION_HISTORY
COMPONENT_CC_DEFINES+= FEATURE_UNIFIED_CONTENT_IDENTIFIER
endif

ifeq (used, $(strip $(FEATURE_NGBH_SUPPORT)))
COMPONENT_CC_DEFINES+= ENABLE_ADV_REMIND_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_CORE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT)))
COMPONENT_CC_DEFINES+= ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
endif
ifeq (used, $(strip $(FEATURE_MRDVR_SRS_CLIENT)))
COMPONENT_CC_DEFINES+= FEATURE_MRDVR_SRS_CLIENT
endif

ifeq (used, $(strip $(FEATURE_MEDIA_GATEWAY_CLIENT)))
COMPONENT_CC_DEFINES+= FEATURE_MEDIA_GATEWAY_CLIENT
endif

ifeq (used, $(strip $(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)))
COMPONENT_CC_DEFINES+= FEATURE_NW_USER_PREF_WITHOUT_REBOOT
endif

ifeq (used, $(strip $(ENABLE_MULTI_IF_COEXISTENCE_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_MULTI_IF_COEXISTENCE_SUPPORT
endif

endif

#The FEATURE_ALL is used only for the CI.This is not specfic to any project

ifeq ($(FEATURE_ALL), on)
COMPONENT_CC_DEFINES+=FEATURE_ALL
endif

ifeq ($(FEATURE_RF_RCU_SUPPORT), used)
COMPONENT_CC_DEFINES+=FEATURE_RF_RCU_SUPPORT
endif

ifeq ($(FEATURE_HOUSEHOLD_FILTER_ENABLED), used)
COMPONENT_CC_DEFINES+=FEATURE_HOUSEHOLD_FILTER_ENABLED
endif

ifeq ($(FEATURE_UPNP_MEDIARENDERER), used)
COMPONENT_CC_DEFINES+=FEATURE_UPNP_MEDIARENDERER
endif

#********************************************************#
# EVO12 TO TWILITE MIGRATION                             #
#********************************************************#
ifeq ($(FEATURE_EVO12_TO_TWILITE_MIGRATION), used)
COMPONENT_CC_DEFINES+=FEATURE_LNB_TYPE_MIGRATION_UNIVERSAL_TO_SUPERLNB
endif

ifeq ($(ENABLE_LP64_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_LP64_SUPPORT
endif

#********************************************************#
# EVO TO IVP MIGRATION                                   #
#********************************************************#
ifeq ($(ALIGN_WITH_OVP), on)
COMPONENT_CC_DEFINES += ALIGN_WITH_OVP
endif
#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_psclite)/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)/src/nvram/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)/src/nvram/code/tlvmapper
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)/src
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)/src/nvram/code
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)/src/nvram/code/nvmapper/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)/src/nvram/code/nvmapper/jepgnvmapper/legacy
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)/src/flash/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)/src/flash/code
ifeq ($(SAFEC_LIB_SUPPORT), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ciscosafec/include
endif
ifeq ($(NDS_PLATFORM),NDS_INTEL_X86_WIN_STBS_02)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/FusionOSExt/inc
endif
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of Makefile #
###################

