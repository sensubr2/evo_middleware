#############################################################################
#  Copyright (c) 2015  : NDS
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

COMPONENT_C_FILES := avcu_client_main.c
COMPONENT_C_FILES += avcu_client_test_suite_0.c
COMPONENT_C_FILES += avcu_client_test_suite_1.c
COMPONENT_C_FILES += avcu_client_test_suite_cdm.c
COMPONENT_C_FILES += avcu_client_test_suite_cdm_init_term_1.c
COMPONENT_C_FILES += avcu_client_test_suite_cdm_decrypters_2.c
COMPONENT_C_FILES += avcu_client_test_suite_cdm_generate_key_3.c
COMPONENT_C_FILES += avcu_client_test_decrypters_common_cdm.c
COMPONENT_C_FILES += avcu_client_test_unsupported_apis.c
COMPONENT_C_FILES += ../common/avcu_client_test_cdm_common_cli_svr.c

###################
# End of Makefile #
###################
