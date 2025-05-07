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

COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_suite.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_suite_init.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_suite_common.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_common_interface.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_bb.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_bb_updates.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_suite_query.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_suite_evt_extract_ex.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_suite_relative_search.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_suite_missing_segments.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_suite_config_acqu.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_suite_svc_extract.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_suite_series.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_suite_show_evt_list.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_suite_evt_extract_ex_partial.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_suite_svc_list.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_suite_relative_search_az.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_suite_updates.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_suite_partition.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_suite_evt_extract_price.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_suite_dependency_notifications.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_suite_service_group_list.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_suite_relative_search_alt.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_suite_language_change.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_suite_dynamic_config.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_suite_partial_update.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_suite_app_acq_alarm.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_suite_misc.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)test/mhsi_test/mhsi_test_suite_xsi_service_key.c
