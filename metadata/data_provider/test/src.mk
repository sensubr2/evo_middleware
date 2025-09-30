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
COMPONENT_C_FILES += ut/dpa_test_init.c


COMPONENT_C_FILES += mock/dp_mock_main.c
COMPONENT_C_FILES += mock/dp_mock_cmcf.c
COMPONENT_C_FILES += mock/dp_mock_sqlite.c
COMPONENT_C_FILES += mock/dp_mock_api.c
COMPONENT_C_FILES += mock/dp_mock_core.c

ifneq ($(FEATURE_LEGACY_VSOAPI_SUPPORT), used)
COMPONENT_C_FILES += ut/dpa_test_suites.c
COMPONENT_C_FILES += ut/dpa_test_suite_01.c
COMPONENT_C_FILES += ut/dpa_test_suite_02.c
COMPONENT_C_FILES += ut/dpa_test_suite_03.c
COMPONENT_C_FILES += ut/dpa_test_suite_05.c
COMPONENT_C_FILES += ut/dpa_test_suite_06.c
COMPONENT_C_FILES += ut/dpa_test_suite_upm_household.c
COMPONENT_C_FILES += ut/dpa_test_suite_upm_user_prof.c
COMPONENT_C_FILES += ut/json_parser_util_test.c

COMPONENT_C_FILES += mock/dp_mock_vws.c
COMPONENT_C_FILES += mock/dp_mock_engine.c
COMPONENT_C_FILES += mock/dp_mock_xtv.c
COMPONENT_C_FILES += mock/dp_mock_storage_util.c
COMPONENT_C_FILES += mock/dp_mock_client.c
COMPONENT_C_FILES += mock/dp_mock_db.c
COMPONENT_C_FILES += mock/dp_mock_threadpool.c
COMPONENT_C_FILES += mock/dp_mock_lps.c
COMPONENT_C_FILES += mock/dp_mock_cisco_safec.c
COMPONENT_C_FILES += mock/dp_mock_msp.c

ifeq ($(FEATURE_IBSI_SUPPORT),used)
COMPONENT_C_FILES += mock/dp_mock_ibsi.c
endif
ifeq ($(FEATURE_RCE_SUPPORT),used)
COMPONENT_C_FILES += ut/dpa_test_suite_bookmark.c
COMPONENT_C_FILES += mock/dp_mock_ceb.c
endif
ifeq (used, $(strip $(FEATURE_REF_API_SUPPORT)))
COMPONENT_C_FILES += ut/dpa_test_suite_ref_lib_planner.c
COMPONENT_C_FILES += ut/dpa_test_suite_ref_user_profiles.c
COMPONENT_C_FILES += ut/dpa_test_suite_ref_channels.c
COMPONENT_C_FILES += ut/dpa_test_suite_ref_content_instances.c
COMPONENT_C_FILES += ut/dpa_test_suite_usb_content_listing.c
ifeq ($(FEATURE_IBSI_SUPPORT),used)
COMPONENT_C_FILES += ut/dpa_test_suite_ref_grid.c
COMPONENT_C_FILES += ut/dpa_test_suite_ref_content.c
endif
ifeq (used, $(strip $(FEATURE_INFINITE_UX_SUPPORT)))
COMPONENT_C_FILES += ut/dpa_test_suite_mw_booking_info.c
endif
endif
endif

COMPONENT_C_FILES += ../db/pvr/src/pvr_schema.c

ifeq ($(FEATURE_REF_API_SUPPORT),used)
COMPONENT_C_FILES+=../db/ral/src/ral.c
COMPONENT_C_FILES+=../db/ral/src/ral_task.c
COMPONENT_C_FILES+=../db/ral/src/ral_service_list.c
COMPONENT_C_FILES+=../db/ral/src/ral_session_manager.c
COMPONENT_C_FILES+=../db/ral/src/ral_ref_si_request.c
COMPONENT_C_FILES+=../db/ral/src/ral_ref_si_response.c
COMPONENT_C_FILES+=../db/ral/ref_client_api/src/ref_client_api.c
COMPONENT_C_FILES+=../db/ral/ref_client_api/src/ref_client_internal.c
COMPONENT_C_FILES+=../db/ral/ref_client_api/src/ref_client_http_comm.c
COMPONENT_C_FILES+=../db/ral/ref_client_api/src/ref_client_registration.c
COMPONENT_C_FILES+=../db/ral/ref_client_api/src/ref_client_statemachine.c
COMPONENT_C_FILES+=../db/ral/ref_client_api/src/ref_client_request.c
COMPONENT_C_FILES+=../db/ral/ref_client_api/src/ref_client_response.c

COMPONENT_C_FILES += mock/dp_mock_http.c

COMPONENT_C_FILES += ut/dpa_test_suite_ral.c
endif

###################
# End of Makefile #
###################
