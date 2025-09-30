# Set the preprocessor options for DARWIN_UMS test harness component tests
#
# i.e. #defines, and include paths

ifeq ($(USE_MEMWATCH),YES)
COMPONENT_CC_DEFINES+=MEMWATCH UMS_MEMWATCH
endif

# Note CUnit and system library include paths are added in projects/fusion2/build_options.mk
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/common_middleware/ums/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/common_middleware/ums/src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/common_middleware/ums/test/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/common_middleware/ums/test/ixml/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/common_middleware/ums/test/xmldiff/inc

ifeq ($(USE_MEMWATCH), YES)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/common_middleware/ums/test/memwatch
endif

ifneq ($(NDS_LINT), )
# Various test directories so include files can be located for lint builds.
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/common_middleware/ums/test/component/get_version
endif
