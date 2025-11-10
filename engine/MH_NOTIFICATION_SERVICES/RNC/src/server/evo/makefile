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
#  Description  :  builder of RMF Server library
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

#*********************************************************
# IMPORTANT: Must be the first definition in the file
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

-include $(NDS_ROOT)/projects/$(CUSTOMER)/defines.mk

COMPONENT_DIR  :=$(NDS_ROOT)/components
COMPONENT_NAME := rnc_$(RNC_MK_MW)

ifeq ($(USE_EMAKE), YES)
include $(COMPONENT_DIR)/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/ns_libraries.mk
include $(COMPONENT_DIR)/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/server/libraries.mk
endif

include rnc_cfg.mk
include src.mk

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
# This include must be right after the component name
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
endif

ifneq ($(FEATURE_SERVICE_DB_MANAGER), unused)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_sdbm)
endif

ifeq ($(FEATURE_CMAF),used)
COMPONENT_CC_DEFINES+= FEATURE_CMAF
endif

#By default JSPA schema is used in RNC component for notifications.
#Below feature should be used to enable REF schema and this is being supported for signal status and CA errors.
ifeq ($(FEATURE_RNC_REF_SCHEMA_SUPPORT),used)
COMPONENT_CC_DEFINES+= ENABLE_RNC_REF_SCHEMA_SUPPORT
endif

ifeq ($(FEATURE_FP_LED_MULTIBLINK),used)
COMPONENT_CC_DEFINES+=ENABLE_FP_LED_MULTIBLINK
endif

ifeq ($(FEATURE_IBSI_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_IBSI_SUPPORT
endif

ifeq ($(FEATURE_EXTENDED_MHSI_SUPPORT), used)
COMPONENT_CC_DEFINES+= ENABLE_EXTENDED_MHSI_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_UNIFIED_CONFLICT_HANDLING)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_urcm)/export
COMPONENT_CC_DEFINES+= ENABLE_UNIFIED_CONFLICT_HANDLING
endif

ifeq (used, $(strip $(FEATURE_MEDIA_GATEWAY_CLIENT)))
COMPONENT_CC_DEFINES+= FEATURE_MEDIA_GATEWAY_CLIENT
endif

ifeq (used, $(strip $(FEATURE_INFINITE_UX_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_INFINITE_UX_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_HDSUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_HDSUPPORT
endif

ifeq (used, $(strip $(FEATURE_WIFI_CLIENT_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_WIFI_CLIENT_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_WIFI_USB_CLIENT_SUPPORT
endif

ifeq ($(SAFEC_LIB_SUPPORT), used)
COMPONENT_CC_DEFINES+= ENABLE_SAFEC_LIB_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_IP_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_IP_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_REF_API_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_REF_API_SUPPORT
COMPONENT_CC_DEFINES+= ENABLE_REF_API_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_VWS_NOTIFICATION_SERVER_SUPPORT)))
COMPONENT_CC_DEFINES+= ENABLE_NOTIFICATION_SERVER_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_AUTO_STANDBY)))
COMPONENT_CC_DEFINES+= FEATURE_AUTO_STANDBY
endif
ifeq (used, $(strip $(FEATURE_THERMAL_SHUTDOWN)))
COMPONENT_CC_DEFINES+= ENABLE_THERMAL_SHUTDOWN
endif

ifeq (used, $(strip $(FEATURE_BLUETOOTH)))
COMPONENT_CC_DEFINES+= FEATURE_BLUETOOTH
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_btmanager)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_bthelper)
endif

ifeq (used, $(strip $(FEATURE_CLIENT_TIME_UPDATE)))
COMPONENT_CC_DEFINES+= FEATURE_CLIENT_TIME_UPDATE
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_service_provider)/private/inc
endif

ifeq (used, $(strip $(FEATURE_MGW_IPC_SW_DLD_SERVER_SUPPORT)))
COMPONENT_CC_DEFINES+= ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhsi)
endif

ifeq ($(FEATURE_HMC_NWMGR_SUPPORTED), used)
COMPONENT_CC_DEFINES+= FEATURE_HMC_NWMGR_SUPPORTED
endif

ifeq (used, $(strip $(FEATURE_PLUGGABLE_DEVICE)))
COMPONENT_CC_DEFINES+= FEATURE_PLUGGABLE_DEVICE
endif

ifeq (used, $(strip $(FEATURE_BMAIL)))
COMPONENT_CC_DEFINES+= FEATURE_BMAIL
endif

ifeq (used, $(strip $(FEATURE_DCSS_REPROGRAMMING)))
COMPONENT_CC_DEFINES+= FEATURE_DCSS_REPROGRAMMING
endif

ifeq (used, $(strip $(FEATURE_NETWORK_SCAN)))
COMPONENT_CC_DEFINES+= FEATURE_NETWORK_SCAN
endif

ifeq ($(FEATURE_OPEN_APP_SUPPORT), used)
COMPONENT_CC_DEFINES += FEATURE_OPEN_APP_SUPPORT
endif

ifeq ($(FEATURE_PRE_INTEGRATED_OTT_APPS), used)
COMPONENT_CC_DEFINES += FEATURE_PRE_INTEGRATED_OTT_APPS
endif

ifeq (used, $(strip $(FEATURE_GENERIC_QR_CODE_SUPPORT)))
COMPONENT_CC_DEFINES+= ENABLE_GENERIC_QR_CODE_ENCODE
endif

ifeq ($(FEATURE_MQTT_CLIENT_SUPPORT), used)
COMPONENT_CC_DEFINES += ENABLE_MQTT_CLIENT_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/mqtt
endif

ifeq ($(FEATURE_WIFI_AUTO_SWITCH_SUPPORT), used)
COMPONENT_CC_DEFINES += FEATURE_WIFI_AUTO_SWITCH_SUPPORT
endif

ifeq (used, $(strip $(FEATURE_CMAF_2_0)))
COMPONENT_CC_DEFINES+= FEATURE_CMAF_2_0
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

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ciscosafec/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vws)/core/nwm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vws)/platform/evo/server/src/service_provider/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vws)/platform/evo/server/src/service_provider/src/ref_api/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_service_provider)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_service_provider)/src/ref_api/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_service_provider)/src/middleware_api/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/server/evo/payload
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/xcl
NDS_CODE_ORIGIN=TI
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_data_provider)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/json/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/json/src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/service/inc

#*********************************************************
# List of make config flags
#*********************************************************


#*********************************************************
# Libraries (identified by a logical name) that this
# component needs to link into a final executable.
#*********************************************************
include ../gen/common_defs.mk

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk


###################
# End of makefile #
###################


