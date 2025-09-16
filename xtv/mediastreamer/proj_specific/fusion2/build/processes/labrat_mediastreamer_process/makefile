#############################################################################
#  Copyright (c) 2006  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile information_services SIM library component C
#                  sources
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
#
##############################################################################
#
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component library
#  COMPONENT_INCLUDE_PATHS              Include path for headers used by this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#  COMPONENT_OUTPUT_PATH                Path where the library will be stored
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  NDS_BUILD_ROOT                       Build root directory
#  NDS_PLATFORM                         Platform name
#  NDS_ROOT                             Root directory
#
##############################################################################
COMPONENTS_DIR:=../../components
include src.mk

COMPONENT_OUTPUT_PATH = ../processes/labrat_mediastreamer_process
COMPONENT_NAME := labrat_mediastreamer_process

COMPONENT_SOURCE_LIBRARIES+=msm

COMPONENT_SOURCE_LIBRARIES += lrt_target_engine

ifeq ($(ENABLE_PVR), true)
COMPONENT_SOURCE_LIBRARIES+=xtt448_stub
COMPONENT_SOURCE_LIBRARIES+=verif_stub
COMPONENT_SOURCE_LIBRARIES+=osglue
COMPONENT_SOURCE_LIBRARIES+=xosglue #osglue uses xosglue
endif

ifeq ($(USE_CDL), true)
COMPONENT_SOURCE_LIBRARIES+=CDL
endif

# stubs
COMPONENT_SOURCE_LIBRARIES+=smp_stub

# dependant componennts 
COMPONENT_SOURCE_LIBRARIES+=systemstring
COMPONENT_SOURCE_LIBRARIES+=systemlang
COMPONENT_SOURCE_LIBRARIES+=systemobject
COMPONENT_SOURCE_LIBRARIES+=systemlocator
COMPONENT_SOURCE_LIBRARIES+=systemtime
COMPONENT_SOURCE_LIBRARIES+=systemutil
COMPONENT_SOURCE_LIBRARIES+=memman
COMPONENT_SOURCE_LIBRARIES+=systemconfig
COMPONENT_SOURCE_LIBRARIES+=diag_log
COMPONENT_SOURCE_LIBRARIES+=SSM_COMMON
COMPONENT_SOURCE_LIBRARIES+=SSM_CLIENT
COMPONENT_SOURCE_LIBRARIES+=IPC_CLIENT
#COMPONENT_SOURCE_LIBRARIES+=IPC_SERVER
COMPONENT_SOURCE_LIBRARIES+=f2_mdm_stub
COMPONENT_SOURCE_LIBRARIES+=f2_es_filter_proxy_stub

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=					\
	$(COMPONENTS_DIR)/tests/labrat/src/inc \
	$(COMPONENTS_DIR)/tests/labrat/src/host/native/inc \
	$(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc \
	$(COMPONENTS_DIR)/system_libraries/systemcommon/inc	\
	$(COMPONENTS_DIR)/system_libraries/systemobject/inc	\
	$(COMPONENTS_DIR)/system_libraries/systemstring/inc	\
	$(COMPONENTS_DIR)/system_libraries/systemlang/inc	\
	$(COMPONENTS_DIR)/system_libraries/systemlocator/inc	\
	$(COMPONENTS_DIR)/system_libraries/systemtime/inc	\
	$(COMPONENTS_DIR)/system_libraries/diag/inc		\
	$(COMPONENTS_DIR)/system_libraries/memman/inc		\
	$(COMPONENTS_DIR)/system_libraries/ipc/inc              \
	$(COMPONENTS_DIR)/media_services/msm/inc		\
	$(COMPONENTS_DIR)/media_services/msm/src/shared/inc	\
	$(COMPONENTS_DIR)/media_services/mcm/inc                \
	$(COMPONENTS_DIR)/media_services/msm/xtv_temp/inc       \
	$(COMPONENTS_DIR)/media_services/msm/xtv_temp/xtvser/inc \
	$(COMPONENTS_DIR)/media_services/mdm/inc \
	$(COMPONENTS_DIR)/media_services/msm/src/mediastreamer/inc 

COMPONENT_CC_DEFINES := _MSC_VER XTVSER_CONFIG_PLATFORM_PC

include $(COMPONENTS_DIR)/media_services/msm/src/msm_libraries.mk
include $(NDS_ROOT)/process.mk

ifeq ($(findstring BCM, $(NDS_PLATFORM)), BCM)
LOCAL_PLATFORM_LD += -Xlinker -static -static-libgcc
endif
