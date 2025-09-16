# Copyright (c) NDS Limited 2006
#
# P R O P R I E T A R Y & C O N F I D E N T I A L
#
# The copyright of this code and related documentation together with
# any other associated intellectual property rights are vested in
# NDS Limited and may not be used except in accordance with the terms
# of the licence that you have entered into with NDS Limited.
# Use of this material without an express licence from NDS Limited
# shall be an infringement of copyright and any other intellectual
# property rights that may be incorporated with this material.

#
# The project level process makefile should include only components that are
# part of the middleware (below the DMS interface line) and all components above
# this should be part of the application level makefile.
#


# TODO: this should use the standard mechanisms
ifeq ($(NDS_BUILD_TYPE_DEFAULT),debug)
ifndef NDS_BUILD_TYPE
	cakernel_debug:=debug
endif
endif
ifeq ($(NDS_BUILD_TYPE),debug)
	cakernel_debug:=debug
endif
ifdef cakernel_debug
	COMPONENT_CC_DEFINES+=CARNG_SUPPORTED
	COMPONENT_CC_DEFINES+=CDI_DEBUG
	COMPONENT_CC_DEFINES+=DIAG_DEBUG
	COMPONENT_CC_DEFINES+=VGV_DEBUG
endif

COMPONENT_CC_DEFINES+=IPC_ENABLE_FIFO

COMPONENT_CC_OPTIONS_ADD+= -Werror
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/../integration/msl/config/temp_tagged_headers/temp
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/../integration/msl/inc/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/../integration/msl/src/mock/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/../integration/pca/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/../integration/pca/tagged_h_files
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/../integration/usm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/tests/labrat/src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/tests/labrat/src/target/engine
COMPONENT_INCLUDE_PATHS+=$(NDS_BUILD_ROOT)/labrat/gen/gen_out/

   COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/security_services/vgv/$(NDS_VGV_PROJECT)/carange
   COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/security_services/vgv/$(NDS_VGV_PROJECT)/inc

ifeq (FUSION_DRM_SUPPORTED, $(filter FUSION_DRM_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
   COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/security_services/vgv/$(NDS_VGV_PROJECT)/inc
endif

ifeq (FUSION_CA_NAGRA_SUPPORTED, $(filter FUSION_CA_NAGRA_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
   COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/security_services/nagra_ca_kernel/inc
   COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemitc/inc
endif

ifeq (FUSION_CA_CONAX_SUPPORTED, $(filter FUSION_CA_CONAX_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
   COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/security_services/conax_ca_kernel/inc
endif

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/memman/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemlocator/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemobject/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemstring/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemtime/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemstring/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemlang/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/diag/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemcommon/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemutil/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemalarm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemitc/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/infrastructure/ipc/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/camm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/mcm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/msm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/mdm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/../integration/dms/applications/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/../integration/msa/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/../integration/usm/inc



#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************
# CAKERNEL component dependencies
COMPONENT_SOURCE_LIBRARIES:=camm_util
COMPONENT_SOURCE_LIBRARIES+=camm_ipc_client
COMPONENT_SOURCE_LIBRARIES+=diag_log

ifeq (FUSION_CA_NAGRA_SUPPORTED, $(filter FUSION_CA_NAGRA_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
   COMPONENT_SOURCE_LIBRARIES+=nck
   COMPONENT_SOURCE_LIBRARIES+=ngc
   COMPONENT_SOURCE_LIBRARIES+=systemitc
   COMPONENT_SOURCE_LIBRARIES+=carange
endif


ifeq (FUSION_CA_CONAX_SUPPORTED, $(filter FUSION_CA_CONAX_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
   COMPONENT_SOURCE_LIBRARIES+=conax_ca_kernel
endif

# SIM Classic / SIM SQL
#MSL ifeq (SIM_USE_CLASSIC_OPTIMISED,$(findstring SIM_USE_CLASSIC_OPTIMISED,$(FUSION_PROFILE_DEFINES)))
#MSL COMPONENT_SOURCE_LIBRARIES+=sim_co_client_src
#MSL else
#MSL COMPONENT_SOURCE_LIBRARIES+=sim_client_fecm
#MSL COMPONENT_SOURCE_LIBRARIES+=sim_ipc_comms
#MSL COMPONENT_SOURCE_LIBRARIES+=sim_toolbox_src
#MSL COMPONENT_SOURCE_LIBRARIES+=sim_rrp_src
#MSL endif

COMPONENT_SOURCE_LIBRARIES+=diag_log
COMPONENT_SOURCE_LIBRARIES+=pdm_cli
COMPONENT_SOURCE_LIBRARIES+=IPC_CLIENT
COMPONENT_SOURCE_LIBRARIES+=IPC_SERVER
COMPONENT_SOURCE_LIBRARIES+=memman
COMPONENT_SOURCE_LIBRARIES+=SSM_CLIENT
COMPONENT_SOURCE_LIBRARIES+=SSM_COMMON
COMPONENT_SOURCE_LIBRARIES+=SYSINIT_CLIENT
COMPONENT_SOURCE_LIBRARIES+=systemutil
COMPONENT_SOURCE_LIBRARIES+=systemlocator
COMPONENT_SOURCE_LIBRARIES+=systemconfig
COMPONENT_SOURCE_LIBRARIES+=systemstring
COMPONENT_SOURCE_LIBRARIES+=systemlang
COMPONENT_SOURCE_LIBRARIES+=systemtime
COMPONENT_SOURCE_LIBRARIES+=systemalarm
COMPONENT_SOURCE_LIBRARIES+=systemitc
COMPONENT_SOURCE_LIBRARIES+=http
COMPONENT_SOURCE_LIBRARIES+=mock_sim_fecm
ifneq (,$(filter IP_SECURE_SOCKETS,$(FUSION_PROFILE_DEFINES)))
COMPONENT_SOURCE_LIBRARIES+=ssl
#MSL COMPONENT_SOURCE_LIBRARIES+=zlib
endif
COMPONENT_SOURCE_LIBRARIES+=ncm_client
COMPONENT_SOURCE_LIBRARIES+=systemobject
COMPONENT_SOURCE_LIBRARIES+=comms_modem_$(USE_MODEM)client

ifeq ($(findstring WITH_LABRAT,$(PROJECT_DEFINES)),WITH_LABRAT)
	COMPONENT_SOURCE_LIBRARIES+=lrt_target_engine$(LRT_PROC_NAME)
endif
