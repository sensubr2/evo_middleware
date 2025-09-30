
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
-include $(NDS_ROOT)/projects/$(CUSTOMER)/defines.mk

COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_ums)

include libraries.mk

COMPONENT_NAME:=ums

COMPONENT_SOURCE_LIBRARIES:= ums_common
COMPONENT_SOURCE_LIBRARIES+=ums_cds
COMPONENT_SOURCE_LIBRARIES+=ums_srs


