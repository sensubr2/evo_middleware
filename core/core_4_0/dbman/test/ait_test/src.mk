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

COMPONENT_C_FILES+=../test/ait_test/ait_test.c
COMPONENT_C_FILES+=../test/ait_test/ait_test_internal.c
COMPONENT_C_FILES+=../test/ait_test/ait_test_SuiteBasic.c
COMPONENT_C_FILES+=../test/ait_test/ait_test_SuiteMissingMandatoryDesc.c
COMPONENT_C_FILES+=../test/ait_test/ait_test_SuiteMultipleSections.c
COMPONENT_C_FILES+=../test/ait_test/ait_test_SuiteTestAPIs.c
COMPONENT_C_FILES+=../test/ait_test/ait_test_SuiteTimedOutScenarios.c
COMPONENT_C_FILES+=../test/ait_test/ait_test_SuiteVersionChange.c

