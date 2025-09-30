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
COMPONENT_C_FILES += ut/dpa_test_suites.c
COMPONENT_C_FILES += ut/dpa_test_suite_01.c
COMPONENT_C_FILES += ut/dpa_test_suite_02.c
COMPONENT_C_FILES += ut/dpa_test_suite_03.c
COMPONENT_C_FILES += ut/dpa_test_suite_04.c

COMPONENT_C_FILES += mock/dp_mock_main.c
COMPONENT_C_FILES += mock/dp_mock_vws.c
COMPONENT_C_FILES += mock/dp_mock_sqlite.c
COMPONENT_C_FILES += mock/dp_mock_api.c
COMPONENT_C_FILES += mock/dp_mock_core.c
COMPONENT_C_FILES += mock/dp_mock_cmcf.c
COMPONENT_C_FILES += mock/dp_mock_sdbm.c
COMPONENT_C_FILES += mock/dp_mock_threadpool.c
COMPONENT_C_FILES += mock/dp_mock_mhsi.c
COMPONENT_C_FILES += mock/dp_mock_pps.c

###################
# End of Makefile #
###################
