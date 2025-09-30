#############################################################################
#  Copyright (c) 2013  : Cisco Systems, Inc.
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in Cisco Systems, Inc. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile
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
#  Name                                Description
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
# Fusion Source
COMPONENT_NAME:=vws_platform_test

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk

COMPONENTS_DIR:=$(NDS_ROOT)/components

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

COMPONENT_SOURCE_LIBRARIES :=

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=

ifeq (debug, $(UT_BUILD_TYPE))
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DIAG_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_ENABLE_ASSERT
COMPONENT_CC_DEFINES+=DEBUG_STRINGS_TO_RS232
COMPONENT_CC_DEFINES+=DEBUG
COMPONENT_CC_DEFINES+=SYSTEMUTIL_MUTEX_DEBUG
COMPONENT_CC_DEFINES+=PRINTF_SUPPORTED
else
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=0
endif

COMPONENT_INCLUDE_PATHS:=

ifeq (used, $(strip $(FEATURE_RCE_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_RCE_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_SYNC_AND_GO)))
COMPONENT_CC_DEFINES+=ENABLE_SYNC_AND_GO
ifeq (used, $(strip $(FEATURE_SERIES_TRANSCODE_SUPPORT)))
COMPONENT_CC_DEFINES+=FEATURE_SERIES_TRANSCODE_SUPPORT
endif
endif

ifeq ($(FEATURE_MEDIA_GATEWAY),used)
COMPONENT_CC_DEFINES+= ENABLE_MEDIA_GATEWAY
endif

ifeq (used, $(strip $(FEATURE_CMAF)))
COMPONENT_CC_DEFINES+=FEATURE_CMAF
endif

ifeq (used, $(strip $(FEATURE_APPSTORE)))
COMPONENT_CC_DEFINES+=FEATURE_APPSTORE
endif

ifeq ($(FEATURE_PRE_INTEGRATED_OTT_APPS), used)
COMPONENT_CC_DEFINES += FEATURE_PRE_INTEGRATED_OTT_APPS
endif

ifeq ($(BLINK), on)
COMPONENT_CC_DEFINES+= FEATURE_BLINK_BROWSER
endif

ifeq (used, $(strip $(FEATURE_LEGACY_VSOAPI_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_LEGACY_VSOAPI_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_VWS_NOTIFICATION_SERVER_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_NOTIFICATION_SERVER_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_REF_API_SUPPORT)))
COMPONENT_CC_DEFINES+= ENABLE_REF_API_SUPPORT
COMPONENT_CC_DEFINES+=EVO_STACK
ifeq (used, $(strip $(FEATURE_PRIVATE_REF_API)))
COMPONENT_CC_DEFINES+= FEATURE_PRIVATE_REF_API
endif
endif

COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DIAG_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_ENABLE_ASSERT
COMPONENT_CC_DEFINES+=DEBUG_STRINGS_TO_RS232
COMPONENT_CC_DEFINES+=DEBUG
COMPONENT_CC_DEFINES+=SYSTEMUTIL_MUTEX_DEBUG
COMPONENT_CC_DEFINES+=PRINTF_SUPPORTED

ifeq (used, $(strip $(FEATURE_EPGE_NVRAM_TLV_FORMAT)))
COMPONENT_CC_DEFINES+=FEATURE_EPGE_NVRAM_TLV_FORMAT
endif

ifeq ($(strip $(FEATURE_BMAIL)), used)
COMPONENT_CC_DEFINES+=FEATURE_BMAIL
endif

ifeq ($(strip $(FEATURE_BLUETOOTH)), used)
COMPONENT_CC_DEFINES+=FEATURE_BLUETOOTH
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/btmanager/inc

endif

ifeq (used, $(strip $(FEATURE_IP_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_IP_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_MGW_IPC_TIME_SUPPORT)))
COMPONENT_CC_DEFINES+= ENABLE_MGW_IPC_TIME_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_MGW_IPC_SW_DLD_SERVER_SUPPORT)))
COMPONENT_CC_DEFINES+= ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_MEDIA_GATEWAY)))
COMPONENT_CC_DEFINES+= FEATURE_MEDIA_GATEWAY
ifeq (used, $(strip $(FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhsi)
endif
endif

ifeq (used, $(strip $(FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_EMD_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_EMD_SUPPORT
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_sdbm)
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi4/INC
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/cmcf_evolution/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/SSM_UPNP/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/MH_VWS/src/platform/vwsd/src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/MH_VWS/src/platform/vwsd/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/api_4_0/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)/../cdb/code
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)/../servmon/code
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)/../hnsm/server
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
ifeq ($(FEATURE_SHIM_2_0), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_HDI_CDI_SHIM_2_0)
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi2cdi_shim)
endif

ifeq (used, $(strip $(FEATURE_DRM_SUPPORT)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/DRMA/include
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser_pcdb)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)/src/nvram/code/nvmapper/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/storage/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/globalsearch/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/metadata/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_interactiveheaders)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/sqlite/3_7_17/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_psclite)/inc
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_lps)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/PPM/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mock)

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vws)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwsc)/vws/src/core/proxy/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vws_evo)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss_evo)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss)/../common/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss)/../test/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss_evo)/../src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ciscosafec/include

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_service_provider)

ifeq (used, $(strip $(FEATURE_REF_API_SUPPORT)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_service_provider)/../src/ref_api/inc
ifeq (used, $(strip $(FEATURE_PRIVATE_REF_API)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_service_provider)/../private/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhsi)
endif
endif

ifeq (used, $(strip $(FEATURE_UNIFIED_CONFLICT_HANDLING)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_urcm)/export
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vws_evo)/../utils/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_common_utils_threadpool_util)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_common_utils)

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/db/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/packer/json/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/packer/json/src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/db/service/inc

ifeq (used, $(strip $(FEATURE_VWS_NOTIFICATION_SERVER_SUPPORT)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_TMS)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/notification_services/RNC/inc
endif

ifeq (used, $(strip $(FEATURE_NOTIFICATION_SERVICES_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_NOTIFICATION_SERVICES_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_notification_services)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_rnc)
endif

ifeq (used, $(strip $(FEATURE_RCE_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_RCE_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cebh)
endif

#jspa cmaf includes
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)/davinci/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)/services/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ipc_fw)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ipc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_process_config)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/AppManager/code
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/AppManager/code/appmgr_rpc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/system/code
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/MHC_ACM/appstore/include

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)

ifeq (used, $(strip $(FEATURE_EPGE_UPNP_DEVICE_SETTINGS)))
COMPONENT_CC_DEFINES+=FEATURE_EPGE_UPNP_DEVICE_SETTINGS
endif

ifeq (xtv, $(strip $(BOX_TYPE)))
COMPONENT_CC_DEFINES+= EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_WIFI_CLIENT_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_WIFI_USB_CLIENT_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_PLUGGABLE_DEVICE
endif

ifeq (used, $(strip $(FEATURE_WIFI_AP_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_WIFI_AP_SUPPORT
endif

ifeq ($(FEATURE_HMC_NWMGR_SUPPORTED), used)
COMPONENT_CC_DEFINES+= FEATURE_HMC_NWMGR_SUPPORTED
endif
ifeq ($(FEATURE_OPEN_APP_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_OPEN_APP_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/mhc_http_wrapper/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/mhc_http_wrapper/src/http/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_common_utils_http_client)
endif

ifeq (used, $(strip $(FEATURE_AUTO_STANDBY)))
COMPONENT_CC_DEFINES+= FEATURE_AUTO_STANDBY
endif

ifeq (used, $(strip $(FEATURE_DRM_SUPPORT)))
COMPONENT_CC_DEFINES+= ENABLE_DRM_SUPPORT
endif

ifneq ($(FEATURE_VWSD_NOT_SUPPORTED),used)
COMPONENT_CC_DEFINES+= FEATURE_VWSD_SUPPORTED
endif

ifeq ($(FEATURE_MOCA_SUPPORT), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_moca_manager)
COMPONENT_CC_DEFINES += ENABLE_MOCA_SUPPORT
endif

ifeq ($(FEATURE_EPG_ADS),used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/DynamicLite/include
COMPONENT_CC_DEFINES+=FEATURE_EPG_ADS
endif

COMPONENT_CC_DEFINES+=LINT_ERRORS_ONLY=
COMPONENT_CC_DEFINES+=LINT_RESTORE=

ifeq ($(FEATURE_CLOUD_SYNC), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/cloud_sync/inc
endif

ifeq (used, $(strip $(FEATURE_CLOUD_SYNC_SEK_UPDATE)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/cloud_sync/src/service/inc
COMPONENT_CC_DEFINES+=ENABLE_CLOUD_SYNC_SEK_UPDATE
endif

ifeq (used, $(strip $(FEATURE_THUMBNAIL_SCRUBBING)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_thumbnail_handler)
endif

ifeq (used, $(strip $(FEATURE_CLOUD_LOGGER)))
COMPONENT_CC_DEFINES+=ENABLE_CLOUD_LOGGING
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cloudlogger_client)
endif

include src.mk

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

