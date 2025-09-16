#*********************************************************
# Include paths for this component
#*********************************************************
ifeq ($(BUILD_SYSTEM), FUSION)
INCLUDE_DIR := file_system/xtvfs/test/cunit/src
COMPONENT_INCLUDE_PATHS+=$(XTVFS_COMPONENTS_DIR)/file_systems/fs_fos/export 
COMPONENT_INCLUDE_PATHS+=$(XTVFS_COMPONENTS_DIR)/file_systems/fs_fos/inc 
COMPONENT_INCLUDE_PATHS+=$(XTVFS_COMPONENTS_DIR)/file_systems/xtvfs/test/cunit/inc
COMPONENT_INCLUDE_PATHS+=$(XTVFS_COMPONENTS_DIR)/file_systems/xtvfs/inc
COMPONENT_INCLUDE_PATHS+=$(XTVFS_COMPONENTS_DIR)/file_systems/xtvfs/export
COMPONENT_INCLUDE_PATHS+=$(XTVFS_COMPONENTS_DIR)/file_systems/xtvfs/test/inc
COMPONENT_INCLUDE_PATHS+=$(XTVFS_COMPONENTS_DIR)/../../src/inc
COMPONENT_INCLUDE_PATHS += $(XTVFS_COMPONENTS_DIR)/file_systems/xtvfs/src/XtvfsFormat/inc
COMPONENT_INCLUDE_PATHS += $(XTVFS_COMPONENTS_DIR)/file_systems/xtvfs/src/platform/klnx/inc
else
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/tools/CUnit-2.1-0/CUnit/Headers
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/tools/CUnit-2.0-2/CUnit/Headers
COMPONENT_INCLUDE_PATHS += $(XTVFS_COMPONENTS_DIR)/xtvser/xdat/inc
ifeq ($(BUILD_SYSTEM), MOR)
COMPONENT_INCLUDE_PATHS += $(XTVFS_COMPONENTS_DIR)/xtvser/xtvfs/XtvfsFormat/inc
COMPONENT_INCLUDE_PATHS += $(XTVFS_COMPONENTS_DIR)/xtvser/xtvfs/platform/lnx/inc
else
COMPONENT_INCLUDE_PATHS += $(XTVFS_COMPONENTS_DIR)/xtvser/xtvfs/platform/ms/inc
endif
COMPONENT_INCLUDE_PATHS += $(XTVFS_COMPONENTS_DIR)/xtvser/xtvfs/export
COMPONENT_INCLUDE_PATHS += $(XTVFS_COMPONENTS_DIR)/xtvser/xtvfs/inc
COMPONENT_INCLUDE_PATHS += $(XTVFS_COMPONENTS_DIR)/xtvser/xtvfs/infrastructure/inc
COMPONENT_INCLUDE_PATHS += $(XTVFS_COMPONENTS_DIR)/xtvser/xtvfs/extmanager/inc
COMPONENT_INCLUDE_PATHS += $(XTVFS_COMPONENTS_DIR)/xtvser/xtvfs/test/test_support
COMPONENT_INCLUDE_PATHS += ./inc
COMPONENT_INCLUDE_PATHS += $(XTVFS_COMPONENTS_DIR)/xtvser/xdebug/inc
COMPONENT_INCLUDE_PATHS += $(XTVFS_COMPONENTS_DIR)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(XTVFS_COMPONENTS_DIR)/include
COMPONENT_INCLUDE_PATHS += $(XTVFS_COMPONENTS_DIR)/xtvser/test_tools/xtv_stubs/inc
COMPONENT_INCLUDE_PATHS += $(XTVFS_COMPONENTS_DIR)/xtvser/test_tools/xstubs_middleware/inc
COMPONENT_INCLUDE_PATHS += $(XTVFS_COMPONENTS_DIR)/xtvser/xtvfs/powermngr/inc
endif

ifneq ($(findstring XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY, $(PROJECT_DEFINES)),	XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY) 
	COMPONENT_CC_DEFINES += XTVFS_NO_IMPLEMENTATION_CONNECTION_MANAGER_AND_DRIVERS_STUBS
endif
	

$(warning COMPONENT_INCLUDE_PATHS = $(COMPONENT_INCLUDE_PATHS))
