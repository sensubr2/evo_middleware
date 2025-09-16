#############################################################################
#  Copyright (c) 2013  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling ppm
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
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  SOURCE_OFFSET                        Offset from the source location
#
##############################################################################

LOCAL_MSG:= "************In  ppm_files *************"
    $(call WARNING, LOCAL_MSG)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_api.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_request.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_internal.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_mem.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_params.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_task.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_util.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_helper.c

ifeq (used, $(strip $(FEATURE_PPM_LOCAL_AGENT_EMD_SUPPORT)))

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_local_agent_emd/code/ppm_la.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_local_agent_emd/code/ppm_la_booking.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_local_agent_emd/code/ppm_la_cancel.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_local_agent_emd/code/ppm_la_validate.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_local_agent_emd/code/ppm_la_update.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_local_agent_emd/code/ppm_la_metadata.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_local_agent_emd/code/ppm_la_reminder.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_local_agent_emd/code/ppm_la_reminder_ext.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_local_agent_emd/code/ppm_la_param_map.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_local_agent_emd/code/ppm_la_msp_param_util.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_local_agent_emd/code/ppm_la_msp.c


else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_local_agent/code/ppm_local_agent.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_local_agent/code/ppm_local_agent_param_util.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_local_agent/code/ppm_local_agent_param_map.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_local_agent/code/ppm_local_agent_booking.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_local_agent/code/ppm_local_agent_update.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_local_agent/code/ppm_local_agent_cancel.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_local_agent/code/ppm_local_agent_fetch.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_local_agent/code/ppm_local_agent_msp.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_local_agent/code/ppm_la_msp_param_util.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_local_agent/code/ppm_la_metadata.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_client.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_agents.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_timer.c
ifeq (used, $(strip $(FEATURE_UNIFIED_CONFLICT_HANDLING)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_conflict.c
endif

ifeq ($(filter-out $(strip $(FEATURE_PPM_LOCAL_AGENT_EMD_SUPPORT)) $(strip $(FEATURE_NPVR_SUPPORT)), used),)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_dp.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_dp_param_map.c
endif

ifeq (used, $(strip $(FEATURE_NPVR_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_npvr_agent/code/ppm_npvr_agent.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_npvr_agent/code/ppm_npvr_agent_db.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_npvr_agent/code/ppm_npvr_agent_booking.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_npvr_agent/code/ppm_npvr_agent_update.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_npvr_agent/code/ppm_npvr_agent_cancel.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_npvr_agent/code/ppm_npvr_agent_util.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_npvr_agent/code/ppm_npvr_agent_fetch.c
ifeq (used, $(strip $(FEATURE_NOTIFICATION_SERVICES_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_npvr_agent/code/ppm_npvr_agent_pps_query.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/ppm_npvr_agent/code/ppm_npvr_agent_tms.c
endif
endif

ifeq ($(BUILD_UNIT_TEST), yes)
ifeq ($(EMD), OFF)
# test files
COMPONENT_C_FILES+=test/ut/emd/test_runner.c
COMPONENT_C_FILES+=test/ut/emd/test_sched_booking.c
# stub files
COMPONENT_C_FILES+=test/stub/ppm_mock_core.c
COMPONENT_C_FILES+=test/stub/lps_util.c
COMPONENT_C_FILES+=test/stub/ppm_mock_cmcf.c
COMPONENT_C_FILES+=test/stub/ppm_mock_lps.c
COMPONENT_C_FILES+=test/stub/ppm_mock_storage_util.c
COMPONENT_C_FILES+=test/stub/ppm_mock_msp.c
COMPONENT_C_FILES+=test/stub/ppm_mock_urcm.c
COMPONENT_C_FILES+=test/stub/ppm_mock_dp.c
COMPONENT_C_FILES+=test/stub/ppm_mock_client.c

else
COMPONENT_C_FILES+=test/ut/ppm_suit_init.c
COMPONENT_C_FILES+=test/ut/rcm_test_apis.c
COMPONENT_C_FILES+=test/ut/ppm_test_pdl.c
COMPONENT_C_FILES+=test/ut/ppm_test_session.c
COMPONENT_C_FILES+=test/ut/ppm_test_series.c
COMPONENT_C_FILES+=test/ut/ppm_test_tbr.c
ifeq (used, $(strip $(FEATURE_RCE_SUPPORT)))
COMPONENT_C_FILES+=test/ut/ppm_test_bookmark.c
endif
COMPONENT_C_FILES+=test/stub/ppm_mock_core.c
COMPONENT_C_FILES+=test/stub/lps_util.c
COMPONENT_C_FILES+=test/stub/ppm_mock_cmcf.c
COMPONENT_C_FILES+=test/stub/ppm_mock_lps.c
COMPONENT_C_FILES+=test/stub/ppm_mock_client.c
COMPONENT_C_FILES+=test/stub/ppm_mock_storage_util.c
COMPONENT_C_FILES+=test/stub/ppm_mock_msp.c
COMPONENT_C_FILES+=test/stub/ppm_mock_dp.c
ifeq (used, $(strip $(FEATURE_UNIFIED_CONFLICT_HANDLING)))
COMPONENT_C_FILES+=test/ut/ppm_test_booking_conflicts.c
COMPONENT_C_FILES+=test/stub/ppm_mock_urcm.c
endif
ifeq (used, $(strip $(FEATURE_NPVR_SUPPORT)))
COMPONENT_C_FILES+=test/stub/ppm_mock_ppsc.c
COMPONENT_C_FILES+=test/stub/ppm_mock_dupm.c
endif
ifeq (used, $(strip $(FEATURE_RCE_SUPPORT)))
COMPONENT_C_FILES+=test/stub/ppm_mock_cebh.c
endif
endif
endif

###################
# End of Makefile #
###################
