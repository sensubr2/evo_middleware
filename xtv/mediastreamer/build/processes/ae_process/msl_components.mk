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
COMPONENT_INCLUDE_PATHS+=$(BUILD_OUTPUT_ROOT)/labrat/gen/gen_out
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/../integration/msl/inc


COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_platform_components/darwin_atg/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_platform_components/darwin_guide/inc
	
ifneq (HOME_NETWORK_PLANNER_CLIENT,$(findstring HOME_NETWORK_PLANNER_CLIENT,$(FUSION_PROFILE_DEFINES)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_platform_components/darwin_pcatp/inc
endif

ifeq (FUSION_PANORAMA_SUPPORTED,$(findstring FUSION_PANORAMA_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_system_platform_components/panorama_agent/inc
#/darwin_system_platform_components/panorama_agent/src/client
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_system_platform_components/darwin_sdpc/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_platform_components/darwin_player/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_platform_components/darwin_planner/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_platform_components/darwin_prefs/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_platform_components/darwin_vod/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_platform_components/darwin_ofs/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_platform_components/darwin_search/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_system_platform_components/darwin_spm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_system_platform_components/darwin_srm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_system_platform_components/darwin_rmfplugin/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_system_platform_components/darwin_sbm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_system_platform_components/darwin_dlm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_system_platform_components/darwin_rembook/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_system_platform_components/darwin_uam/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/ipc/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/diag/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/memman/inc


COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemcommon/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemtime/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemlocator/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemstring/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemlang/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemobject/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemalarm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemitc/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemutil/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemconfig/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/comms_services/ncm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/comms_services/dhcp/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/comms_services/pppd/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/comms_services/modem/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/comms_services/spc/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_resource_management/pdm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_resource_management/ssm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_resource_management/rmf/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/information_services/fdm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/information_services/fdm/mock/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/http/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/ssl/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/oigc/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/cmdc/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/rtsp/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/binxml/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/expat/inc


ifeq (FUSION_HOME_NETWORK_SUPPORTED,$(findstring FUSION_HOME_NETWORK_SUPPORTED,$(FUSION_PROFILE_DEFINES)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/xbmc_helper/inc
endif


ifeq (SIM_USE_CLASSIC_OPTIMISED,$(findstring SIM_USE_CLASSIC_OPTIMISED,$(FUSION_PROFILE_DEFINES)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/information_services/sim_co/inc
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/information_services/sim/inc
endif


ifneq (HOME_NETWORK_PLANNER_CLIENT,$(findstring HOME_NETWORK_PLANNER_CLIENT,$(FUSION_PROFILE_DEFINES)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/information_services/pcat/inc
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/platform_management/aem/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/media_services/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/media_services/mpm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/media_services/bem/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/media_services/vrm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/media_services/camm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/media_services/capproc/inc

#------------------------------------------------------------------------
#--------------- INCLUDE CTM --------------------------------------------
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/media_services/ctm/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/http/inc
#------------------------------------------------------------------------

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/presentation_services/gfx/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/presentation_services/cappres/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/media_services/capproc/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/presentation_services/win/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/freetype2/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/presentation_services/win/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/platform_management/aem/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/platform_management/win/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_system_platform_components/darwin_scm/inc

COMPONENT_INCLUDE_PATHS+=$(TEST_DIR)/inc

COMPONENT_INCLUDE_PATHS+=$(TEST_DIR)/mocks/guide/inc
COMPONENT_INCLUDE_PATHS+=$(TEST_DIR)/mocks/player/inc
COMPONENT_INCLUDE_PATHS+=$(TEST_DIR)/mocks/prefs/inc
COMPONENT_INCLUDE_PATHS+=$(TEST_DIR)/mocks/ofs/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/information_services/sdm/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/security_services/vgv/$(NDS_VGV_PROJECT)/inc
ifeq (FUSION_CA_NAGRA_SUPPORTED, $(filter FUSION_CA_NAGRA_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
   COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/security_services/nagra_ca_kernel/inc
endif

ifeq ($(findstring WITH_LABRAT,$(PROJECT_DEFINES)),WITH_LABRAT)
	COMPONENT_SOURCE_LIBRARIES+=lrt_target_engine$(LRT_PROC_NAME)
endif

#MSL ifeq (CAROUSEL_OTV,$(findstring CAROUSEL_OTV,$(FUSION_PROFILE_DEFINES)))
#MSL     COMPONENT_SOURCE_LIBRARIES+=fdm_api_optv
#MSL endif

ifeq (FUSION_HOME_NETWORK_SUPPORTED,$(findstring FUSION_HOME_NETWORK_SUPPORTED,$(FUSION_PROFILE_DEFINES)))
#MSL         COMPONENT_SOURCE_LIBRARIES+=darwin_scm_mscp
    COMPONENT_SOURCE_LIBRARIES+=SSM_CLIENT_UPNP
else
    COMPONENT_SOURCE_LIBRARIES+=SSM_CLIENT
endif

ifeq (FUSION_CA_NAGRA_SUPPORTED, $(filter FUSION_CA_NAGRA_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
    COMPONENT_SOURCE_LIBRARIES+=ngc
else
	COMPONENT_SOURCE_LIBRARIES+=pca_APP
endif

#MSL ifeq (FUSION_PANORAMA_SUPPORTED,$(filter FUSION_PANORAMA_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
#MSL COMPONENT_SOURCE_LIBRARIES+=panorama_agent_client
#MSL endif

COMPONENT_SOURCE_LIBRARIES+=IPC_CLIENT
#MSL COMPONENT_SOURCE_LIBRARIES+=binxml
COMPONENT_SOURCE_LIBRARIES+=IPC_SERVER
#MSL COMPONENT_SOURCE_LIBRARIES+=OFS
COMPONENT_SOURCE_LIBRARIES+=SSM_COMMON
COMPONENT_SOURCE_LIBRARIES+=SYSINIT_CLIENT
#MSL COMPONENT_SOURCE_LIBRARIES+=aem
#MSL COMPONENT_SOURCE_LIBRARIES+=cappres
#MSL COMPONENT_SOURCE_LIBRARIES+=comms_modem_$(USE_MODEM)client
#MSL COMPONENT_SOURCE_LIBRARIES+=ctm_client
#MSL COMPONENT_SOURCE_LIBRARIES+=darwin_atg
#MSL COMPONENT_SOURCE_LIBRARIES+=darwin_search

#MSL COMPONENT_SOURCE_LIBRARIES+=darwin_dlm_client
#MSL COMPONENT_SOURCE_LIBRARIES+=darwin_guide_src

#MSL ifneq (HOME_NETWORK_PLANNER_CLIENT,$(findstring HOME_NETWORK_PLANNER_CLIENT,$(FUSION_PROFILE_DEFINES)))
#MSL COMPONENT_SOURCE_LIBRARIES+=darwin_pcatp
#MSL endif

#MSL COMPONENT_SOURCE_LIBRARIES+=sdpclib_client
#MSL COMPONENT_SOURCE_LIBRARIES+=sdpclib_common
#MSL COMPONENT_SOURCE_LIBRARIES+=darwin_planner_src
#MSL COMPONENT_SOURCE_LIBRARIES+=darwin_player_src
#MSL COMPONENT_SOURCE_LIBRARIES+=darwin_prefs_cli
#MSL COMPONENT_SOURCE_LIBRARIES+=darwin_sbm_client
#MSL COMPONENT_SOURCE_LIBRARIES+=darwin_uam_client
#MSL COMPONENT_SOURCE_LIBRARIES+= darwin_uam_utils
#MSL COMPONENT_SOURCE_LIBRARIES+= darwin_uam_dcm
COMPONENT_SOURCE_LIBRARIES+=diag_log
#MSL COMPONENT_SOURCE_LIBRARIES+=diag_config
#MSL COMPONENT_SOURCE_LIBRARIES+=expat
#MSL COMPONENT_SOURCE_LIBRARIES+=fdm_fs
#MSL COMPONENT_SOURCE_LIBRARIES+=freetype2
#MSL COMPONENT_SOURCE_LIBRARIES+=gfx
#MSL COMPONENT_SOURCE_LIBRARIES+=http
#MSL COMPONENT_SOURCE_LIBRARIES+=ssl
#MSL COMPONENT_SOURCE_LIBRARIES+=cmdc
#MSL COMPONENT_SOURCE_LIBRARIES+=rtsp_api
COMPONENT_SOURCE_LIBRARIES+=memman
#MSL COMPONENT_SOURCE_LIBRARIES+=ms_bem_client_src
#MSL COMPONENT_SOURCE_LIBRARIES+=ms_capproc_client_src
#MSL COMPONENT_SOURCE_LIBRARIES+=ms_mpm_client_src
#MSL COMPONENT_SOURCE_LIBRARIES+=ncm_client
#MSL COMPONENT_SOURCE_LIBRARIES+=oigc
#MSL ifeq (FUSION_HOME_NETWORK_SUPPORTED,$(findstring FUSION_HOME_NETWORK_SUPPORTED,$(FUSION_PROFILE_DEFINES)))
#MSL COMPONENT_SOURCE_LIBRARIES+=xbmc_helper
#MSL endif
#MSL 
#MSL ifneq (HOME_NETWORK_PLANNER_CLIENT,$(findstring HOME_NETWORK_PLANNER_CLIENT,$(FUSION_PROFILE_DEFINES)))
#MSL COMPONENT_SOURCE_LIBRARIES+=pcat_client
#MSL COMPONENT_SOURCE_LIBRARIES+=pcat_common
#MSL endif

COMPONENT_SOURCE_LIBRARIES+=pdm_cli
#MSL COMPONENT_SOURCE_LIBRARIES+=rmf_client
#MSL ifeq (SIM_USE_CLASSIC_OPTIMISED,$(findstring SIM_USE_CLASSIC_OPTIMISED,$(FUSION_PROFILE_DEFINES)))
#MSL     COMPONENT_SOURCE_LIBRARIES+=sim_co_client_src
#MSL else
#MSL     COMPONENT_SOURCE_LIBRARIES+=sim_client_si
#MSL endif
#MSL COMPONENT_SOURCE_LIBRARIES+=spc_client
#MSL COMPONENT_SOURCE_LIBRARIES+=spm_client
COMPONENT_SOURCE_LIBRARIES+=systemalarm
COMPONENT_SOURCE_LIBRARIES+=systemconfig
COMPONENT_SOURCE_LIBRARIES+=systemitc
COMPONENT_SOURCE_LIBRARIES+=systemlang
COMPONENT_SOURCE_LIBRARIES+=systemlocator
COMPONENT_SOURCE_LIBRARIES+=systemobject
COMPONENT_SOURCE_LIBRARIES+=systemstring
COMPONENT_SOURCE_LIBRARIES+=systemtime
COMPONENT_SOURCE_LIBRARIES+=systemutil
#MSL COMPONENT_SOURCE_LIBRARIES+=vrm_client
#MSL COMPONENT_SOURCE_LIBRARIES+=zlib
#MSL ifeq (WIFI_SUPPORTED,$(findstring WIFI_SUPPORTED,$(FUSION_PROFILE_DEFINES)))
#MSL     COMPONENT_SOURCE_LIBRARIES+=wlm_client
#MSL     COMPONENT_SOURCE_LIBRARIES+=wlm_common
#MSL endif
#MSL COMPONENT_SOURCE_LIBRARIES+=camm
#MSL COMPONENT_SOURCE_LIBRARIES+=camm_rpc_client
#MSL ifeq (FUSION_CA_NAGRA_SUPPORTED, $(filter FUSION_CA_NAGRA_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
#MSL     COMPONENT_SOURCE_LIBRARIES+=ngc
#MSL endif
#MSL ifeq (HOME_NETWORK_SHARED_PLANNER_CLIENT,$(findstring HOME_NETWORK_SHARED_PLANNER_CLIENT,$(FUSION_PROFILE_DEFINES)))
#MSL     COMPONENT_SOURCE_LIBRARIES+=darwin_scm_client
#MSL endif
