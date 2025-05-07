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

COMPONENT_C_FILES:=mhc_version.c
COMPONENT_C_FILES+=src/mhc_init.c
COMPONENT_C_FILES+=src/mhc_client.c
COMPONENT_C_FILES+=src/mhc_mgr.c
COMPONENT_C_FILES+=src/mhc_module.c
COMPONENT_C_FILES+=src/mhc_module_ex.c
COMPONENT_C_FILES+=src/mhc_session.c
COMPONENT_C_FILES+=src/mhc_trigger.c
COMPONENT_C_FILES+=src/mhc_utils.c
COMPONENT_C_FILES+=src/mhc_sfm.c
COMPONENT_C_FILES+=src/mhc_free_list.c
ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)

COMPONENT_C_FILES+=port/evolution/mhc_port.c

else

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_C_FILES+=port/fusion/mhc_port.c
COMPONENT_C_FILES+=port/fusion/mock/mhc_port_mock.c
endif

endif

ifeq ($(ENABLE_MHC_TEST), used)
#COMPONENT_C_FILES+=test/cunit/code/Basic.c
COMPONENT_C_FILES+=test/cunit/code/CUError.c
COMPONENT_C_FILES+=test/cunit/code/MyMem.c
COMPONENT_C_FILES+=test/cunit/code/TestDB.c
COMPONENT_C_FILES+=test/cunit/code/Util.c
COMPONENT_C_FILES+=test/cunit/code/Automated.c
COMPONENT_C_FILES+=test/cunit/code/TestRun.c
COMPONENT_C_FILES+=test/mhc_test_client.c
COMPONENT_C_FILES+=test/mhc_test_session.c
COMPONENT_C_FILES+=test/mhc_test_module.c
COMPONENT_C_FILES+=test/mhc_test_module_ex.c
COMPONENT_C_FILES+=test/mhc_test_scenario.c
COMPONENT_C_FILES+=test/mhc_test_suite.c
COMPONENT_C_FILES+=test/Mhc_test_suite_init.c
COMPONENT_C_FILES+=test/Mhc_test_suite_def.c
COMPONENT_C_FILES+=test/mhc_test_common_interface.c
endif

###################
# End of Makefile #
###################
