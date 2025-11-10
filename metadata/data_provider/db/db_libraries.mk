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
#  Description  :  Script to compile smp component C sources
#                  and libraries into an executable.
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
#  COMPONENT_NAME                       Name of the component process
#  COMPONENT_INCLUDE_PATHS              Include path for header files used by
#                                       this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#  COMPONENT_SOURCE_LIBRARIES           Libraries to be linked in when building
#                                       this component
#  COMPONENTS_DIR                       Component root directory
#  CORE_CONFIGURATION_DEFINES           Compiler defines configured specific to
#                                       a project
#  SOURCE_LOCATION                      Source root directory
#  SOURCE_OFFSET                        Offset from the source location
#  BUILD_TYPE                           Type of build
#  DOWNLOAD_TYPE_FOR_NAME               Download type (Background or Foreground)
#  DRIVER_INTERFACE_FOR_NAME            Driver interface name
#  COMPONENT_LIBRARY_NAME               Library name which is overwriting the
#                                       component name
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  NDS_PROJECT                          Project name
#  NDS_STB                              Set top box identifier
#  NDS_ROOT                             Root of cygwin drive
#  DOWNLOAD_TYPE                        Defines the download type for this box
#  DRIVER_INTERFACE                     Interface for the driver
#  CORE_TYPE                            Core type - 'D' for debug,
#                                       'P' for production/release
#  NDS_BUILD_TYPE                       Type of build
#
##############################################################################
#This is to get the directory path listing for the different components

#**********************************************************
#Here 2 categories of feature set which includes all the
#feature compile switches used in Core.
#This is added for Continuous Integration wherein every-day
#compilation will be done for all these feature switches.
#**********************************************************

#########################
# EMD SUB MODULES  #
#########################
COMPONENTS_DIR:= $(NDS_ROOT)/components
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_data_provider)/data_provider_libraries.mk

LIBRARIES_MAKEDIR_event := $(LIBRARIES_MAKEDIR_data_provider)/db/event
LIBRARIES_OUTDIR_event := $(LIBRARIES_MAKEDIR_data_provider)/db/event

LIBRARIES_MAKEDIR_service := $(LIBRARIES_MAKEDIR_data_provider)/db/service
LIBRARIES_OUTDIR_service := $(LIBRARIES_MAKEDIR_data_provider)/db/service

ifeq ($(FEATURE_RCE_SUPPORT),used)
    LIBRARIES_MAKEDIR_bookmark := $(LIBRARIES_MAKEDIR_data_provider)/db/bookmark
    LIBRARIES_OUTDIR_bookmark := $(LIBRARIES_MAKEDIR_data_provider)/db/bookmark
endif

ifeq ($(FEATURE_IP_CMDC_SI_CLIENT),used)
    LIBRARIES_MAKEDIR_cal := $(LIBRARIES_MAKEDIR_data_provider)/db/cal
    LIBRARIES_OUTDIR_cal := $(LIBRARIES_MAKEDIR_data_provider)/db/cal
else
    ifeq (used, $(strip $(FEATURE_REF_API_SUPPORT)))
        LIBRARIES_MAKEDIR_ral := $(LIBRARIES_MAKEDIR_data_provider)/db/ral
        LIBRARIES_OUTDIR_ral := $(LIBRARIES_MAKEDIR_data_provider)/db/ral
    endif
endif

LIBRARIES_MAKEDIR_od := $(LIBRARIES_MAKEDIR_data_provider)/db/od
LIBRARIES_OUTDIR_od := $(LIBRARIES_MAKEDIR_data_provider)/db/od

LIBRARIES_MAKEDIR_cmdc_plugin := $(LIBRARIES_MAKEDIR_data_provider)/db/od/plugins/cmdc
LIBRARIES_OUTDIR_cmdc_plugin := $(LIBRARIES_MAKEDIR_data_provider)/db/od/plugins/cmdc

ifeq (used, $(strip $(FEATURE_NPVR_SUPPORT)))
LIBRARIES_MAKEDIR_pps_plugin := $(LIBRARIES_MAKEDIR_data_provider)/db/od/plugins/pps
LIBRARIES_OUTDIR_pps_plugin := $(LIBRARIES_MAKEDIR_data_provider)/db/od/plugins/pps
endif

ifeq (used, $(strip $(FEATURE_GSA_PURCHASE_HISTORY)))
LIBRARIES_MAKEDIR_hep_plugin := $(LIBRARIES_MAKEDIR_data_provider)/db/od/plugins/hep
LIBRARIES_OUTDIR_hep_plugin := $(LIBRARIES_MAKEDIR_data_provider)/db/od/plugins/hep
endif

ifeq (used, $(strip $(FEATURE_PPVR_SUPPORT)))
LIBRARIES_MAKEDIR_ppvr_plugin := $(LIBRARIES_MAKEDIR_data_provider)/db/od/plugins/ppvr
LIBRARIES_OUTDIR_ppvr_plugin := $(LIBRARIES_MAKEDIR_data_provider)/db/od/plugins/ppvr

LIBRARIES_MAKEDIR_pvr := $(LIBRARIES_MAKEDIR_data_provider)/db/pvr
LIBRARIES_OUTDIR_pvr := $(LIBRARIES_MAKEDIR_data_provider)/db/pvr
endif

ifeq ($(FEATURE_IBSI_SUPPORT),used)
ifeq ($(FEATURE_REF_API_SUPPORT),used)
LIBRARIES_MAKEDIR_ibsi := $(LIBRARIES_MAKEDIR_data_provider)/db/ibsi
LIBRARIES_OUTDIR_ibsi := $(LIBRARIES_MAKEDIR_data_provider)/db/ibsi
endif
endif

#*********************************************************
# Include paths for this component
# jmb - should not need to list its own include can this be made generic?
#*********************************************************
#COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ams)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_FOS)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmdc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ppsc)

ifeq (used, $(strip $(FEATURE_NPVR_SUPPORT)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/od/plugins/pps/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/od/plugins/pps/src/inc
endif

ifeq (used, $(strip $(FEATURE_GSA_PURCHASE_HISTORY)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/od/plugins/hep/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/od/plugins/hep/src/inc
endif

ifeq (used, $(strip $(FEATURE_SHIM_2_0)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_HDI_CDI_SHIM_2_0)
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi2cdi_shim)
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/storage/include

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_navigator)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_parambag)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_girgitmanager)

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_gsa)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_network_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/interactiveheaders
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_verifier)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhsi)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmdc)
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_psclite)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_storage_util)/src/nvram/code/nvmapper/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_lps)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_pcdb)

ifeq (used, $(strip $(CMCF_INC_STDINT)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf_std_int)
endif

ifeq (used, $(strip $(CMCF_INC_STDBOOL)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf_std_bool)
endif

ifneq (cdi, $(DRIVERS_API))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_platform_header)
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/cdb/code
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_data_provider)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/event/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/service/inc
ifeq (used, $(strip $(FEATURE_RCE_SUPPORT)))
    COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/bookmark/inc
endif
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/cal/inc
ifeq (used, $(strip $(FEATURE_REF_API_SUPPORT)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/ral/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/ral/ref_client_api/inc
endif
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/od/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/od/plugins/cmdc/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/od/plugins/ppvr/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/od/plugins/cmdc/src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/pvr/inc
ifeq (used, $(strip $(FEATURE_IBSI_SUPPORT)))
ifeq (used, $(strip $(FEATURE_REF_API_SUPPORT)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/ibsi/inc
endif
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/native/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/native/rmd/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/native/service/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/native/event/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/native/pvr/inc

ifneq (,$(strip $(FEATURE_CORE_SQLITE_VERSION)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/sqlite/$(FEATURE_CORE_SQLITE_VERSION)/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/sqlite/$(FEATURE_CORE_SQLITE_VERSION)/port
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/sqlite/inc
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc_http_wrapper)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss)

#*********************************************************
# Component library name including GID, Core API, type and
#  customer ID
#*********************************************************
# Define the custom names for Core libraries here, otherwise
# leave undefined and library.mk will use COMPONENT_NAME.
# The core component will be named CRxxxxxx, where xxxxxx breaks down as follows:
#  - 2 digits for the API version ("40" for API 4.0)
#  - 1 letter for the loader type; foreground or background ("F" or "B")
#  - 1-2 digits for the HDI version ("40" for HDI 4.0)
#  - 1 letter for the core type (e.g. "C")
#  - 1 letter for the build target; product, debug, rs232 debug
#      or flash debug ("P", "D", "R" or "S")
#

# This defines the library name

ifeq ($(strip $(BUILD_TYPE)),debug_selected)
  BUILD_TYPE:=ds
else
ifeq ($(strip $(BUILD_TYPE)),ds)
  BUILD_TYPE:=ds
else
ifeq ($(strip $(NDS_BUILD_TYPE)),debug)
  BUILD_TYPE:=d
else
  BUILD_TYPE:=p
endif
endif
endif


DOWNLOAD_TYPE_FOR_NAME:=
ifeq ($(strip $(DOWNLOAD_TYPE)),foreground)
DOWNLOAD_TYPE_FOR_NAME:=f
else
DOWNLOAD_TYPE_FOR_NAME:=b
endif

DRIVER_INTERFACE_FOR_NAME:=
ifeq ($(strip $(DRIVER_INTERFACE)),HDI_40)
DRIVER_INTERFACE_FOR_NAME:=40
else
DRIVER_INTERFACE_FOR_NAME:=
endif

#COMPONENT_LIBRARY_NAME:=cr40$(DOWNLOAD_TYPE_FOR_NAME)$(DRIVER_INTERFACE_FOR_NAME)$(CORE_TYPE)$(BUILD_TYPE)
#$(warning COMPONENT_LIBRARY_NAME=$(COMPONENT_LIBRARY_NAME))

COMPONENT_TREAT_C_EXTENSION_AS_c:=YES

#*********************************************************
# Compiler defines for this component
# see defines.mk for project specific component defines
#*********************************************************
# These are added to project specific defines in $(NDS_PROJECT)/defines.mk




###############
# COMMON DEFINES #
###############
COMPONENT_CC_DEFINES:=NDS_CORE_BUILD
COMPONENT_CC_DEFINES+=MHCORE_BUILD_TYPE="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=MHCORE_BUILD_TARGET="\"$(NDS_PLATFORM)\""
COMPONENT_CC_DEFINES+=API=40
COMPONENT_CC_DEFINES+=HDI=40
COMPONENT_CC_DEFINES+=CORE=40

COMPONENT_CC_DEFINES+=CMM_USED
COMPONENT_CC_DEFINES+=UCOS_OPT_USE_PTHREAD_SPECIFIC

ifeq (used, $(strip $(FEATURE_DRM_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_DRMSAC_SUPPORT
ifeq (used, $(strip $(FEATURE_SECURE_HOME_NETWORK_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_SECURE_HOME_NETWORK_SUPPORT
endif
endif

ifeq (used, $(strip $(FEATURE_DRM_ABR_LINEARTV)))
COMPONENT_CC_DEFINES+=ENABLE_DRM_ABR_LINEARTV
endif


# This is required for all core header file inclusion
COMPONENT_CC_DEFINES+=ENABLE_EMD_SUPPORT

ifeq (used, $(strip $(FEATURE_PPVR_SUPPORT)))
COMPONENT_CC_DEFINES+=FEATURE_PPVR_SUPPORT
ifeq (used, $(strip $(FEATURE_SERIES_LINK)))
COMPONENT_CC_DEFINES+=SERIES_LINK
COMPONENT_CC_DEFINES+=PPVR_SERIES_SUPPORTED
endif
ifeq (used, $(strip $(FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM)))
COMPONENT_CC_DEFINES+=FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM
ifeq ($(FEATURE_HTTP_SERVER),used)
COMPONENT_CC_DEFINES+=ENABLE_DP_FILE_SERVER
endif
endif
endif

ifeq (used, $(strip $(FEATURE_NPVR_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_NPVR_SUPPORT
COMPONENT_CC_DEFINES+=ENABLE_CDVR_CACHE_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_GSA_PURCHASE_HISTORY)))
COMPONENT_CC_DEFINES+=FEATURE_GSA_PURCHASE_HISTORY
endif

ifeq (used, $(strip $(FEATURE_PRODUCT_NAME_FOR_PURCHASEHISTORY)))
COMPONENT_CC_DEFINES+=FEATURE_PRODUCT_NAME_FOR_PURCHASEHISTORY
endif

ifeq (used, $(strip $(FEATURE_RICH_METADATA)))
COMPONENT_CC_DEFINES+=FEATURE_RICH_METADATA
endif

ifeq (used, $(strip $(FEATURE_MR_DVR_CLIENT)))
COMPONENT_CC_DEFINES+= FEATURE_DATA_RETRIEVER
endif

ifeq (used, $(strip $(FEATURE_HEP_BILL_ON_VIEW)))
COMPONENT_CC_DEFINES+=FEATURE_DATA_RETRIEVER
endif

ifeq (used, $(strip $(FEATURE_RICH_METADATA_STORAGE_IN_DISK)))
COMPONENT_CC_DEFINES+= FEATURE_DATA_RETRIEVER
endif

ifeq (used, $(strip $(FEATURE_DRM_ABR_VOD)))
COMPONENT_CC_DEFINES+= FEATURE_DATA_RETRIEVER
endif

ifeq (used, $(strip $(FEATURE_MS_SMOOTH_STREAMING)))
COMPONENT_CC_DEFINES+= FEATURE_DATA_RETRIEVER
endif

ifeq (used, $(strip $(FEATURE_IP_CMDC_CLIENT)))
COMPONENT_CC_DEFINES+=ENABLE_CMDC_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_IP_CMDC_SI_CLIENT)))
    COMPONENT_CC_DEFINES+=ENABLE_CMDC_SUPPORT
    COMPONENT_CC_DEFINES+=IP_CMDC_SI_CLIENT
else
    ifeq (used, $(strip $(FEATURE_REF_API_SUPPORT)))
        COMPONENT_CC_DEFINES+=IP_REF_SI_CLIENT
    endif
endif

ifeq (used, $(strip $(FEATURE_IP_CMDC_EIT_CLIENT)))
COMPONENT_CC_DEFINES+=IP_CMDC_EIT_CLIENT
endif

ifeq (used, $(strip $(FEATURE_IP_SNTP)))
COMPONENT_CC_DEFINES+=SNTPC_USED
endif

ifeq (used, $(strip $(FEATURE_SYNC_AND_GO)))
COMPONENT_CC_DEFINES+= ENABLE_SYNC_AND_GO
ifeq (used, $(strip $(FEATURE_SERIES_TRANSCODE_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_SERIES_TRANSCODE_SUPPORT
endif
endif

#In case of astro and skynz, where boxes with only xtvfs partition are available, PPVR DBs will be stored in xtvfs partition only.
#DCTAP directly access the PPVR DBs to populate planner. Since data from xtvfs partition cannot be accessed directly,
#RAM copies of PPVR DBs will be created so that DCTAP can directly access it.
#So ENABLE_PPVR_DB_COPY_IN_RAM will be defined only if IVP is enabled with no EXT2 support.

ifeq (used, $(strip $(FEATURE_INFINITE_UX_SUPPORT)))
ifeq (,$(filter used,$(FEATURE_EXT2_SUPPORT) $(FEATURE_EXTx_FILESYSTEM_SUPPORT)))
COMPONENT_CC_DEFINES+= ENABLE_PPVR_DB_COPY_IN_RAM
COMPONENT_CC_DEFINES+= ENABLE_POSTER_STORAGE_IN_XTVFS
endif
endif

ifeq (used, $(strip $(FEATURE_OPTIMIZED_SERVICE_LIST)))
COMPONENT_CC_DEFINES+=FEATURE_OPTIMIZED_SERVICE_LIST
endif

ifeq (used, $(strip $(FEATURE_HYBRID_SERVICE_LIST)))
COMPONENT_CC_DEFINES+=FEATURE_HYBRID_SERVICE_LIST
endif

ifeq (used, $(strip $(FEATURE_MULTI_PROC_SYSTEM)))
COMPONENT_CC_DEFINES+=ENABLE_MULTI_PROCESS_FRAMEWORK
endif

ifeq (used, $(strip $(FEATURE_NOTIFICATION_SERVICES_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_NOTIFICATION_SERVICES_SUPPORT
endif

ifeq (used, $(strip $(STREAMER_COMPONENTS)))
COMPONENT_CC_DEFINES+=LINT_ERRORS_ONLY=
COMPONENT_CC_DEFINES+=LINT_RESTORE=
endif

ifeq (used, $(strip $(FEATURE_HTTP_SERVER)))
COMPONENT_CC_DEFINES+=LINT_ERRORS_ONLY=
COMPONENT_CC_DEFINES+=LINT_RESTORE=
endif

ifeq ($(FEATURE_IBSI_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_IBSI_SUPPORT
endif

ifeq ($(FEATURE_ENC),used)
COMPONENT_CC_DEFINES+=ENABLE_FEATURE_ENC
endif

ifeq ($(SAFEC_LIB_SUPPORT), used)
COMPONENT_CC_DEFINES+= ENABLE_SAFEC_LIB_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ciscosafec/include
endif

ifeq ($(DRIVERS_API),cdi)
COMPONENT_CC_DEFINES+=CDI
endif

ifeq ($(FEATURE_OPEN_APP_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_OPEN_APP_SUPPORT
endif

ifeq ($(FEATURE_REF_API_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_REF_API_SUPPORT
ifeq ($(FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT), used)
COMPONENT_CC_DEFINES+= FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
endif
endif

############################
# PROJECT SPECIFIC DEFINES #
############################
COMPONENT_CC_DEFINES+=$(CORE_CONFIGURATION_DEFINES)

ifneq (unused, $(strip $(FEATURE_HTTP_SERVER)))
COMPONENT_CC_DEFINES+=ENABLE_SERVICE_DB_MANAGER
endif

ifeq (used, $(strip $(FEATURE_VOD_CATALOGUE_ID_FROM_UPM_SUPPORT)))
COMPONENT_CC_DEFINES+=FEATURE_VOD_CATALOGUE_ID_FROM_UPM_SUPPORT
endif

###############
# PASSIVE STANDBY #
###############
ifeq (used, $(strip $(FEATURE_PASSIVE_STANDBY)))
COMPONENT_CC_DEFINES+=PASSIVE_STANDBY_SUPPORT
endif

###############
# POWER MANAGER #
###############
ifeq (shutdown, $(strip $(FEATURE_POWER_MANAGER)))
COMPONENT_CC_DEFINES+=POWER_MGR_SUPPORT
endif


#########################
# EIT FAST LOAD SUPPORT #
#########################
ifeq (used, $(strip $(FEATURE_EIT_FAST_LOAD)))
COMPONENT_CC_DEFINES+=EITSC_FAST_LOAD=EIT_DAYS_PER_CYCLE
endif

########################################
# EITSC OPEN FILTER MONITORING SUPPORT #
########################################
ifeq (used, $(strip $(FEATURE_EITSC_OPEN_FILTER_MONITORING)))
COMPONENT_CC_DEFINES+=EITSC_OPEN_FILTER_MONITORING
COMPONENT_CC_DEFINES+=SDT_OPEN_FILTER_MONITORING
endif

###############################
# EXTENDED EVENT INFO FEATURE #
###############################
ifeq (used, $(strip $(FEATURE_EXT_EVENT_INFO)))
COMPONENT_CC_DEFINES+=DVB_EXTENDED_INFO_SUPPORT
ifeq (used, $(strip $(FEATURE_ITEM_DESC_INFO)))
COMPONENT_CC_DEFINES+=DVB_ITEM_DESC_SUPPORT
endif
endif

################################
# CMDC PROGRAM ID INFO FEATURE #
################################
ifeq ($(FEATURE_PROGRAM_ID_LINKED_TO_DVBEVENT),used)
COMPONENT_CC_DEFINES+=PROGRAM_ID_LINKED_TO_DVBEVENT
endif

#########################
# AZ SEARCH FEATURE #
#########################
ifeq (used, $(strip $(FEATURE_AZ_SEARCH)))
COMPONENT_CC_DEFINES+=AZ_MODULE
COMPONENT_CC_DEFINES+=AZ_MULTIPLE_BUFFER
endif


#########################
# CDB FEATURE #
#########################
COMPONENT_CC_DEFINES+=CDB_USED
COMPONENT_CC_DEFINES+=STORE_EITSC_ONLY_IN_CDB

#########################
# SERIES LINK SUPPORT #
#########################
ifeq (used, $(strip $(FEATURE_SERIES_LINK)))
COMPONENT_CC_DEFINES+=SERIES_LINK
endif

#############################
# TELETEXT MAGAZINE SUPPORT #
#############################
ifeq (used, $(strip $(FEATURE_TELETEXT_MAGAZINE_DECODER)))
SUBTTILE_SUPPORT:=used
COMPONENT_CC_DEFINES+=ENABLE_SUBT_SUPPORT
COMPONENT_CC_DEFINES+=ENABLE_STB_TTXT_SUPPORT
COMPONENT_CC_DEFINES+=MH_CORE_4_0_TTXT
COMPONENT_CC_DEFINES+=TTXT_DEFAULT_MAX_PAGES_TO_CACHE=1000
COMPONENT_CC_DEFINES+=SYSTEMUTIL_RBTREE_NO_CHECK_USER_PARAM
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
endif

################################
# THIRD PARTY SERVICES SUPPORT #
################################
ifeq (used, $(strip $(FEATURE_THIRD_PARTY_SERVICES)))
COMPONENT_CC_DEFINES+=THIRD_PARTY_SERVICES
endif

#########################
# XPUSH SUPPORT #
#########################
ifeq (used, $(strip $(FEATURE_XPUSH)))
COMPONENT_CC_DEFINES+=XPUSH_USED
endif

#########################
# EPG INFO BITS SUPPORT #
#########################
ifeq (used, $(strip $(FEATURE_EPG_INFO_BITS)))
COMPONENT_CC_DEFINES+=EPG_INFO_BITS
endif

#########################
# EITPF OTEHRS  SUPPORT #
#########################
ifeq (used, $(strip $(FEATURE_EITPF_OTHERS)))
COMPONENT_CC_DEFINES+=ENABLE_EITPF_OTHERS_SUPPORT
ifeq (used, $(strip $(FEATURE_EITPFO_OPEN_FILTER_MONITORING)))
COMPONENT_CC_DEFINES+=EITPFO_OPEN_FILTER_MONITORING
endif
endif

#########################
# DVRLITE   SUPPORT     #
#########################
ifeq (used, $(strip $(FEATURE_USB_XTVLITE)))
COMPONENT_CC_DEFINES+=ENABLE_USB_XTVLITE_SUPPORT
endif

#################################
# Extended harddisk SUPPORT     #
#################################
ifeq (used, $(strip $(FEATURE_HDD_EXTENDER_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_HDD_EXTENDER_SUPPORT
endif

###############################
# CMCF SYSTEM ITC SUPPORT  #
###############################
ifeq (used, $(strip $(CMCF_INC_SYSTEM_ITC)))
COMPONENT_CC_DEFINES+=ENABLE_CMCF_SYSTEM_ITC_SUPPORT
endif

###############################
# CMCF SYSTEM STRING SUPPORT  #
###############################
ifeq (used, $(strip $(CMCF_INC_SYSTEM_STRING)))
COMPONENT_CC_DEFINES+=ENABLE_CMCF_SYSTEM_STRING_SUPPORT
endif

###############################
# CMCF SYSTEM ALARM SUPPORT  #
###############################
ifeq (used, $(strip $(CMCF_INC_SYSTEM_ALARM)))
COMPONENT_CC_DEFINES+=ENABLE_CMCF_SYSTEM_ALARM_SUPPORT
endif

###############################
# CMCF SYSTEM LOCATOR SUPPORT #
###############################
ifeq (used, $(strip $(CMCF_INC_SYSTEM_LOCATOR)))
COMPONENT_CC_DEFINES+=ENABLE_CMCF_SYSTEM_LOCATOR_SUPPORT
endif

####################################
# CMCF mutex initialisation support#
####################################
#CQ 1151724  : The below flag is used to initialise all the mutexs used within CMC-F on bootup itself
#so that the mutexs would be ready when the components are tried to initialise.
#We enable this only if SYSTEMUTIL_MUTEX is used because it is minimum requirement to use any CMC-F
#component. It is recommended this flag is not used for anything else.
ifeq (used, $(strip $(CMCF_INC_SYSTEMUTIL_MUTEX)))
COMPONENT_CC_DEFINES+=ENABLE_CMCF_MUTEX_INITIALIZATION
endif

####################################
# META DATA SUPPORT #
####################################
# With features like REPG, there is need for fetching the SI for Broadcast services over IP.
# Any Feature which needs SI over IP can be enabled using the Vertical FD.
ifeq (used, $(strip $(FEATURE_BROADCAST_DATA_OVER_IP)))
COMPONENT_CC_DEFINES+=DP_CONFIG_BROADCAST_DATA_OVER_IP
else
ifeq (used, $(strip $(FEATURE_VWS_SUPPORT)))
ifeq (used, $(strip $(FEATURE_IP_CMDC_SI_CLIENT)))
COMPONENT_CC_DEFINES+= DP_CONFIG_BROADCAST_DATA_OVER_IP
endif
endif
endif

####################################
# OTHER SUPPORT #
####################################
ifeq (used, $(strip $(FEATURE_EPGE_NVRAM_TLV_FORMAT)))
COMPONENT_CC_DEFINES+= FEATURE_EPGE_NVRAM_TLV_FORMAT
endif

ifeq (used, $(strip $(FEATURE_ENABLE_CONTENT_LIST_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_CONTENT_LIST_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_ENABLE_EVENT_PROPERTY_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_EVENT_PROPERTY_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_RCE_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_RCE_SUPPORT
endif
##################
# DEBUG Options  #
##################
ifeq (debug, $(NDS_BUILD_TYPE))
#COMPONENT_CC_DEFINES+=DEBUG
COMPONENT_CC_DEFINES+=ENABLE_CORE_DBG
COMPONENT_CC_DEFINES+=DEBUG_STRINGS_TO_RS232
#COMPONENT_CC_DEFINES+=ENABLE_NFS_MOUNT_DBG
#COMPONENT_CC_DEFINES+=PRINTF_SUPPORTED
#COMPONENT_CC_DEFINES+=CC_DEBUG
#COMPONENT_CC_DEFINES+=STB_MINIMAL_RAM_USAGE
#COMPONENT_CC_DEFINES+=CHAN_CHANGE_ANALYSIS
#COMPONENT_CC_DEFINES+=ENABLE_EVENT_PROFILING
#COMPONENT_CC_DEFINES+=ENABLE_CACHE_NVRAM_DEBUG
#COMPONENT_CC_DEFINES+=ENABLE_AUTOMATIC_KEY_POSTING
#COMPONENT_CC_DEFINES+=OFS_INFO_DEBUG_STRINGS
#COMPONENT_CC_DEFINES+=DSM_INFO_DEBUG_STRINGS
#COMPONENT_CC_DEFINES+=FEATURE_MULTI_DIGITAL_AUDIO_PORTS

ifeq ($(BUILD_TYPE),ds)
## in debug_selected mode the debugs should be enable through debug_defines.mk
##include $(NDS_ROOT)/debug_defines.mk

DEBUG_FILE:=$(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)/my_debug_defines.mk
DEBUG_FILE_EXISTS:= $(shell if [ -f $(DEBUG_FILE) ]; then echo exists; fi;)
ifeq ($(DEBUG_FILE_EXISTS),exists)
-include $(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)/my_debug_defines.mk
else
-include $(NDS_ROOT)/debug_defines.mk
endif

else
## in debug mode we enable only the important debugs as below
DEBUG_LOG_XCONN_LEVEL1:=used
endif

else
COMPONENT_CC_DEFINES+=PRODUCT
endif
