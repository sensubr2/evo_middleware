include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

#########################
# XCATALOG SUB MODULES  #
#########################

LIBRARIES_MAKEDIR_xcatalog_common := $(XTV_PATH)/xtvser/xcatalog/src/common/src
LIBRARIES_OUTDIR_xcatalog_common := $(XTV_PATH)/xtvser/xcatalog/common

LIBRARIES_MAKEDIR_xcatalog_manager := $(XTV_PATH)/xtvser/xcatalog/src/manager/src
LIBRARIES_OUTDIR_xcatalog_manager := $(XTV_PATH)/xtvser/xcatalog/manager

LIBRARIES_MAKEDIR_xcatalog_interface := $(XTV_PATH)/xtvser/xcatalog/src/interface/src
LIBRARIES_OUTDIR_xcatalog_interface := $(XTV_PATH)/xtvser/xcatalog/interface

LIBRARIES_MAKEDIR_xcatalog_projects_$(PROJ_NAME) := $(XTV_PATH)/xtvser/xcatalog/src/projects/$(PROJ_NAME)/src
LIBRARIES_OUTDIR_xcatalog_projects_$(PROJ_NAME) := $(XTV_PATH)/xtvser/xcatalog/projects/$(PROJ_NAME)

LIBRARIES_MAKEDIR_xcatalog_utils := $(XTV_PATH)/xtvser/xcatalog/src/utils/src
LIBRARIES_OUTDIR_xcatalog_utils := $(XTV_PATH)/xtvser/xcatalog/utils

LIBRARIES_MAKEDIR_xcatalog_plugins := $(XTV_PATH)/xtvser/xcatalog/src/plugins/src
LIBRARIES_OUTDIR_xcatalog_plugins := $(XTV_PATH)/xtvser/xcatalog/plugins


COMPONENT_INCLUDE_PATHS += ../inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xcatalog/src/common/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xcatalog/src/interface/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xcatalog/src/manager/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xcatalog/src/plugins/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xcatalog/src/utils/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xcatalog/export
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xpsched/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xpvr/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xpvr/src/common_h
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xutils/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/coreporting/opentv/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include

ifeq ($(findstring XTVSER_FEATURE_METADATA, $(PROJECT_DEFINES)), XTVSER_FEATURE_METADATA)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_pcdb)/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_pcdb)/export
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)/sysinc/stdint/
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_gsa)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/content_util/code/inc
endif

ifeq ($(findstring XTVSER_FEATURE_EMD_SUPPORT, $(PROJECT_DEFINES)), XTVSER_FEATURE_EMD_SUPPORT)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_data_provider)
endif

ifeq ($(findstring USE_OSAL_INTERFACE_API, $(PROJECT_DEFINES)), USE_OSAL_INTERFACE_API)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_OSAL)
endif

COMPONENT_CC_DEFINES +=
ifeq ($(NDS_BUILD_TYPE), debug)
  COMPONENT_CC_DEFINES += XDEBUG_LAB_COMPILE_LEVEL
endif
ifeq ($(NDS_BUILD_TYPE), debug_fld)
  COMPONENT_CC_DEFINES += XDEBUG_FLD_COMPILE_LEVEL
endif
ifdef MILS
  COMPONENT_CC_DEFINES += XDEBUG_MILESTONES
endif

#Project and customer specific defines
#Astro property
ifeq ($(NDS_PROJECT),mor)
COMPONENT_CC_DEFINES += SET_NEW_STATUS_PROPERTIES
    ifeq ($(CUSTOMER),AstroDMG)
      COMPONENT_CC_DEFINES += SUPPORT_EXTENDED_EVENT_INFO
    endif
endif

#Viasat roll forward support
ifeq ($(NDS_PROJECT),mor)
    ifeq ($(CUSTOMER),ViasatPVR)
		COMPONENT_CC_DEFINES += SUPPORT_ROLL_FORWARD_PPVMAN_PROPERTIES_CORRECTION
	endif
endif

#GET SD PVR define
ifeq ($(NDS_PROJECT),mor)
    ifeq ($(CUSTOMER_CONFIG),GETSDPVR)
        COMPONENT_CC_DEFINES += XTV_PROJECT_GETSD_PVR
    endif
endif

#Compiler defines
# Warning as errors for MIPS 4.5
ifeq ($(NDS_PLATFORM),mbot)
COMPONENT_CC_OPTIONS_ADD=--quit_after_warnings
endif

#DBS SD  PVR roll forward support(xtv4 to xtv6)
ifeq ($(NDS_PROJECT), mor)
    ifeq ($(CUSTOMER), DBSSDPVR)
		COMPONENT_CC_DEFINES += DBS_SDPVR_XTV_ROLLFORWARD_SUPPORT
	endif
endif

