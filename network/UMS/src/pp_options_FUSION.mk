# Set common preprocessor options for UMS

# In non-release builds, include all code.
# In release builds exclude code that isn't actually used. This
# reduces code size and also improves coverage statistics in CI.
ifeq (release,$(NDS_BUILD_TYPE_$(COMPONENT_NAME)))
COMPONENT_CC_DEFINES+=COMPILE_UNUSED=0
else
COMPONENT_CC_DEFINES+=COMPILE_UNUSED=1
endif

ifeq ($(USE_MEMWATCH),YES)
COMPONENT_CC_DEFINES+=MEMWATCH UMS_MEMWATCH
endif


# Note system library include paths are added in projects/fusion2/build_options.mk
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/common_middleware/ums/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/common_middleware/ums/src/inc


COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_resource_management/ssm/inc

ifeq ($(USE_MEMWATCH), YES)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/common_middleware/ums/test/memwatch
endif