LIBRARIES_MAKEDIR_impexp_import := $(XTV_PATH)/xtvser/impexp/src/import/src
LIBRARIES_OUTDIR_impexp_import := $(XTV_PATH)/xtvser/impexp/src/import

LIBRARIES_MAKEDIR_impexp_ic_parsers := $(XTV_PATH)/xtvser/impexp/src/index_converter/src/parsers/src
LIBRARIES_OUTDIR_impexp_ic_parsers := $(XTV_PATH)/xtvser/impexp/src/index_converter/src/parsers/

LIBRARIES_MAKEDIR_impexp_ic_mdi_logic := $(XTV_PATH)/xtvser/impexp/src/index_converter/src/mdi_logic/src
LIBRARIES_OUTDIR_impexp_ic_mdi_logic := $(XTV_PATH)/xtvser/impexp/src/index_converter/src/mdi_logic/

LIBRARIES_MAKEDIR_impexp_ic_converter := $(XTV_PATH)/xtvser/impexp/src/index_converter/src/converter/src
LIBRARIES_OUTDIR_impexp_ic_converter := $(XTV_PATH)/xtvser/impexp/src/index_converter/src/converter/

ifneq ($(findstring XTVSER_FEATURE_HDD_EXTENDER,${PROJECT_DEFINES}),)
LIBRARIES_MAKEDIR_impexp_ehddmgr := $(XTV_PATH)/xtvser/impexp/src/ehddmgr/src
LIBRARIES_OUTDIR_impexp_ehddmgr := $(XTV_PATH)/xtvser/impexp/src/ehddmgr/
endif

ifneq ($(findstring XTVSER_CONFIG_IMPEXP_MONITOR_ON,${PROJECT_DEFINES}),)
LIBRARIES_MAKEDIR_impexp_import_monitor := $(XTV_PATH)/xtvser/impexp/src/import_monitor/src
LIBRARIES_OUTDIR_impexp_import_monitor := $(XTV_PATH)/xtvser/impexp/src/import_monitor

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/impexp/src/import_monitor/inc
endif

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/impexp/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
#verfier include has to be before mdi because of duplicate ca_meta.h
ifeq ($(strip $(XTVSER_PDL_VGV_SUPPORT)), used)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/VGV/include
else
ifeq ($(strip $(XTVSER_FEATURE_VGC_SESSION_SUPPORT)), used)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/VGV/include
else
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_verifier)
endif
endif

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/mdi/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/mdi/export
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_OSAL)


ifeq ($(NDS_BUILD_TYPE), debug)
  COMPONENT_CC_DEFINES += XDEBUG_LAB_COMPILE_LEVEL
endif

ifdef MILS
  COMPONENT_CC_DEFINES += XDEBUG_MILESTONES
endif

ifeq ($(NDS_BUILD_TYPE), debug_fld)
  COMPONENT_CC_DEFINES += XDEBUG_LAB_COMPILE_LEVEL
endif
