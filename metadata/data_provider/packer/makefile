#############################################################################
#  Copyright (c) 2005  : Cisco
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in Cisco Video Technology Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile catalog component C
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
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component library
#  COMPONENT_INCLUDE_PATHS              Include path for headers used by this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#  COMPONENT_CC_DEFINES_DEBUG           Common debug flags for this component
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
#COMPONENTS_DIR := ../../..
COMPONENTS_DIR:= $(NDS_ROOT)/components

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_data_provider)/data_provider_libraries.mk
include src.mk

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME:=packer

#*********************************************************
# Compiler defines for this component
#*********************************************************
#COMPONENT_CC_DEFINES :=

#*********************************************************
# If component is build in debug mode then enable debug
# level for Packer Native Module.
#*********************************************************
ifeq (debug, $(NDS_BUILD_TYPE))
ifndef $(PKN_DEBUG_LEVEL)
PKN_DEBUG_LEVEL:=4
endif
COMPONENT_CC_DEFINES+=PKN_DEBUG_LEVEL=$(PKN_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(PKN_DEBUG_LEVEL)
endif

#*********************************************************
# If component is build in debug mode then enable debug
# level for Packer Native Event Module.
#*********************************************************
ifeq (debug, $(NDS_BUILD_TYPE))
ifndef $(PNE_DEBUG_LEVEL)
PNE_DEBUG_LEVEL:=4
endif
COMPONENT_CC_DEFINES+=PNE_DEBUG_LEVEL=$(PNE_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(PNE_DEBUG_LEVEL)
endif

#*********************************************************
# If component is build in debug mode then enable debug
# level for Packer Native Bookmark Module.
#*********************************************************
ifeq ($(FEATURE_RCE_SUPPORT),used)
ifeq (debug, $(NDS_BUILD_TYPE))
ifndef $(PNB_DEBUG_LEVEL)
PNB_DEBUG_LEVEL:=4
endif
	COMPONENT_CC_DEFINES+=PNB_DEBUG_LEVEL=$(PNB_DEBUG_LEVEL)
	COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(PNB_DEBUG_LEVEL)
	endif
endif

ifeq (debug, $(NDS_BUILD_TYPE))
ifndef $(PVR_DEBUG_LEVEL)
PVR_DEBUG_LEVEL:=4
endif
COMPONENT_CC_DEFINES+=PVR_DEBUG_LEVEL=$(PVR_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(PVR_DEBUG_LEVEL)
endif

ifeq (debug_selected, $(NDS_BUILD_TYPE))
ifndef $(PVR_DEBUG_LEVEL)
PVR_DEBUG_LEVEL:=4
endif
COMPONENT_CC_DEFINES+=PVR_DEBUG_LEVEL=$(PVR_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(PVR_DEBUG_LEVEL)
endif

ifeq (used, $(strip $(FEATURE_SKIPPED_SERVICE)))
COMPONENT_CC_DEFINES+= FEATURE_SKIPPED_SERVICE
endif
ifeq (used, $(strip $(FEATURE_OPTIMIZED_SERVICE_LIST)))
COMPONENT_CC_DEFINES+= FEATURE_OPTIMIZED_SERVICE_LIST
endif
#ifeq (used, $(strip $(FEATURE_EVENT_REPEAT_INFO)))
COMPONENT_CC_DEFINES+= FEATURE_EVENT_REPEAT_INFO
#endif
ifeq (used, $(strip $(FEATURE_EXT_EVENT_INFO)))
COMPONENT_CC_DEFINES+= FEATURE_EXT_EVENT_INFO
endif

ifeq ($(FEATURE_HYBRID_SERVICE_LIST), used)
COMPONENT_CC_DEFINES+= FEATURE_HYBRID_SERVICE_LIST
endif

ifeq ($(FEATURE_IP_ABR_STREAMING), used)
COMPONENT_CC_DEFINES+= FEATURE_IP_ABR_STREAMING
endif

ifeq (used, $(strip $(FEATURE_EIT_CACHE_IN_FLASH)))
COMPONENT_CC_DEFINES+= FEATURE_EIT_CACHE_IN_FLASH
endif
ifeq (used, $(strip $(FEATURE_NVOD)))
COMPONENT_CC_DEFINES+= FEATURE_NVOD
endif
ifeq ($(FEATURE_PSEUDO_PF),used)
COMPONENT_CC_DEFINES+=FEATURE_PSEUDO_PF
endif
ifeq ($(FEATURE_EITPF_OTHERS), used)
COMPONENT_CC_DEFINES+= FEATURE_EITPF_OTHERS
endif
ifeq (used, $(strip $(FEATURE_EPGE_NVRAM_TLV_FORMAT)))
COMPONENT_CC_DEFINES+= FEATURE_EPGE_NVRAM_TLV_FORMAT
endif
ifeq (used, $(strip $(EPGE_TLV_NVRAM_MAPPER)))
COMPONENT_CC_DEFINES+= EPGE_TLV_NVRAM_MAPPER
endif
ifeq (used, $(strip $(FEATURE_VWS_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_VWS_SUPPORT
ifeq (used, $(strip $(ENABLE_VWS_MEMORY_PROFILING)))
COMPONENT_CC_DEFINES+= ENABLE_VWS_MEMORY_PROFILING
endif
endif

ifeq ($(FEATURE_INFINITE_UX_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_INFINITE_UX_SUPPORT
endif

# DP_MEM_TRACE should be enabled only in debug build
# to trace memory usage of data_provider component
ifeq ($(DP_MEM_TRACE),used)
COMPONENT_CC_DEFINES+=DP_MEM_TRACE
endif

ifeq ($(FEATURE_IBSI_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_IBSI_SUPPORT
endif

ifeq ($(FEATURE_SERIES_LINK),used)
COMPONENT_CC_DEFINES+=ENABLE_CRID_RESOLVER_SUPPORT
endif

ifeq ($(FEATURE_MHSI_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_MHSI_SUPPORT
COMPONENT_CC_DEFINES+=CORE_DISABLE_DVBSI
endif

ifeq (used, $(strip $(FEATURE_SYNC_AND_GO)))
COMPONENT_CC_DEFINES+= ENABLE_SYNC_AND_GO
ifeq (used, $(strip $(FEATURE_SERIES_TRANSCODE_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_SERIES_TRANSCODE_SUPPORT
endif
endif

ifeq (used, $(strip $(FEATURE_CONTENT_STREAMING)))
COMPONENT_CC_DEFINES+= ENABLE_CONTENT_STREAMING
endif

ifeq (used, $(strip $(FEATURE_LIVECONTENT_STREAMING_CD)))
COMPONENT_CC_DEFINES+= ENABLE_LIVE_STREAMING
endif

ifeq (used, $(strip $(FEATURE_GLOBAL_SEARCH)))
COMPONENT_CC_DEFINES+= FEATURE_GLOBAL_SEARCH
COMPONENT_CC_DEFINES+=ENABLE_CMC_UTILS
COMPONENT_CC_DEFINES+=FEATURE_UNIFIED_CONTENT_IDENTIFIER
endif

ifeq (used, $(strip $(FEATURE_RICH_METADATA)))
COMPONENT_CC_DEFINES+=FEATURE_RICH_METADATA
endif

ifeq (used, $(strip $(FEATURE_RICH_METADATA_STORAGE_IN_DISK)))
COMPONENT_CC_DEFINES+=FEATURE_RICH_METADATA_STORAGE_IN_DISK
endif

ifeq ($(CMCF_INC_STDINT), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf_std_int)
endif

ifeq ($(CMCF_INC_STDBOOL), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf_std_bool)
endif

ifeq (used, $(strip $(FEATURE_AMS)))
COMPONENT_CC_DEFINES+= FEATURE_AMS
endif

ifeq (used, $(strip $(FEATURE_IP_PDL)))
COMPONENT_CC_DEFINES+= FEATURE_IP_PDL
endif

ifeq ($(FEATURE_XTV_TWO_STEP_INIT), used)
COMPONENT_CC_DEFINES+= FEATURE_XTV_TWO_STEP_INIT
endif

# added for warning check for cable profile
ifeq ($(FEATURE_ALL_3),used)
FEATURE_PPVR_SUPPORT:=used
endif

# added for warning check for satellite profile
ifeq ($(FEATURE_ALL_7),used)
FEATURE_PPVR_SUPPORT:=used
endif

ifeq ($(FEATURE_PROXIMITY_SUPPORT), used)
COMPONENT_CC_DEFINES+= FEATURE_PROXIMITY_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_MEDIA_EXTENDER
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

####################################
# CMCF mutex initialisation support#
####################################
#CQ 1151724  : The below flag is used to initialise all the mutexs used within CMC-F on bootup itself
#so that the mutexs would be ready when the components are tried to initialise.
#We enable this only if SYSTEMUTIL_MUTEX is used because it is minimum requirement to use any CMC-F
#component. It is recommended this flag is not used for anything else.
ifeq ($(CMCF_INC_SYSTEMUTIL_MUTEX),used)
COMPONENT_CC_DEFINES+=ENABLE_CMCF_MUTEX_INITIALIZATION
endif

ifeq (used, $(FEATURE_TERRESTRIAL_MFN_SUPPORT))
COMPONENT_CC_DEFINES+= FEATURE_TERRESTRIAL_MFN_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_THIRD_PARTY_SERVICES)))
COMPONENT_CC_DEFINES+= FEATURE_THIRD_PARTY_SERVICES
endif

ifeq (satellite, $(strip $(FRONT_END)))
COMPONENT_CC_DEFINES+= FEATURE_SATELLITE_SUPPORT
else
ifeq (SAT_TER, $(strip $(FRONT_END)))
COMPONENT_CC_DEFINES+= FEATURE_SATELLITE_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_TERRESTRIAL_SUPPORT
else
ifeq (SAT_IP, $(strip $(FRONT_END)))
COMPONENT_CC_DEFINES+= FEATURE_SATELLITE_SUPPORT
else
ifeq (SAT, $(strip $(FRONT_END)))
COMPONENT_CC_DEFINES+= FEATURE_SATELLITE_SUPPORT
else
ifeq (SAT_FRONTEND_SUPPORTED, $(strip $(FRONT_END)))
COMPONENT_CC_DEFINES+= FEATURE_SATELLITE_SUPPORT
else
ifeq (SAT_MEMORY, $(strip $(FRONT_END)))
COMPONENT_CC_DEFINES+= FEATURE_SATELLITE_SUPPORT
else
ifeq (CABLE, $(strip $(FRONT_END)))
COMPONENT_CC_DEFINES+= FEATURE_CABLE_SUPPORT
else
ifeq (cable, $(strip $(FRONT_END)))
COMPONENT_CC_DEFINES+= FEATURE_CABLE_SUPPORT
else
ifeq (CABLE_TER, $(strip $(FRONT_END)))
COMPONENT_CC_DEFINES+= FEATURE_CABLE_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_TERRESTRIAL_SUPPORT
else
ifeq (TER, $(strip $(FRONT_END)))
COMPONENT_CC_DEFINES+= FEATURE_TERRESTRIAL_SUPPORT
else
COMPONENT_CC_DEFINES+= FEATURE_SATELLITE_SUPPORT
endif
endif
endif
endif
endif
endif
endif
endif
endif
endif

ifeq (used, $(strip $(FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT)))
COMPONENT_CC_DEFINES+=FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_CABLESCAN)))
COMPONENT_CC_DEFINES+= FEATURE_CABLESCAN
endif

ifeq (used, $(strip $(FEATURE_SARFT_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_SARFT_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_MEDIA_EXTENDER)))
COMPONENT_CC_DEFINES+= FEATURE_MEDIA_EXTENDER
endif

ifeq (used, $(strip $(FEATURE_DATA_RETRIEVER)))
COMPONENT_CC_DEFINES+= FEATURE_DATA_RETRIEVER
endif

ifeq ($(FEATURE_USB_XTVLITE), used)
COMPONENT_CC_DEFINES+= FEATURE_USB_XTVLITE
COMPONENT_CC_DEFINES+= FEATURE_PLUGGABLE_DEVICE
COMPONENT_CC_DEFINES+= EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
COMPONENT_CC_DEFINES+= EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING
endif

ifeq ($(BOX_TYPE), zapper)
COMPONENT_CC_DEFINES+=STB_ZAPPER
COMPONENT_CC_DEFINES+=BROWSER_RSCID_STUBS
COMPONENT_CC_DEFINES+=FEATURE_BOOKED_PROGRAMS_IN_NVRAM
endif

ifeq (used, $(strip $(FEATURE_BOOKED_PROGRAMS_IN_NVRAM)))
COMPONENT_CC_DEFINES+= FEATURE_BOOKED_PROGRAMS_IN_NVRAM
endif

ifeq ($(FEATURE_VOD_PHASE3), used)
COMPONENT_CC_DEFINES+= ENABLE_FEATURE_VOD_PHASE3
endif

ifeq ($(FEATURE_REF_API_SUPPORT), used)
COMPONENT_CC_DEFINES+= ENABLE_REF_API_SUPPORT
ifeq ($(FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT), used)
COMPONENT_CC_DEFINES+= FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
endif
endif

ifeq (used, $(strip $(FEATURE_MEM_STATS)))
COMPONENT_CC_DEFINES+= FEATURE_MEM_STATS
endif

ifeq (used, $(strip $(FEATURE_EMD_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_EMD_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_MULTI_PROC_SYSTEM)))
COMPONENT_CC_DEFINES+= FEATURE_MULTI_PROC_SYSTEM
endif

ifeq ($(FEATURE_VOD_DLD_SUPPORT), used)
COMPONENT_CC_DEFINES+= FEATURE_VOD_DLD_SUPPORT
endif

ifeq ($(FILE_SYSTEM),JFFS)
COMPONENT_CC_DEFINES+=JFFS_USED
endif

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_FOS)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmdc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_gsa)

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_navigator)

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_parambag)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_girgitmanager)

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/storage/include

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/globalsearch/include

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/metadata/include

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_pcdb)

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/cdb/code

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)/../sqlite/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_interactiveheaders)

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_sdbm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_lps)

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)

COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_common_utils_threadpool_util)

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_psclite)

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/dvbsi/code
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/xtvsupt/code

ifeq (used, $(strip $(FEATURE_IP_PDL)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_common_utils)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_msp)
endif

ifeq ($(SAFEC_LIB_SUPPORT), used)
COMPONENT_CC_DEFINES+= ENABLE_SAFEC_LIB_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ciscosafec/include
endif

ifeq ($(FEATURE_OPEN_APP_SUPPORT), used)
COMPONENT_CC_DEFINES += FEATURE_OPEN_APP_SUPPORT
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_data_provider)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/event/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/service/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/service/src/ons/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/cal/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/ral/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/ral/ref_client_api/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/od/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/od/src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/pvr/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/od/plugins/pvr/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/json_parser_util/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ppsc)

ifeq ($(FEATURE_RCE_SUPPORT),used)
    COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/bookmark/inc
    COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/native/bookmark/inc
    COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cebh)
endif

ifeq ($(FEATURE_MHSI_SUPPORT), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhsi)
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/native/inc
ifeq ($(FEATURE_VOD_PHASE3), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/native/vod/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/mdm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/native/service/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/native/event/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/native/search/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/native/pvr/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/native/rmd/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/native/rmd/agents/cmdc/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/native/rmd/agents/pvr/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/native/rmd/agents/ppsc/inc
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/native/service/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/native/event/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/native/search/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/native/pvr/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/native/rmd/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/native/rmd/agents/cmdc/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/native/rmd/agents/pvr/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/native/rmd/agents/ppsc/inc
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/json/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/json/src/inc
ifeq ($(FEATURE_REF_API_SUPPORT),used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/json/src/ref_api/inc
ifeq (used, $(strip $(FEATURE_IBSI_SUPPORT)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/ibsi/inc
endif

endif

ifeq (used, $(strip $(FEATURE_INFINITE_UX_SUPPORT)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/json/src/middleware_api/inc
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/json_parser_util/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vws)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss)/../common/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vws_evo)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss_evo)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss_evo)/../src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_service_provider)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vws)/core/nwm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc_http_wrapper)

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################


