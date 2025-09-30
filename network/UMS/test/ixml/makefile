COMPONENT_NAME:=mock_ixml
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
include src.mk
NDS_CODE_ORIGIN=UK

COMPONENT_CC_DEFINES:=
#COMPONENT_CC_DEFINES += malloc=osport_malloc
#COMPONENT_CC_DEFINES += realloc=osport_realloc
#COMPONENT_CC_DEFINES += calloc=osport_callc
#COMPONENT_CC_DEFINES += free=osport_free
#COMPONENT_CC_DEFINES += strdup=osport_strdup

include ../ixml_rename.mk

COMPONENT_SOURCE_LIBRARIES:=

COMPONENT_INCLUDE_PATHS:=inc

OLD_PROJECT_DEFINES:=$(PROJECT_DEFINES)
override PROJECT_DEFINES:=$(filter-out DEBUG,$(PROJECT_DEFINES))

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk
override PROJECT_DEFINES:=$(OLD_PROJECT_DEFINES)
