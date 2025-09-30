
COMPONENTS_DIR := ../../../
COMPONENT_NAME := hotplug_helper_tst_process
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
include src.mk

COMPONENT_OUTPUT_PATH := helper_libraries/hotplug_helper/test
COMPONENT_SOURCE_LIBRARIES := tools_cunit
COMPONENT_SOURCE_LIBRARIES += hotplug_helper

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS :=
COMPONENT_INCLUDE_PATHS += .
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/helper_libraries/hotplug_helper/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/tests/CUnit-2.0-2/CUnit/Headers

COMPONENT_CC_INHERITABLE_DEFINES :=
COMPONENT_CC_DEFINES :=
COMPONENT_CC_DEFINES += $(COMPONENT_CC_INHERITABLE_DEFINES)

NDS_USE_PLATFORM_LIB=YES
include $(NDS_ROOT)/process.mk
