include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

######################
# XPVR SUB MODULES   #
######################
LIBRARIES_MAKEDIR_xpvr_engine := $(XTV_PATH)/xtvser/xpvr/src/engine/src
LIBRARIES_OUTDIR_xpvr_engine := $(XTV_PATH)/xtvser/xpvr/src/engine

LIBRARIES_MAKEDIR_xpvr_interface := $(XTV_PATH)/xtvser/xpvr/src/interface/src
LIBRARIES_OUTDIR_xpvr_interface := $(XTV_PATH)/xtvser/xpvr/src/interface

LIBRARIES_MAKEDIR_xpvr_manager := $(XTV_PATH)/xtvser/xpvr/src/manager/src
LIBRARIES_OUTDIR_xpvr_manager := $(XTV_PATH)/xtvser/xpvr/src/manager

LIBRARIES_MAKEDIR_xpvr_panel := $(XTV_PATH)/xtvser/xpvr/src/panel/src
LIBRARIES_OUTDIR_xpvr_panel := $(XTV_PATH)/xtvser/xpvr/src/panel

LIBRARIES_MAKEDIR_xpvr_plugins := $(XTV_PATH)/xtvser/xpvr/src/plugins/src
LIBRARIES_OUTDIR_xpvr_plugins := $(XTV_PATH)/xtvser/xpvr/src/plugins

LIBRARIES_MAKEDIR_xpvr_utils_pbag := $(XTV_PATH)/xtvser/xpvr/src/utils/pbag/src
LIBRARIES_OUTDIR_xpvr_utils_pbag := $(XTV_PATH)/xtvser/xpvr/src/utils/pbag

LIBRARIES_MAKEDIR_xpvr_utils := $(XTV_PATH)/xtvser/xpvr/src/utils/src
LIBRARIES_OUTDIR_xpvr_utils := $(XTV_PATH)/xtvser/xpvr/src/utils/

LIBRARIES_MAKEDIR_xpvr_mock := $(XTV_PATH)/xtvser/xpvr/mock/src
LIBRARIES_OUTDIR_xpvr_mock := $(XTV_PATH)/xtvser/xpvr/mock

LIBRARIES_MAKEDIR_xpvr_import_listener := $(XTV_PATH)/xtvser/xpvr/src/engine/src/ppc/import_listener/src
LIBRARIES_OUTDIR_xpvr_import_listener := $(XTV_PATH)/xtvser/xpvr/src/engine/src/ppc/import_listener

LIBRARIES_MAKEDIR_xpvr_ppc_framework := $(XTV_PATH)/xtvser/xpvr/src/engine/src/ppc/ppc_framework/src
LIBRARIES_OUTDIR_xpvr_ppc_framework := $(XTV_PATH)/xtvser/xpvr/src/engine/src/ppc/ppc_framework

LIBRARIES_MAKEDIR_xpvr_ppc_logic := $(XTV_PATH)/xtvser/xpvr/src/engine/src/ppc/ppc_logic/src
LIBRARIES_OUTDIR_xpvr_ppc_logic := $(XTV_PATH)/xtvser/xpvr/src/engine/src/ppc/ppc_logic

LIBRARIES_MAKEDIR_xpvr_ple := $(XTV_PATH)/xtvser/xpvr/src/engine/src/ple/src
LIBRARIES_OUTDIR_xpvr_ple := $(XTV_PATH)/xtvser/xpvr/src/engine/src/ple

COMPONENT_INCLUDE_PATHS += ../inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xpvr/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xpvr/export
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xpvr/src/utils/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xpvr/src/panel/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xpvr/src/common_h
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xpsched/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include
#COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xpvr/mock/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)


ifeq ($(findstring USE_OSAL_INTERFACE_API, $(PROJECT_DEFINES)), USE_OSAL_INTERFACE_API)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_OSAL)
endif

#COMPONENT_CC_DEFINES += XDEBUG_MILESTONES
COMPONENT_CC_DEFINES +=
ifeq ($(NDS_BUILD_TYPE), debug)
  COMPONENT_CC_DEFINES += XDEBUG_LAB_COMPILE_LEVEL
endif
ifeq ($(NDS_BUILD_TYPE), debug_fld)
  COMPONENT_CC_DEFINES += XDEBUG_FLD_COMPILE_LEVEL
endif
# Expected to get Fatal, MIL, and Error logs with release_dbg build type
#Currently release_dbg supported for xtv components which need adding XDEBUG_REL_DBG_COMPILE_LEVEL in CC defines
#This can be extended later for compiler switch to support all components
ifeq ($(NDS_BUILD_TYPE), release_dbg)
  COMPONENT_CC_DEFINES += XDEBUG_REL_DBG_COMPILE_LEVEL
endif
ifeq ($(FDT),on)
  COMPONENT_CC_DEFINES += XDEBUG_LAB_COMPILE_LEVEL
  COMPONENT_CC_DEFINES += PSC_DEBUG_ON
  COMPONENT_CC_DEFINES += XDEBUG_LEVEL_EAPI_ENABLED
endif

ifdef MILS
  COMPONENT_CC_DEFINES += XDEBUG_MILESTONES
endif

ifeq ($(COMPILER), mips_4_5)
    COMPONENT_CC_OPTIONS_ADD=--quit_after_warnings
endif

ifeq ($(COMPILER),vxworks_6_1)
    COMPONENT_CC_OPTIONS_ADD=-Werror
endif

ifeq ($(findstring XTVSER_FEATURE_EMD_SUPPORT, $(PROJECT_DEFINES)), XTVSER_FEATURE_EMD_SUPPORT)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_data_provider)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/pvr/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/db/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_data_provider)/packer/native/pvr/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
endif

ifeq ($(findstring FEATURE_EMS_TEST_FRAME_WORK, $(PROJECT_DEFINES)), FEATURE_EMS_TEST_FRAME_WORK)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/EMS/inc
endif

ifeq ($(FEATURE_RCE_SUPPORT),used)
    COMPONENT_CC_DEFINES += ENABLE_RCE_SUPPORT
endif

ifeq ($(FEATURE_EST_SUPPORT_FOR_XPUSH),used)
    COMPONENT_CC_DEFINES += ENABLE_EST_SUPPORT_FOR_XPUSH
endif

ifeq ($(findstring XTVSER_FEATURE_TUNER_SHARING_IPCLIENT, $(PROJECT_DEFINES)), XTVSER_FEATURE_TUNER_SHARING_IPCLIENT)
    COMPONENT_CC_DEFINES += ENABLE_TUNER_SHARING_IPCLIENT
endif

#COMPONENT_CC_DEFINES += XDEBUG_CONFIG_DIRECT_PRINTF=printf
#COMPONENT_CC_DEFINES += XDEBUG_LAB_COMPILE_LEVEL
#COMPONENT_CC_DEFINES += TYPE_TO_STRING_ON
#COMPONENT_CC_DEFINES += PSC_DEBUG_ON
#COMPONENT_CC_DEFINES += XDEBUG_CONFIG_DISABLE_ABORT

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)


