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
#  Description  :  Script to define C source files for compiling gsa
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

LOCAL_MSG:= "************In umr_files *************"
    $(call WARNING, LOCAL_MSG)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/umr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/umr_mem.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/umr_xml_util.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/umr_transition_state.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/umr_avt.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/umr_avt_cds.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/umr_cm.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/umr_rcs.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/umr_rcs_actions.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/umr_rcs_ssm.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/umr_avt_transportstatus.c
#COMPONENT_C_FILES+=$(TEST_OFFSET)/UMR_Test_Suite_ActionRequest.c
COMPONENT_C_FILES+=umr_version.c

#CUNIT compilation - Use for unit testing only
#COMPONENT_C_FILES+=cunit/code/Console.c
#COMPONENT_C_FILES+=cunit/code/CUError.c
#COMPONENT_C_FILES+=cunit/code/MyMem.c
#COMPONENT_C_FILES+=cunit/code/TestDB.c
#COMPONENT_C_FILES+=cunit/code/TestRun.c
#COMPONENT_C_FILES+=cunit/code/Util.c
#COMPONENT_C_FILES+=cunit/code/Automated.c

#COMPONENT_C_FILES+=$(TEST_OFFSET)/umr_test_suite_def.c
#COMPONENT_C_FILES+=$(TEST_OFFSET)/umr_test.c
#COMPONENT_C_FILES+=$(TEST_OFFSET)/umr_cunit_test_suite.c

#COMPONENT_C_FILES+=mock/src/ssm_upnp_stub.c

###################
# End of Makefile #
###################
