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

COMPONENT_C_FILES := avcu_process_main.c
COMPONENT_C_FILES += avcu_test_utils.c
COMPONENT_C_FILES += avcu_test_suite_0.c
COMPONENT_C_FILES += avcu_test_suite_1.c
COMPONENT_C_FILES += avcu_test_suite_2.c
COMPONENT_C_FILES += avcu_test_suite_3.c
COMPONENT_C_FILES += avcu_test_suite_4.c
COMPONENT_C_FILES += avcu_test_suite_legacy.c
COMPONENT_C_FILES += avcu_test_suite_cdm.c
#COMPONENT_C_FILES += cdm/CdmClearKeySession.cpp
#COMPONENT_C_FILES += cdm/CdmFSM.cpp
#COMPONENT_C_FILES += cdm/CdmFSMTest.cpp

## Uncomment the below line once VGDRM lib (EthanUK) for Playready is available
#COMPONENT_C_FILES += cdm/CdmPlayReadySession.cpp
COMPONENT_C_FILES += cdm/avcu_cdm_test_server_vgc_set_unset_key.cpp
COMPONENT_C_FILES += cdm/avcu_cdm_test_server_decrypter.cpp
COMPONENT_C_FILES += cdm/avcu_cdm_test_server_api.c
COMPONENT_C_FILES += cdm/mocks/avcu_cdm_vgc_mocks.c
COMPONENT_C_FILES += cdm/mocks/avcu_cdm_vgc_pr_mocks.c
COMPONENT_C_FILES += ../common/avcu_client_test_cdm_common_cli_svr.c
###################
# End of Makefile #
###################
