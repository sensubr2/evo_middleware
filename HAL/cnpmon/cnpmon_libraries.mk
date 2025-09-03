LIBRARIES_MAKEDIR_cnpmon_cnpmon := $(XTV_PATH)/xtvser/cnpmon/src/cnpmon/src
LIBRARIES_OUTDIR_cnpmon_cnpmon := $(XTV_PATH)/xtvser/cnpmon/src/cnpmon

LIBRARIES_MAKEDIR_cnpmon_chunk_stat := $(XTV_PATH)/xtvser/cnpmon/src/chunk_stat/src
LIBRARIES_OUTDIR_cnpmon_chunk_stat := $(XTV_PATH)/xtvser/cnpmon/src/chunk_stat


COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/cnpmon/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/cnpmon/export



ifeq ($(findstring XTVSER_DAI_BDL_DELIVERY, $(PROJECT_DEFINES)), XTVSER_DAI_BDL_DELIVERY)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/cmcf_evolution/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/cmcf/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/api_4_0/inc
endif


COMPONENT_CC_DEFINES +=

ifeq ($(NDS_BUILD_TYPE), debug)
  COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG) XDEBUG_LAB_COMPILE_LEVEL
endif
ifeq ($(NDS_BUILD_TYPE), debug_fld)
  COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG) XDEBUG_FLD_COMPILE_LEVEL
endif

ifdef MILS
  COMPONENT_CC_DEFINES += XDEBUG_MILESTONES
endif


ifeq ($(NDS_BUILD_TYPE), release)
 COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_NONDEBUG)
endif

ifeq ($(DRIVERS_API),hdi)
  COMPONENT_CC_DEFINES+=HDI_SYS
endif


