#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  makefile
#  Type of file :  makefile
#  Description  :
##############################################################################

COMPONENT_NAME:=panorama_test_process
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk

COMPONENT_C_FILES += main.c pan_bld_utils.c
COMPONENT_SOURCE_LIBRARIES:=panorama_agent_$(PAN_MK_MW)
COMPONENT_SOURCE_LIBRARIES+=panorama_test_common
ifneq ( ,$(filter FUSION_PANORAMA_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
COMPONENT_SOURCE_LIBRARIES+=xmlrpc
COMPONENT_SOURCE_LIBRARIES+=libxml2
COMPONENT_SOURCE_LIBRARIES+=panorama_test_$(PAN_MK_MW)

ifeq ($(NDS_PLATFORM),NDS_INTEL_X86_NATIVE)	
COMPONENT_SOURCE_LIBRARIES+=lnux_dbg_helper
endif
COMPONENT_SOURCE_LIBRARIES+=zlib
endif # FUSION_PANORAMA_SUPPORTED

COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/darwin_system_platform_components/panorama_agent/inc 
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/darwin_system_platform_components/panorama_agent/src/server/gen/export
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/darwin_system_platform_components/panorama_agent/src/server/gen
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/panorama_test/fusion
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/panorama_test/common
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/panorama_test/common/xmlrpc/xmlrpc/inc

COMPONENT_PROCESS_OPTIONS_ADD:= -lm 

ifneq (,$(findstring $(PAN_MK_MW), mha ios android native))
	COMPONENT_PROCESS_OPTIONS_ADD += -lcurl
ifeq ($(PAN_MK_MW), android)
	ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_NATIVE)
		COMPONENT_PROCESS_OPTIONS_ADD += -lcurl
	endif
endif
ifeq ($(PAN_MK_MW), ios)
	ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_MAC_01)
		#Add frameworks here 
		#COMPONENT_PROCESS_OPTIONS_ADD += -framework Foundation
	endif
endif

endif

COMPONENT_OUTPUT_PATH:=../processes/test_process

include $(NDS_ROOT)/process.mk

