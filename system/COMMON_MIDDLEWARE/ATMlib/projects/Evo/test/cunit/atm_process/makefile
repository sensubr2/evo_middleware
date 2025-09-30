COMPONENTS_DIR:=$(NDS_ROOT)/components

LIBRARY_INCLUDE_SOURCE_LIBRARIES:=YES

COMPONENT_NAME:=atm_process
include $(NDS_ROOT)/projects/$(NDS_BUILD_PROJECT)/build_options.mk

ifneq ($(NDS_BUILD_TYPE),)
ifneq ($(NDS_BUILD_TYPE), release)
 COMPONENT_CC_DEFINES += ATM_CONFIG_DEBUG_ON
 #COMPONENT_CC_DEFINES += DPE_CONFIG_DEBUG_ON
endif
endif

include src.mk

LIBRARY_INCLUDE_SOURCE_LIBRARIES:=YES

COMPONENT_SOURCE_LIBRARIES+=safeclib
COMPONENT_SOURCE_LIBRARIES+=systemconfig
COMPONENT_SOURCE_LIBRARIES+=systemlang
COMPONENT_SOURCE_LIBRARIES+=systemstring
COMPONENT_SOURCE_LIBRARIES+=systemutil
COMPONENT_SOURCE_LIBRARIES+=systemlocator
COMPONENT_SOURCE_LIBRARIES+=diag_log 
COMPONENT_SOURCE_LIBRARIES+=systemtime
COMPONENT_SOURCE_LIBRARIES+=systemalarm
COMPONENT_SOURCE_LIBRARIES+=systemitc
COMPONENT_SOURCE_LIBRARIES+=memman
COMPONENT_SOURCE_LIBRARIES+=dbengine
COMPONENT_SOURCE_LIBRARIES+=pcat_common
COMPONENT_SOURCE_LIBRARIES+=pcat_server
COMPONENT_SOURCE_LIBRARIES+=IPC_CLIENT
COMPONENT_SOURCE_LIBRARIES+=IPC_SERVER
COMPONENT_SOURCE_LIBRARIES+=SSM_SERVER
COMPONENT_SOURCE_LIBRARIES+=SSM_CLIENT
COMPONENT_SOURCE_LIBRARIES+=SSM_COMMON
COMPONENT_SOURCE_LIBRARIES+=atm
COMPONENT_SOURCE_LIBRARIES+=upnp
COMPONENT_SOURCE_LIBRARIES+=tools_cunit

COMPONENT_OUTPUT_PATH := information_services/atm/test/cunit/atm_process

#*********************************************************
# Include paths for this component
COMPONENT_INCLUDE_PATHS += .
COMPONENT_INCLUDE_PATHS += ./inc
COMPONENT_INCLUDE_PATHS += ./src/atm_mpl_cat/inc
COMPONENT_INCLUDE_PATHS += ./src/atm_mpl_ps/inc
COMPONENT_INCLUDE_PATHS += ./src/atm_mpl_pm/inc
COMPONENT_INCLUDE_PATHS += ./src/atm_mpl_blacklist/inc
COMPONENT_INCLUDE_PATHS += ./src/atm_mpl_content/inc
COMPONENT_INCLUDE_PATHS += ./src/atm_mpl_profile_message/inc
COMPONENT_INCLUDE_PATHS += ./src/atm_mpl_diskman/inc
COMPONENT_INCLUDE_PATHS += ./src/atm_performance/inc
COMPONENT_INCLUDE_PATHS += ./hooks/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/atm/src/atmlib/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/atm/src/atmlib/dpg/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/atm/src/atmlib/atmlib_mpl_cat/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/atm/src/atmlib/carman/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/atm/src/atmlib/campman/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/atm/src/atmlib/wrapper/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/atm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/fdm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/pcat/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/dbengine/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/mhc/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/upnp/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/tests/CUnit-2.0-2/CUnit/Headers
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/darwin_platform_components/darwin_prefs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/security_services/vgv/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_resource_management/pdm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/darwin_system_platform_components/darwin_sbm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_resource_management/rmf/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/vrm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/msm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_resource_management/ssm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/ipc/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/darwin_platform_components/rnc/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/darwin_system_platform_components/darwin_uam/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/safeclib/inc

COMPONENT_PROCESS_OPTIONS_ADD := -lm -lpthread -static-libgcc -lstdc++ -lrt

include $(NDS_ROOT)/process.mk

ifeq ($(NDS_LINK_GCOV), YES)
	LOCAL_PLATFORM_TOOLSET_LIBRARIES += -lgcov
endif