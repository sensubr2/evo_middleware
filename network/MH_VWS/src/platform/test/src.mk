#############################################################################
#  Copyright (c) 2013  : Cisco Systems, Inc.
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in Cisco Systems, Inc. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling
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
#  Symbols appearing in this script
#  --------------------------------
#  Name                 Description
#  ----                 -----------
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled,
#                       including relative path
#
##############################################################################

COMPONENT_C_FILES :=
COMPONENT_C_FILES += ut/vws_test_init.c
COMPONENT_C_FILES += ut/vws_ccs_test_suites.c
COMPONENT_C_FILES += ut/vws_pps_test_suites.c
COMPONENT_C_FILES += ut/vws_upm_test_suites.c
COMPONENT_C_FILES += ut/vws_jspa_test_suites.c

ifneq ($(FEATURE_VWSD_NOT_SUPPORTED),used)
COMPONENT_C_FILES += ut/vws_device_test_suites.c
endif

COMPONENT_C_FILES += ut/vws_sp_peripherals_test_suites.c

ifeq (used, $(strip $(FEATURE_CMAF)))
COMPONENT_C_FILES += ut/vws_cmaf_1_0_test_suites.c
endif

ifeq (used, $(strip $(FEATURE_VWS_NOTIFICATION_SERVER_SUPPORT)))
COMPONENT_C_FILES += ut/vws_tms_test_suites.c
ifeq (used, $(strip $(FEATURE_REF_API_SUPPORT)))
COMPONENT_C_FILES += ut/vws_sp_ref_household_test_suites.c
COMPONENT_C_FILES += ut/vws_sp_ref_planner_notification_test_suite.c
COMPONENT_C_FILES += ut/vws_sp_ref_playout_notification_test_suite.c
COMPONENT_C_FILES += ut/vws_sp_ref_volume_notification_test_suite.c
endif
endif

ifeq (used, $(strip $(FEATURE_REF_API_SUPPORT)))
COMPONENT_C_FILES += ut/vws_sp_ref_devices_test_suit.c
COMPONENT_C_FILES += ut/vws_sp_ref_lib_test_suite.c
COMPONENT_C_FILES += ut/vws_sp_ref_user_profiles_test_suite.c
COMPONENT_C_FILES += ut/vws_sp_ref_platform_test_suite.c
COMPONENT_C_FILES += ut/vws_sp_ref_middleware_test_suite.c
ifeq ($(ENABLE_VWS_MEMORY_PROFILING), used)
COMPONENT_C_FILES += ut/vws_sp_ref_test_suit.c
endif
ifeq ($(FEATURE_PRIVATE_REF_API), used)
COMPONENT_C_FILES += ut/vws_private_test_suites.c
endif
endif

COMPONENT_C_FILES += mock/vws_moc_init.c
COMPONENT_C_FILES += mock/vws_mock_api.c
COMPONENT_C_FILES += mock/vws_mock_cmcf.c
COMPONENT_C_FILES += mock/vws_mock_dbg.c
COMPONENT_C_FILES += mock/vws_mock_dp.c
COMPONENT_C_FILES += mock/vws_mock_engine.c
COMPONENT_C_FILES += mock/vws_mock_main.c
COMPONENT_C_FILES += mock/vws_mock_ppm.c
COMPONENT_C_FILES += mock/vws_mock_storage_util.c
COMPONENT_C_FILES += mock/vws_mock_xtv.c
COMPONENT_C_FILES += mock/vws_mock_core.c
COMPONENT_C_FILES += mock/vws_mock_sqlite.c
COMPONENT_C_FILES += mock/vws_mock_threadpool.c
COMPONENT_C_FILES += mock/ip_stub.c
COMPONENT_C_FILES += mock/ssm_upnp_stub.c
COMPONENT_C_FILES += mock/vws_mock_cisco_safec.c
COMPONENT_C_FILES += mock/vws_moc_nws.c
COMPONENT_C_FILES += mock/vws_mock_http.c
COMPONENT_C_FILES += mock/vws_mock_mhc_sdlm_client.c

ifeq (used, $(strip $(FEATURE_DRM_SUPPORT)))
COMPONENT_C_FILES += mock/vws_mock_casm.c
endif

ifeq (used, $(strip $(FEATURE_VWS_NOTIFICATION_SERVER_SUPPORT)))
COMPONENT_C_FILES += mock/vws_mock_tms.c
COMPONENT_C_FILES += mock/vws_mock_rnc.c
endif

ifeq (used, $(strip $(FEATURE_REF_API_SUPPORT)))
COMPONENT_C_FILES += mock/vws_mock_lps.c
endif

ifeq (used, $(strip $(FEATURE_UNIFIED_CONFLICT_HANDLING)))
COMPONENT_C_FILES += mock/vws_mock_urcm.c
endif

ifeq (used, $(strip $(FEATURE_RCE_SUPPORT)))
COMPONENT_C_FILES += mock/vws_mock_ceb.c
COMPONENT_C_FILES += mock/vws_mock_player.c
endif

ifeq (used, $(strip $(FEATURE_CMAF)))
COMPONENT_C_FILES += mock/vws_mock_appmgr.c
endif

COMPONENT_C_FILES += util/vws_test_util.c
COMPONENT_C_FILES += mock/vws_mock_vwsproxy.c

ifeq (used, $(strip $(FEATURE_EPG_ADS)))
COMPONENT_C_FILES += mock/vws_mock_dynamiclite.c
endif

ifeq (used, $(strip $(FEATURE_CLOUD_SYNC_SEK_UPDATE)))
COMPONENT_C_FILES += mock/vws_mock_cloud_sync.c
endif

ifeq (used, $(strip $(FEATURE_CLOUD_LOGGER)))
COMPONENT_C_FILES += mock/vws_mock_cloud_logger.c
endif

###################
# End of Makefile #
###################
