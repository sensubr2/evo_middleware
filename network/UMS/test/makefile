COMPONENTS_DIR:=../../..

COMPONENT_OUTPUT_PATH:=common_middleware/test
COMPONENT_NAME:=ums_test
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk

COMPONENT_SOURCE_LIBRARIES+=ums

COMPONENT_SOURCE_LIBRARIES+=ums_test_cmp
COMPONENT_SOURCE_LIBRARIES+=ums_test_mod

ifneq ($(NDS_PLATFORM), p_int_x86_cygwin_cunit)
COMPONENT_SOURCE_LIBRARIES+=tools_cunit
endif

ifeq ($(USE_MEMWATCH), YES)
COMPONENT_SOURCE_LIBRARIES+=MEMWATCH
endif

COMPONENT_SOURCE_LIBRARIES+=diag_log

COMPONENT_SOURCE_LIBRARIES+=mock_ixml

COMPONENT_SOURCE_LIBRARIES+=systemutil
COMPONENT_SOURCE_LIBRARIES+=systemconfig
COMPONENT_SOURCE_LIBRARIES+=memman
COMPONENT_SOURCE_LIBRARIES+=systemitc
COMPONENT_SOURCE_LIBRARIES+=systemstring
COMPONENT_SOURCE_LIBRARIES+=systemlang
COMPONENT_SOURCE_LIBRARIES+=systemalarm
COMPONENT_SOURCE_LIBRARIES+=systemtime
COMPONENT_SOURCE_LIBRARIES+=systemlocator

include ixml_rename.mk

include src.mk

include pp_options.mk

include $(NDS_ROOT)/process.mk
