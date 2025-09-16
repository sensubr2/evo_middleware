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

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/media_services/msm/src/shared/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/media_services/msm/src/mediastreamer/inc/

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/../integration/msl/config/temp_tagged_headers/temp
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/../integration/msl/inc/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/../integration/dms_stubs/inc/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/../integration/msl/src/mock/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/../integration/pca/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/../integration/pca/tagged_h_files
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/../integration/usm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/../integration/python/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/tests/labrat/src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/tests/labrat/src/target/engine
COMPONENT_INCLUDE_PATHS+=$(NDS_BUILD_ROOT)/labrat/gen/gen_out/
ifeq ($(findstring MS_CUNIT,$(PROJECT_DEFINES)),MS_CUNIT)
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/media_services/msm/src/mediastreamer/tests/cunit/inc
endif
ifeq ($(findstring MS_CUNIT,$(PROJECT_DEFINES)),MS_CUNIT)
	COMPONENT_CC_DEFINES+=MS_CUNIT_ENABLED
endif
# COMPONENT_SOURCE_LIBRARIES+=usm_sl_notify
# COMPONENT_SOURCE_LIBRARIES+=usm_sl_os_posix
# COMPONENT_SOURCE_LIBRARIES+=usm_sl_time
# COMPONENT_SOURCE_LIBRARIES+=qos
# COMPONENT_SOURCE_LIBRARIES+=dms_stubs
# COMPONENT_SOURCE_LIBRARIES+=msl_srv
# COMPONENT_SOURCE_LIBRARIES+=ms_mpm_client_src
# COMPONENT_SOURCE_LIBRARIES+=mock_fdm
# COMPONENT_SOURCE_LIBRARIES+=mock_sdm
# COMPONENT_SOURCE_LIBRARIES+=mock_sim #Hadar

ifeq (FUSION_HOME_NETWORK_SUPPORTED,$(findstring FUSION_HOME_NETWORK_SUPPORTED,$(FUSION_PROFILE_DEFINES)))
# Replaced by real NCM
# 	COMPONENT_SOURCE_LIBRARIES+=mock_ncm

#	COMPONENT_SOURCE_LIBRARIES+=mock_scm #Hadar
endif
ifeq (HOME_NETWORK_HORIZONTAL_CONTENT_CLIENT,$(findstring HOME_NETWORK_HORIZONTAL_CONTENT_CLIENT,$(FUSION_PROFILE_DEFINES)))
#	COMPONENT_SOURCE_LIBRARIES+=mock_scm #Hadar
endif
ifneq (,$(findstring FUSION_DYNAMIC_TSA_SUPPORTED,$(FUSION_PROFILE_DEFINES)))
#	COMPONENT_SOURCE_LIBRARIES+=mock_atm #Hadar
endif
ifeq ($(findstring WITH_LABRAT,$(PROJECT_DEFINES)),WITH_LABRAT)
#	COMPONENT_SOURCE_LIBRARIES+=lrt_target_engine$(LRT_PROC_NAME) #Hadar
endif
ifeq ($(findstring MSL_PYTHON,$(PROJECT_DEFINES)),MSL_PYTHON)
#	COMPONENT_SOURCE_LIBRARIES+=msl_python #Hadar
endif

ifneq (,$(findstring MSL_INTERACTIVE, $(PROJECT_DEFINES)))
#	COMPONENT_SOURCE_LIBRARIES+=msl_interactive #Hadar
endif
# Need to include the below stuff for supporting Media Streamer testing environment.
ifeq ($(findstring MS_CUNIT,$(PROJECT_DEFINES)),MS_CUNIT)
	#COMPONENT_SOURCE_LIBRARIES+=ms_cunit
	#COMPONENT_SOURCE_LIBRARIES+=ms_test_fusion
	#COMPONENT_SOURCE_LIBRARIES+=tools_cunit #Hadar
endif

ifeq (FUSION_CA_NAGRA_SUPPORTED, $(filter FUSION_CA_NAGRA_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
#	COMPONENT_SOURCE_LIBRARIES+=ngc #Hadar
endif

ifeq (FUSION_CA_NAGRA_SUPPORTED, $(filter FUSION_CA_NAGRA_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
	COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/security_services/nagra_ca_kernel/inc
endif




ifeq (FUSION_PANORAMA_SUPPORTED,$(filter FUSION_PANORAMA_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_system_platform_components/panorama_agent/inc/
	#/darwin_system_platform_components/panorama_agent/src/server/
endif


COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_platform_components/darwin_prefs/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_system_platform_components/darwin_dlm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_system_platform_components/darwin_uam/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_system_platform_components/darwin_rmfplugin/inc
ifneq (HOME_NETWORK_PLANNER_CLIENT,$(filter HOME_NETWORK_PLANNER_CLIENT, $(FUSION_PROFILE_DEFINES)))
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_system_platform_components/darwin_sbm/inc
endif
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_system_platform_components/darwin_spm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_system_platform_components/darwin_srm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_system_platform_components/rnc/inc
ifneq (HOME_NETWORK_PLANNER_CLIENT,$(filter HOME_NETWORK_PLANNER_CLIENT, $(FUSION_PROFILE_DEFINES)))
	ifeq (FUSION_CA_VIDEOGUARD_SUPPORTED,$(filter FUSION_CA_VIDEOGUARD_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_system_platform_components/darwin_rembook/inc
endif
ifeq (FUSION_DRM_SUPPORTED,$(filter FUSION_DRM_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_system_platform_components/darwin_rembook/inc
endif
endif
ifeq (FUSION_HOME_NETWORK_SUPPORTED,$(findstring FUSION_HOME_NETWORK_SUPPORTED,$(FUSION_PROFILE_DEFINES)))
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_system_platform_components/darwin_scm/inc
endif
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/media_services/bem/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/media_services/camm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/media_services/capproc/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/media_services/ctm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/media_services/fem/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/media_services/mcm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/media_services/mpm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/media_services/msm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/media_services/mdm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/media_services/vrm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/information_services/fdm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/information_services/pcat/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_platform_components/darwin_pcatp/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/information_services/psched/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/information_services/dbengine/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/information_services/sfm/inc
ifeq (SIM_USE_CLASSIC_OPTIMISED,$(findstring SIM_USE_CLASSIC_OPTIMISED,$(FUSION_PROFILE_DEFINES)))
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/information_services/sim_co/inc
else
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/information_services/sim/inc
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/comms_services/spc/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/information_services/sdm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_resource_management/pdm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_resource_management/rmf/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_resource_management/ssm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/zlib/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/http/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/cmdc/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/expat/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/httpserver/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/darwin_system_platform_components/darwin_sdpc/inc
ifeq (FUSION_HOME_NETWORK_SUPPORTED,$(findstring FUSION_HOME_NETWORK_SUPPORTED,$(FUSION_PROFILE_DEFINES)))
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/xbmc_helper/inc
endif
ifeq (HOME_NETWORK_HORIZINAL_CONTENT_CLIENT,$(findstring HOME_NETWORK_HORIZINAL_CONTENT_CLIENT,$(FUSION_PROFILE_DEFINES)))
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/avcu/inc
endif
ifeq (HOME_NETWORK_ABR_STREAMING,$(findstring HOME_NETWORK_ABR_STREAMING,$(FUSION_PROFILE_DEFINES)))
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_abr)
endif

ifeq (HOME_NETWORK_MS_SMOOTH_STREAMING,$(findstring HOME_NETWORK_MS_SMOOTH_STREAMING,$(FUSION_PROFILE_DEFINES)))
    COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_abr)
endif

ifeq (IP_SECURE_SOCKETS,$(findstring IP_SECURE_SOCKETS,$(FUSION_PROFILE_DEFINES)))
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/ssl/inc
endif

ifeq (WLM_SUPPORTED,$(findstring WLM_SUPPORTED,$(FUSION_PROFILE_DEFINES)))
    COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/comms_services/wlm/inc
endif
ifeq (FUSION_DYNAMIC_TSA_SUPPORTED,$(findstring FUSION_DYNAMIC_TSA_SUPPORTED,$(FUSION_PROFILE_DEFINES)))
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/information_services/atm/inc
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/media_services/asm/inc
endif

ifeq (FUSION_CA_NAGRA_SUPPORTED, $(filter FUSION_CA_NAGRA_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
	COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/security_services/nagra_ca_kernel/inc
endif

ifeq (FUSION_PANORAMA_SUPPORTED,$(filter FUSION_PANORAMA_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
	#MSL COMPONENT_SOURCE_LIBRARIES+=panorama_agent_server
endif

#MSL COMPONENT_SOURCE_LIBRARIES+=binxml
#MSL COMPONENT_SOURCE_LIBRARIES+=spm_server
#MSL COMPONENT_SOURCE_LIBRARIES+=spc_server
#MSL COMPONENT_SOURCE_LIBRARIES+=spc_client
#MSL COMPONENT_SOURCE_LIBRARIES+=spc_common
#MSL COMPONENT_SOURCE_LIBRARIES+=spm_client
#MSL COMPONENT_SOURCE_LIBRARIES+=darwin_prefs_srv
#MSL COMPONENT_SOURCE_LIBRARIES+=darwin_srm
#MSL COMPONENT_SOURCE_LIBRARIES+=darwin_uam_server
#MSL COMPONENT_SOURCE_LIBRARIES+=darwin_uam
#MSL COMPONENT_SOURCE_LIBRARIES+=darwin_pcatp
#MSL COMPONENT_SOURCE_LIBRARIES+=darwin_sdpc
ifeq (FUSION_HOME_NETWORK_SUPPORTED,$(findstring FUSION_HOME_NETWORK_SUPPORTED,$(FUSION_PROFILE_DEFINES)))
	#MSL COMPONENT_SOURCE_LIBRARIES+=xbmc_helper
endif

ifneq (HOME_NETWORK_PLANNER_CLIENT,$(filter HOME_NETWORK_PLANNER_CLIENT, $(FUSION_PROFILE_DEFINES)))
	#MSL COMPONENT_SOURCE_LIBRARIES+=darwin_sbm_server
	#MSL COMPONENT_SOURCE_LIBRARIES+=darwin_sbm_client
endif

ifneq (HOME_NETWORK_PLANNER_CLIENT,$(filter HOME_NETWORK_PLANNER_CLIENT, $(FUSION_PROFILE_DEFINES)))
	ifeq (FUSION_CA_VIDEOGUARD_SUPPORTED,$(filter FUSION_CA_VIDEOGUARD_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
	#MSL COMPONENT_SOURCE_LIBRARIES+=darwin_rembook
endif
ifeq (FUSION_DRM_SUPPORTED,$(filter FUSION_DRM_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
	#MSL COMPONENT_SOURCE_LIBRARIES+=darwin_rembook
endif
endif

#COMPONENT_SOURCE_LIBRARIES+=ncm_client #Hadar
#COMPONENT_SOURCE_LIBRARIES+=http #Hadar
#MSL COMPONENT_SOURCE_LIBRARIES+=expat
#COMPONENT_SOURCE_LIBRARIES+=httpserver #Hadar

ifeq (FUSION_CA_NAGRA_SUPPORTED, $(filter FUSION_CA_NAGRA_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
	#COMPONENT_SOURCE_LIBRARIES+=ngc #Hadar
endif

ifeq (IP_SECURE_SOCKETS,$(findstring IP_SECURE_SOCKETS,$(FUSION_PROFILE_DEFINES)))
#	COMPONENT_SOURCE_LIBRARIES+=ssl #Hadar
endif

ifeq (WIFI_SUPPORTED,$(findstring WIFI_SUPPORTED,$(FUSION_PROFILE_DEFINES)))
	#MSL     COMPONENT_SOURCE_LIBRARIES+=wlm_server
	#MSL     COMPONENT_SOURCE_LIBRARIES+=wlm_common
endif
#MSL COMPONENT_SOURCE_LIBRARIES+=fdm_svr
#MSL COMPONENT_SOURCE_LIBRARIES+=fdm_fs

#COMPONENT_SOURCE_LIBRARIES+=IPC_CLIENT
#COMPONENT_SOURCE_LIBRARIES+=SYSINIT_CLIENT
#COMPONENT_SOURCE_LIBRARIES+=SSM_CLIENT
#COMPONENT_SOURCE_LIBRARIES+=SSM_COMMON
#COMPONENT_SOURCE_LIBRARIES+=SSM_SERVER
#COMPONENT_SOURCE_LIBRARIES+=IPC_SERVER
#COMPONENT_SOURCE_LIBRARIES+=diag_log
#COMPONENT_SOURCE_LIBRARIES+=memman #Hadar

#MSL COMPONENT_SOURCE_LIBRARIES+=cmdc

#COMPONENT_SOURCE_LIBRARIES+=zlib
#COMPONENT_SOURCE_LIBRARIES+=sfm #Hadar

#MSL COMPONENT_SOURCE_LIBRARIES+=is_sdm
#MSL COMPONENT_SOURCE_LIBRARIES+=rmf_client
#MSL COMPONENT_SOURCE_LIBRARIES+=rmf_server
#MSL COMPONENT_SOURCE_LIBRARIES+=rmfplugin
#MSL COMPONENT_SOURCE_LIBRARIES+=vrm_server
#MSL COMPONENT_SOURCE_LIBRARIES+=pcat_common
#MSL COMPONENT_SOURCE_LIBRARIES+=pcat_server
#MSL COMPONENT_SOURCE_LIBRARIES+=psched

#COMPONENT_SOURCE_LIBRARIES+=camm
#COMPONENT_SOURCE_LIBRARIES+=camm_ipc_server
#COMPONENT_SOURCE_LIBRARIES+=camm_rpc_server #Hadar

#MSL COMPONENT_SOURCE_LIBRARIES+=camm_rpc_client

# COMPONENT_SOURCE_LIBRARIES+=ms_mcm_src
# COMPONENT_SOURCE_LIBRARIES+=ms_mdm_src
# COMPONENT_SOURCE_LIBRARIES+=ms_mpm_src
# COMPONENT_SOURCE_LIBRARIES+=ms_bem_server_src
# COMPONENT_SOURCE_LIBRARIES+=ms_fem_src #Hadar

ifeq (SIM_USE_CLASSIC_OPTIMISED,$(findstring SIM_USE_CLASSIC_OPTIMISED,$(FUSION_PROFILE_DEFINES)))
	#MSL    COMPONENT_SOURCE_LIBRARIES+=sim_co_server_src
	#MSL    COMPONENT_SOURCE_LIBRARIES+=sim_co_client_src
else
	#MSL    COMPONENT_SOURCE_LIBRARIES+=sim_sql_lifecycle_controller
	#MSL    COMPONENT_SOURCE_LIBRARIES+=sim_client_si
	#MSL    COMPONENT_SOURCE_LIBRARIES+=sim_utils_profile_library
endif

#COMPONENT_SOURCE_LIBRARIES+=ms_cunit #Hadar
COMPONENT_SOURCE_LIBRARIES+=mediastreamer #Hadar
#COMPONENT_SOURCE_LIBRARIES+=ms_test_fusion #Hadar

# COMPONENT_SOURCE_LIBRARIES+=msm
# COMPONENT_SOURCE_LIBRARIES+=pdm_srv
# COMPONENT_SOURCE_LIBRARIES+=systemalarm
# COMPONENT_SOURCE_LIBRARIES+=systemlang
# COMPONENT_SOURCE_LIBRARIES+=systemlocator
# COMPONENT_SOURCE_LIBRARIES+=systemstring
# COMPONENT_SOURCE_LIBRARIES+=systemtime
# COMPONENT_SOURCE_LIBRARIES+=systemobject
# COMPONENT_SOURCE_LIBRARIES+=systemitc
# COMPONENT_SOURCE_LIBRARIES+=systemconfig
# COMPONENT_SOURCE_LIBRARIES+=systemutil
# COMPONENT_SOURCE_LIBRARIES+=ms_capproc_server_src #Hadar

#MSLCOMPONENT_SOURCE_LIBRARIES+=darwin_dlm_server
#MSLCOMPONENT_SOURCE_LIBRARIES+=ctm_server
#MSLCOMPONENT_SOURCE_LIBRARIES+=ctm_client

#COMPONENT_SOURCE_LIBRARIES+=upnp #Hadar

#MSLCOMPONENT_SOURCE_LIBRARIES+=rnc_server

ifeq (CAROUSEL_MHC,$(findstring CAROUSEL_MHC,$(FUSION_PROFILE_DEFINES)))
	#MSLCOMPONENT_SOURCE_LIBRARIES+=mhc
endif
ifeq (FUSION_HOME_NETWORK_SUPPORTED,$(findstring FUSION_HOME_NETWORK_SUPPORTED,$(FUSION_PROFILE_DEFINES)))
	#MSL	COMPONENT_SOURCE_LIBRARIES+=darwin_scm_mscp
endif
ifneq (,$(filter HOME_NETWORK_PLANNER_SERVER HOME_NETWORK_GUIDE_SERVER,$(FUSION_PROFILE_DEFINES)))
	#MSL    COMPONENT_SOURCE_LIBRARIES+=darwin_scm_server
endif
ifeq (FUSION_DYNAMIC_TSA_SUPPORTED,$(findstring FUSION_DYNAMIC_TSA_SUPPORTED,$(FUSION_PROFILE_DEFINES)))
#	COMPONENT_SOURCE_LIBRARIES+=asm #Hadar

	#MSL	COMPONENT_SOURCE_LIBRARIES+=atm
endif
ifeq (HOME_NETWORK_HORIZONTAL_CONTENT_CLIENT,$(findstring HOME_NETWORK_HORIZONTAL_CONTENT_CLIENT,$(FUSION_PROFILE_DEFINES)))
#	COMPONENT_SOURCE_LIBRARIES+=avcu #Hadar
endif

ifeq (HOME_NETWORK_ABR_STREAMING,$(findstring HOME_NETWORK_ABR_STREAMING,$(FUSION_PROFILE_DEFINES)))
#	COMPONENT_SOURCE_LIBRARIES+=abr #Hadar
endif

ifeq (HOME_NETWORK_MS_SMOOTH_STREAMING,$(findstring HOME_NETWORK_MS_SMOOTH_STREAMING,$(FUSION_PROFILE_DEFINES)))
#    COMPONENT_SOURCE_LIBRARIES+=abr #Hadar
endif


ifeq (FUSION_CA_NAGRA_SUPPORTED, $(filter FUSION_CA_NAGRA_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
#	COMPONENT_SOURCE_LIBRARIES+=ngc #Hadar
endif

# This has to come last, or else libdl isn't found. No idea why, and it works in DMS...
#COMPONENT_SOURCE_LIBRARIES+=dbengine #Hadar

ifeq ($(findstring MSL_PYTHON,$(PROJECT_DEFINES)),MSL_PYTHON)
	# The python libraries below are compiled in the msl_python component; these are the artifacts
ifndef NDS_BUILD_TYPE_msl_python
	NDS_BUILD_TYPE_msl_python=$(NDS_BUILD_TYPE_DEFAULT)
endif 
ifeq ($(PYTHON_LINK_TYPE), static)
	COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES
	#COMPONENT_SOURCE_LIBRARIES +=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE_msl_python)/integration/python-interpreter/python/lib/python2.6/config/libpython2.6.a #Hadar
	COMPONENT_PREBUILT_OBJECTS +=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE_msl_python)/integration/python-interpreter/python/lib/python2.6/config/libpython2.6.a
$(error Static linking is not working yet; we still need to find a platform independant way to add -lutil )
else
# This is now done in integration/python/src/library_options.mk ; that way, everything gets copied to fs/NDS/lib
#	COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES
#	COMPONENT_SOURCE_LIBRARIES+=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE_msl_python)/integration/python-interpreter/python/lib/libpython2.6.so
#	COMPONENT_PREBUILT_OBJECTS+=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE_msl_python)/integration/python-interpreter/python/lib/libpython2.6.so
endif
endif


