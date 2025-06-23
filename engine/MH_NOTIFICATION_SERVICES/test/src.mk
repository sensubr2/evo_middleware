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
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling smp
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

LOCAL_MSG:= "************In  NS files *************"
    $(call WARNING, LOCAL_MSG)

COMPONENT_C_FILES+=mock/ns_mock_ldai_tms.c
COMPONENT_C_FILES+=mock/ns_mock_rnc2vgcGetSubscriberId.c
COMPONENT_C_FILES+=mock/ns_mock_sqlite.c
COMPONENT_C_FILES+=mock/ns_mock_cmcf.c
COMPONENT_C_FILES+=mock/ns_mock_api.c
COMPONENT_C_FILES+=mock/ns_mock_engine.c
COMPONENT_C_FILES+=mock/ns_mock_dbg.c
COMPONENT_C_FILES+=mock/ns_mock_json.c
COMPONENT_C_FILES+=mock/ns_mock_db.c
COMPONENT_C_FILES+=mock/ns_mock_ppm.c
COMPONENT_C_FILES+=mock/ns_mock_appmgr.c
COMPONENT_C_FILES+=mock/ip_stub.c
COMPONENT_C_FILES+=mock/ns_mock_nsm.c
COMPONENT_C_FILES+=mock/ns_mock_cisco_safec.c
COMPONENT_C_FILES+=mock/ns_mock_sp.c
COMPONENT_C_FILES+=mock/ns_mock_urcm.c


COMPONENT_C_FILES+=ut/ns_test_main.c
COMPONENT_C_FILES+=ut/ns_test_init.c
COMPONENT_C_FILES+=ut/ns_api_test_suites.c
COMPONENT_C_FILES+=ut/ns_ppm_test_suite.c
COMPONENT_C_FILES+=ut/ns_cmaf_test_suite.c
COMPONENT_C_FILES+=ut/ns_test_util.c
ifeq ($(FEATURE_REF_API_SUPPORT),used)
COMPONENT_C_FILES+=ut/ns_ref_test_suite.c
endif
ifeq ($(FEATURE_VWS_NOTIFICATION_SERVER_SUPPORT), used)
COMPONENT_C_FILES+=ut/ns_tms_test_suite.c
endif

###################
# End of Makefile #
###################
