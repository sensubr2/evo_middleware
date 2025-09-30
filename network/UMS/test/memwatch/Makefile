COMPONENTS_DIR:=../../../..
include src.mk
COMPONENT_NAME:=MEMWATCH
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk

COMPONENT_CC_DEFINES:=MEMWATCH

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/memman/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemcommon/inc
include $(NDS_ROOT)/library.mk
