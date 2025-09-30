#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#  Common makefile definitions to be used throughout 'gen' code
##############################################################################

ifeq ($(FORCE_ALL_GCOV),YES)
	COMPONENT_LINT_C_FILES = $(COMPONENT_C_FILES)
	COMPONENT_GCOV_C_FILES = $(COMPONENT_C_FILES)
endif

ifeq ($(NDS_PLATFORM),$(findstring $(NDS_PLATFORM), NDS_APPLE_ARM7_IOS_01 NDS_INTEL_X86_MAC_01 NDS_APPLE_X86_IOS_SIM_01))
	PAN_MK_MW := ios
	PAN_MK_PROJ := tvc
	USE_WERROR=no
else
ifneq ($(NDS_BUILD_SYSTEM), EVOLUTION)
	# for Fusion compatbility default proj is UPC
	PAN_MK_PROJ := upc
endif
endif

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
	export PAN_PATH :=PANORAMA_AGENT/src/server
else # Fusion build system
	export PAN_PATH := darwin_system_platform_components/panorama_agent/src/server
endif

#include $(COMPONENTS_DIR)/darwin_system_platform_components/panorama_agent/src/server/proj/$(PAN_MK_PROJ)/pan_cfg.mk
include $(COMPONENTS_DIR)/$(PAN_PATH)/proj/$(PAN_MK_PROJ)/pan_cfg.mk
include $(COMPONENTS_DIR)/$(PAN_PATH)/$(PAN_MK_MW)/pan_mw_cfg.mk
export PAN_GEN_PATH := $(PAN_PATH)/gen

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(PAN_GEN_PATH)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(PAN_GEN_PATH)/rpa
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(PAN_GEN_PATH)/rpa/snmp
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(PAN_GEN_PATH)/export

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION) # Evolution build tree
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/hdi4/INC
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/api_4_0/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/cmcf_evolution/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/core_4_0/zlib/code
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/EXPAT/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/mhc_http_wrapper/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/mhc_http_wrapper/inc/src/http/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/mhc_http_wrapper/inc/src/lib/curl/curl_v7_21_3/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/mhc_http_wrapper/inc/src/lib/upset/inc/upset
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/notification_services/RNC/inc
else # Fusion build tree
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/dbengine/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemcommon/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemalarm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemstring/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemtime/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemlang/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/ipc/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/memman/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/diag/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemutil/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/zlib/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/httpserver/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/darwin_system_platform_components/rnc/evo
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/darwin_system_platform_components/rnc/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemitc/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemconfig/inc
endif # Fusion/Evolution build-tree's system libs

#needed for panos.h to include the right (mw)_panos.h in the generic code.
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(PAN_PATH)/$(PAN_MK_MW)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(PAN_PATH)/proj/$(PAN_MK_PROJ)

#adding path for Jungo's code for the sake of project specific RPC 
TR069_PATH := $(COMPONENTS_DIR)/$(PAN_GEN_PATH)/rpa/tr-069/
COMPONENT_INCLUDE_PATHS += $(TR069_PATH)/
COMPONENT_INCLUDE_PATHS += $(TR069_PATH)/protocol/
COMPONENT_INCLUDE_PATHS += $(TR069_PATH)/protocol/dslhome
COMPONENT_INCLUDE_PATHS += $(TR069_PATH)/protocol/dslhome/main
COMPONENT_INCLUDE_PATHS += $(TR069_PATH)/protocol/include
COMPONENT_INCLUDE_PATHS += $(TR069_PATH)/protocol/main
COMPONENT_INCLUDE_PATHS += $(TR069_PATH)/protocol/util

COMPONENT_CC_INHERITABLE_DEFINES += $(PAN_MK_CC_DEFINES)
ifneq ($(PAN_MK_CFG_CNR_LIB), none)
COMPONENT_CC_DEFINES += PAN_CFG_HTTP_CNR
endif #PAN_MK_CFG_CNR_LIB

ifeq ($(PAN_AMS_DS), YES)
COMPONENT_CC_DEFINES += PAN_CFG_AMS_DS
endif #PAN_AMS_DS

ifeq ($(PAN_DB_DS), YES)
COMPONENT_CC_DEFINES += PAN_CFG_DB_DS
endif #PAN_DB_DS

ifeq ($(PAN_TRACKER_VOD_STATS), YES)
COMPONENT_CC_DEFINES += PAN_CFG_PAN_TRACKER_VOD_STATS
endif #PAN_TRACKER_VOD_STATS

ifeq ($(PAN_TRACKER_SDV_FAILURE), YES)
COMPONENT_CC_DEFINES += PAN_CFG_PAN_TRACKER_SDV_FAILURE
endif #PAN_TRACKER_SDV_FAILURE


ifeq ($(PAN_MK_MW), fusion)
else
	COMPONENT_CC_DEFINES+=LINT_ERRORS_ONLY=
	COMPONENT_CC_DEFINES+=LINT_RESTORE=
endif

include $(COMPONENTS_DIR)/$(PAN_PATH)/$(PAN_MK_MW)/pan_mw_cfg.mk



ifeq ($(USE_WERROR), yes)
#	COMPONENT_CC_OPTIONS_ADD += -Werror
endif

ifeq ($(PAN_MK_CFG_LEGACY_RPC),yes)
	COMPONENT_CC_DEFINES+=PAN_LEGACY_RPC
endif

COMPONENT_CC_INHERITABLE_DEFINES += $(PAN_MK_OS_OPTIONS)
COMPONENT_CC_DEFINES += $(COMPONENT_CC_INHERITABLE_DEFINES)
###################
# End of makefile #
###################


