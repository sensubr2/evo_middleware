COMPONENTS_DIR:=../../../..

include libraries.mk

COMPONENT_NAME:=ums

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk

NDS_CODE_ORIGIN=UK

COMPONENT_SOURCE_LIBRARIES:= ums_common

ifneq (,$(filter UMS_PRJ_USE_CDS, $(UMS_BUILD_OPT) $(PROJECT_DEFINES)))
COMPONENT_SOURCE_LIBRARIES+=ums_cds
endif

ifneq (,$(filter UMS_PRJ_USE_SRS, $(UMS_BUILD_OPT) $(PROJECT_DEFINES)))
COMPONENT_SOURCE_LIBRARIES+=ums_srs
endif
