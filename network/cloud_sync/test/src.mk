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
COMPONENT_C_FILES += ut/cloud_sync_test_init.c

COMPONENT_C_FILES += ut/cloud_ref_lps_test_suite.c
COMPONENT_C_FILES += ut/cloud_sync_api_test_suite.c
COMPONENT_C_FILES += ut/cloud_vod_dld_sync_test_suite.c
COMPONENT_C_FILES += mock/cloud_sync_mock_nwm.c
COMPONENT_C_FILES += mock/cloud_sync_mock_main.c
COMPONENT_C_FILES += mock/cloud_sync_mock_util.c
COMPONENT_C_FILES += mock/cloud_sync_mock_json.c
COMPONENT_C_FILES += mock/cloud_sync_mock_vws.c
COMPONENT_C_FILES += mock/cloud_sync_mock_api.c
COMPONENT_C_FILES += mock/cloud_sync_mock_cmcf.c
COMPONENT_C_FILES += mock/cloud_sync_mock_dbg.c
COMPONENT_C_FILES += mock/cloud_sync_mock_dp.c
COMPONENT_C_FILES += mock/cloud_sync_mock_ppm.c
COMPONENT_C_FILES += mock/cloud_sync_mock_core.c
COMPONENT_C_FILES += mock/cloud_sync_mock_threadpool.c
COMPONENT_C_FILES += mock/cloud_sync_mock_cisco_safec.c
COMPONENT_C_FILES += mock/cloud_sync_mock_http.c
COMPONENT_C_FILES += mock/cloud_sync_mock_engine.c

###################
# End of Makefile #
###################
