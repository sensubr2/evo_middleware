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
COMPONENT_NAME:=pvr_test

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_data_provider)/data_provider_libraries.mk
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

ifeq (used, $(strip $(FEATURE_RCE_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_RCE_SUPPORT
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

ifeq (used, $(strip $(FEATURE_SYNC_AND_GO)))
COMPONENT_CC_DEFINES+=ENABLE_SYNC_AND_GO
endif

ifeq (used, $(strip $(FEATURE_EMD_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_EMD_SUPPORT
endif
COMPONENT_CC_DEFINES+=DPA_PCCOMPILE_TEST

COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/cmcf_evolution/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/cmdc/inc

ifeq ($(FEATURE_SHIM_2_0), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_HDI_CDI_SHIM_2_0)
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi2cdi_shim)
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/storage/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/globalsearch/include

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser_pcdb)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)/deviceman/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/interactiveheaders
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_psclite)/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)/src/nvram/code/nvmapper/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhsi)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_httpserver)

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_common_utils_threadpool_util)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ciscosafec/include

ifeq ($(FEATURE_DRM_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_DRMSAC_SUPPORT
ifeq ($(FEATURE_SECURE_HOME_NETWORK_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_SECURE_HOME_NETWORK_SUPPORT
endif
endif

ifeq ($(FEATURE_DRM_ABR_LINEARTV),used)
COMPONENT_CC_DEFINES+=ENABLE_DRM_ABR_LINEARTV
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

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/cdb/code
ifneq ($(FEATURE_LEGACY_VSOAPI_SUPPORT), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/db/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/db/event/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/db/service/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/db/od/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/db/od/src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/db/pvr/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/json_parser_util/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/packer/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/packer/native/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/packer/native/service/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/packer/native/event/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/packer/native/search/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/packer/native/pvr/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/packer/json/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/packer/json/src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_service_provider)
else
COMPONENT_CC_DEFINES+=ENABLE_LEGACY_VSOAPI_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/legacy/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/legacy/src/threadpool/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_service_provider)/../legacy/inc
endif

ifeq ($(FEATURE_NPVR_SUPPORT), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/PPSC/inc
endif

ifeq ($(FEATURE_RCE_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_RCE_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/db/bookmark/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cebh)
endif

ifeq ($(FEATURE_VOD_PHASE3), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/packer/native/vod/inc
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss_evo)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vws)/src/platform/evo/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss_evo)/../src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/vws/src/VWSS_EVOLUTION/src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/vws/src/platform/common/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/vws/src/platform/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/vws/inc

ifneq (,$(strip $(FEATURE_CORE_SQLITE_VERSION)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/sqlite/$(FEATURE_CORE_SQLITE_VERSION)/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/sqlite/$(FEATURE_CORE_SQLITE_VERSION)/port
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/sqlite/inc
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_lps)

ifeq (used, $(strip $(FEATURE_NOTIFICATION_SERVICES_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_NOTIFICATION_SERVICES_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_notification_services)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_rnc)
endif

ifneq (,$(strip $(FEATURE_CORE_SQLITE_VERSION)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/sqlite/$(FEATURE_CORE_SQLITE_VERSION)/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/sqlite/$(FEATURE_CORE_SQLITE_VERSION)/port
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/sqlite/inc
endif

ifeq (used, $(strip $(FEATURE_REF_API_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_REF_API_SUPPORT

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/packer/json/src/ref_api/inc
endif

ifeq (used, $(strip $(FEATURE_IBSI_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_IBSI_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/db/ibsi/inc
endif

ifeq (used, $(strip $(FEATURE_INFINITE_UX_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_INFINITE_UX_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/packer/json/src/middleware_api/inc
endif

#for poster download
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_common_utils_http_client)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/MH_VWS/src/core/nwm/inc

include src.mk

ifeq ($(FEATURE_REF_API_SUPPORT),used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/mhc_http_wrapper/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/mhc_http_wrapper/src/http/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/cmcf_evolution/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/db/ral/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/db/ral/ref_client_api/inc
endif

#amitka; for vod poster download.
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/data_provider/db/pvr/src
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/mh_vws/src/core/nwm/inc

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

