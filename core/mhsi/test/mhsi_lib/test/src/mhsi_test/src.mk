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

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mhsi_test/src/mhsi_test.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mhsi_test/src/mhsi_test_common_interface.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mhsi_test/src/mhsi_test_suite.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mhsi_test/src/mhsi_test_suite_api_interface.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mhsi_test/src/mhsi_test_suite_common.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mhsi_test/src/mhsi_test_suite_init.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mhsi_test/src/mhsi_test_suite_sched_aquisition.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mhsi_test/src/mhsi_test_suite_lang_change.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mhsi_test/src/mhsi_test_suite_updatedb.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mhsi_test/src/mhsi_test_suite_update_new_schedule.c

