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

COMPONENT_C_FILES:=src/db_init.c

#both are used then this file should not be compile
#TODO: condition should be refactored
ifneq ($(FEATURE_IBSI_SUPPORT),used)
COMPONENT_C_FILES+=src/db_client.c
else
ifneq ($(FEATURE_REF_API_SUPPORT),used)
COMPONENT_C_FILES+=src/db_client.c
endif
endif

COMPONENT_C_FILES+=src/db_util.c
COMPONENT_C_FILES+=src/db_master.c
COMPONENT_C_FILES+=src/dp_mem.c
###################
# End of Makefile #
###################

