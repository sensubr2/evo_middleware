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

# TEST Source files

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/decode_test.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/binxml_test.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/expected_tags_values.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/schemaA.c

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/cunit/code/CUError.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/cunit/code/MyMem.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/cunit/code/TestDB.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/cunit/code/Util.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/cunit/code/Automated.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/cunit/code/TestRun.c
endif
