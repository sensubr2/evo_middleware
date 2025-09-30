# Set the preprocessor options for UMS test harness module tests
#
# i.e. #defines, and include paths

ifeq ($(USE_MEMWATCH),YES)
COMPONENT_CC_DEFINES+=MEMWATCH UMS_MEMWATCH
endif

# Note CUnit and system library include paths are added in projects/fusion2/build_options.mk
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/common_middleware/ums/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/common_middleware/ums/test/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/common_middleware/ums/test/ixml/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/common_middleware/ums/test/xmldiff/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_resource_management/ssm/inc

ifeq ($(USE_MEMWATCH), YES)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/common_middleware/ums/test/memwatch
endif

# Allow access to the source inc directories
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/common_middleware/ums/src/inc

ifneq (,$(filter UMS_PRJ_USE_CDS, $(PROJECT_DEFINES)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/common_middleware/ums/src/cds/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/common_middleware/ums/src/cds/core
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/common_middleware/ums/src/cds/scp
endif

ifneq (,$(filter UMS_PRJ_USE_SRS, $(PROJECT_DEFINES)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/common_middleware/ums/src/srs/core
endif