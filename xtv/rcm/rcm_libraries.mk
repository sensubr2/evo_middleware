LIBRARIES_MAKEDIR_rcm_framework := $(XTV_PATH)/xtvser/rcm/framework/src
LIBRARIES_OUTDIR_rcm_framework := $(XTV_PATH)/xtvser/rcm/framework

LIBRARIES_MAKEDIR_rcm_utils := $(XTV_PATH)/xtvser/rcm/framework/rcm_utils/src
LIBRARIES_OUTDIR_rcm_utils := $(XTV_PATH)/xtvser/rcm/framework/rcm_utils

LIBRARIES_MAKEDIR_rcm_pvod_projects := $(XTV_PATH)/xtvser/rcm/projects/Sky_PVOD
LIBRARIES_OUTDIR_rcm_pvod_projects := $(XTV_PATH)/xtvser/rcm/projects/sky_pvod

LIBRARIES_MAKEDIR_rcm_foxtel_pvod_projects := $(XTV_PATH)/xtvser/rcm/projects/foxtel_pvod
LIBRARIES_OUTDIR_rcm_foxtel_pvod_projects := $(XTV_PATH)/xtvser/rcm/projects/foxtel_pvod

LIBRARIES_MAKEDIR_rcm_foxtel_iq2_projects := $(XTV_PATH)/xtvser/rcm/projects/foxtel_iq2
LIBRARIES_OUTDIR_rcm_foxtel_iq2_projects := $(XTV_PATH)/xtvser/rcm/projects/foxtel_iq2

LIBRARIES_MAKEDIR_rcm_mor_projects := $(XTV_PATH)/xtvser/rcm/projects/mor
LIBRARIES_OUTDIR_rcm_mor_projects := $(XTV_PATH)/xtvser/rcm/projects/mor

LIBRARIES_MAKEDIR_rcm_orchid_projects := $(XTV_PATH)/xtvser/rcm/projects/orchid
LIBRARIES_OUTDIR_rcm_orchid_projects := $(XTV_PATH)/xtvser/rcm/projects/orchid

LIBRARIES_MAKEDIR_rcm_labrat_simulators := $(XTV_PATH)/xtvser/rcm/test/labrat/src
LIBRARIES_OUTDIR_rcm_labrat_simulators := $(XTV_PATH)/xtvser/rcm/test/labrat

LIBRARIES_MAKEDIR_sqlite3__rcm := $(XTV_PATH)/xtvser/rcm/test/labrat/sqlite3/src
LIBRARIES_OUTDIR_sqlite3__rcm := $(XTV_PATH)/xtvser/rcm/test/labrat/sqlite3
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/rcm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/rcm/framework/rcm_utils/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/rcm/framework/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/rcm/plugins_repository/generic/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/rcm/plugins_repository/sky_flavor/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/rcm/projects/mor/inc/generic
ifeq ($(LABRAT),TRUE)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/rcm/test/labrat/inc
endif
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xpsched/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xpvr/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include

ifeq ($(findstring USE_OSAL_INTERFACE_API, $(PROJECT_DEFINES)), USE_OSAL_INTERFACE_API)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_OSAL)
endif

ifeq ($(findstring XTVSER_CONFIG_RCM_SKY_FLAVOR, $(PROJECT_DEFINES)), XTVSER_CONFIG_RCM_SKY_FLAVOR)
    ifeq ($(findstring XTVSER_FEATURE_DTUNE, $(PROJECT_DEFINES)), XTVSER_FEATURE_DTUNE)
        COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/rcm/projects/orchid/inc
        COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/rcm/projects/orchid/stubs
    else

        COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/rcm/projects/sky_pvod/inc
        COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/rcm/projects/sky_pvod/stubs
    endif
endif

ifeq ($(findstring XTVSER_CONFIG_RCM_FOXTEL_FLAVOR, $(PROJECT_DEFINES)), XTVSER_CONFIG_RCM_FOXTEL_FLAVOR)
    ifeq ($(findstring XTVSER_FEATURE_SUPPORT_4SR, $(PROJECT_DEFINES)), XTVSER_FEATURE_SUPPORT_4SR)
        COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/rcm/projects/foxtel_iq2/inc
        COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/rcm/projects/foxtel_iq2/stubs
        COMPONENT_CC_DEFINES += foxtel_iq2_4sr
    else
        COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/rcm/projects/foxtel_pvod/inc
        COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/rcm/projects/foxtel_pvod/stubs
    endif
endif

ifeq ($(findstring XTVSER_CONFIG_RCM_MOR_FLAVOR, $(PROJECT_DEFINES)), XTVSER_CONFIG_MOR_FOXTEL_FLAVOR)
    COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/rcm/projects/mor/inc
    COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/rcm/projects/mor/stubs
endif

COMPONENT_CC_DEFINES += RCM_PATCHES
COMPONENT_CC_DEFINES += RCM_INTERNAL

ifdef DBC_DISABLE
	COMPONENT_CC_DEFINES += XTVSER_FEATURE_RCM_DBC_DISABLE
endif

ifeq ($(NDS_BUILD_TYPE), debug)
  COMPONENT_CC_DEFINES += XDEBUG_LAB_COMPILE_LEVEL
endif

ifdef MILS
  COMPONENT_CC_DEFINES += XDEBUG_MILESTONES
endif

ifeq ($(NDS_BUILD_TYPE), debug_fld)
  COMPONENT_CC_DEFINES += XDEBUG_FLD_COMPILE_LEVEL
endif

ifeq ($(FDT),on)
	COMPONENT_CC_DEFINES += XDEBUG_LAB_COMPILE_LEVEL
endif

ifeq ($(LABRAT),TRUE)
	 COMPONENT_CC_DEFINES += LABRAT_COMPILATION
endif

ifeq ($(COMPILER), mips_4_5)
    COMPONENT_CC_OPTIONS_ADD=--quit_after_warnings
endif

ifeq ($(COMPILER),vxworks_6_1)
    COMPONENT_CC_OPTIONS_ADD=-Werror
endif

ifeq ($(FEATURE_OPEN_APP_SUPPORT),used)
COMPONENT_CC_DEFINES += XTVSER_FFEATURE_ADD_STORED_EVENT_IN_BOOKING_CONFLICT
endif

#Uncomment below snippet to enable RCM logs in Release mode
#COMPONENT_CC_DEFINES += XDEBUG_CONFIG_DIRECT_PRINTF=printf
#COMPONENT_CC_DEFINES += XDEBUG_LAB_COMPILE_LEVEL
