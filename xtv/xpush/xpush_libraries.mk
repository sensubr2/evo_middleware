######################
# XPUSH SUB MODULES  #                              
######################
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

LIBRARIES_MAKEDIR_xpushcommon := $(XTV_PATH)/xtvser/xpush/xpushcommon/src
LIBRARIES_OUTDIR_xpushcommon := $(XTV_PATH)/xtvser/xpush/xpushcommon

LIBRARIES_MAKEDIR_xpushproject_pvod := $(XTV_PATH)/xtvser/xpush/xpushproject/pvod/src
LIBRARIES_OUTDIR_xpushproject_pvod := $(XTV_PATH)/xtvser/xpush/xpushproject/pvod

LIBRARIES_MAKEDIR_xpushproject_mor := $(XTV_PATH)/xtvser/xpush/xpushproject/mor/src
LIBRARIES_OUTDIR_xpushproject_mor := $(XTV_PATH)/xtvser/xpush/xpushproject/mor

LIBRARIES_MAKEDIR_xpushproject_yes := $(XTV_PATH)/xtvser/xpush/xpushproject/yes/src
LIBRARIES_OUTDIR_xpushproject_yes := $(XTV_PATH)/xtvser/xpush/xpushproject/yes

COMPONENT_INCLUDE_PATHS += ../inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xpush/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)

ifeq ($(findstring XTVSER_FEATURE_EMD_SUPPORT, $(PROJECT_DEFINES)), XTVSER_FEATURE_EMD_SUPPORT)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_data_provider)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_common_utils)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_msp)
endif

# support for roll forward of DBS Sd PVR from xtv4 to xtv6 CQ 455715
ifeq ($(NDS_PROJECT), mor)
	ifeq ($(NDS_PLATFORM), UEE06MS)
		COMPONENT_CC_DEFINES += DBS_SDPVR_XTV_ROLLFORWARD_SUPPORT
	endif
endif

ifeq ($(NDS_BUILD_TYPE), debug)
COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG) XDEBUG_LAB_COMPILE_LEVEL XPUSH_CONFIG_DEBUG_ON
endif

ifeq ($(NDS_BUILD_TYPE), debug_fld)
  COMPONENT_CC_DEFINES += XDEBUG_FLD_COMPILE_LEVEL XPUSH_CONFIG_DEBUG_ON
endif

ifeq ($(FDT),on)
  COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG) XDEBUG_LAB_COMPILE_LEVEL XPUSH_CONFIG_DEBUG_ON
endif



ifeq ($(NDS_PLATFORM),mbot)
COMPONENT_CC_OPTIONS_ADD=--quit_after_warnings
endif

ifdef MILS
  COMPONENT_CC_DEFINES += XDEBUG_MILESTONES
endif


