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

COMPONENT_C_FILES := asm_process_main.c      
COMPONENT_C_FILES += asm_test_itc.c
COMPONENT_C_FILES += asm_test_common.c
COMPONENT_C_FILES += sysinit_stub.c
COMPONENT_C_FILES += asm_test_suite_0.c
COMPONENT_C_FILES += asm_test_suite_1.c
COMPONENT_C_FILES += asm_test_suite_2.c
COMPONENT_C_FILES += asm_test_suite_3.c
COMPONENT_C_FILES += asm_test_suite_4.c
COMPONENT_C_FILES += asm_test_suite_5.c
COMPONENT_C_FILES += asm_test_suite_6.c
COMPONENT_C_FILES += asm_test_suite_7.c
COMPONENT_C_FILES += asm_test_suite_8.c
COMPONENT_C_FILES += asm_test_suite_9.c
COMPONENT_C_FILES += asm_test_suite_10.c
COMPONENT_C_FILES += asm_test_utils.c
COMPONENT_C_FILES += asm_sfm_stubs.c
COMPONENT_C_FILES += asm_atm_stubs.c
COMPONENT_C_FILES += asm_vgv_stubs.c
COMPONENT_C_FILES += asm_msm_stubs.c
COMPONENT_C_FILES += asm_mfs_stubs.c


###################
# End of Makefile #
###################
