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

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ppsc_init.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ppsc_int.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ppsc_task.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ppsc_api.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ppsc_http.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ppsc_store.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ppsc_encoder.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ppsc_test.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ppsc_urlConfig.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ppsc_urlGenerator.c

ifeq ($(PPSC_ERROR_MOCK_ENABLED), ON)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ppsc_mock.c
endif

###################
# End of Makefile #
###################
