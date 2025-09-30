COMPONENTS_DIR:=$(NDS_ROOT)/components

LIBRARY_INCLUDE_SOURCE_LIBRARIES:=YES

COMPONENT_NAME:=asm_process
include $(NDS_ROOT)/projects/$(NDS_BUILD_PROJECT)/build_options.mk
include src.mk

LIBRARY_INCLUDE_SOURCE_LIBRARIES:=YES

#COMPONENT_CC_DEFINES += ASM_PLAYLIST_FORBID_B2B_SPOTS

COMPONENT_SOURCE_LIBRARIES+=systemconfig
#COMPONENT_SOURCE_LIBRARIES+=systemcommon
COMPONENT_SOURCE_LIBRARIES+=systemutil
COMPONENT_SOURCE_LIBRARIES+=systemlocator
COMPONENT_SOURCE_LIBRARIES+=systemobject
COMPONENT_SOURCE_LIBRARIES+=diag_log 
COMPONENT_SOURCE_LIBRARIES+=systemtime
COMPONENT_SOURCE_LIBRARIES+=systemalarm
COMPONENT_SOURCE_LIBRARIES+=systemitc
COMPONENT_SOURCE_LIBRARIES+=systemstring
COMPONENT_SOURCE_LIBRARIES+=systemlang
COMPONENT_SOURCE_LIBRARIES+=memman
COMPONENT_SOURCE_LIBRARIES+=asm
COMPONENT_SOURCE_LIBRARIES+=tools_cunit
COMPONENT_SOURCE_LIBRARIES+=safeclib

COMPONENT_OUTPUT_PATH := media_services/asm/test/cunit/asm_process

#*********************************************************
# Include paths for this component
#*********************************************************
include $(COMPONENTS_DIR)/media_services/asm/src/dependencies.mk
COMPONENT_INCLUDE_PATHS += .
COMPONENT_INCLUDE_PATHS += ../include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/tests/CUnit-2.0-2/CUnit/Headers
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/asm/src/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/asm/src/asmlib_mgr/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/asm/src/asmlib_mgr/src/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/asm/src/signaling/src/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/asm/src/mpl/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/asm/src/wrapper/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/safeclib/inc

include $(NDS_ROOT)/process.mk

ifeq ($(NDS_LINK_GCOV), YES)
	LOCAL_PLATFORM_TOOLSET_LIBRARIES += -lgcov
endif