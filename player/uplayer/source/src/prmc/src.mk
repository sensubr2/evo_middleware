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
ifeq ($(FEATURE_ENABLE_ABR_SESSION_MANAGEMENT), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)prmc/src/prmc_api.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)prmc/src/prv_json_encoder.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)prmc/src/prv_init.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)prmc/src/prv_task.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)prmc/src/prv_http.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)prmc/src/prmc_test.c
endif

ifeq ($(FEATURE_MULTIDRM_SUPPORT), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)prmc/src/mdrm_api.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)prmc/src/prv_json_encoder.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)prmc/src/prv_init.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)prmc/src/prv_task.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)prmc/src/prv_http.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)prmc/src/mdrm_tp_util.c
endif

###################
# End of Makefile #
###################
