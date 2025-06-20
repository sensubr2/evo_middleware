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

#COMPONENT_C_FILES+=$(SOURCE_OFFSET)dblayer/src/catalogdbtable.cpp
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)dblayer/src/dbindex.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)dblayer/src/dbrecord.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)dblayer/src/dbtable.cpp
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)dblayer/src/prcm.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)dblayer/src/pcatalog.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)dblayer/src/flashdb.cpp
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)dblayer/src/nonvolatiledb.cpp
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)dblayer/src/nvramdb.cpp

ifeq (used, $(strip $(FEATURE_EMD_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)dblayer/src/prcm_dp.c
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)dblayer/src/prcm.c
endif

ifeq ($(strip $(FEATURE_LIVE_DB_SUPPORT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)dblayer/src/psiapi.c
endif

###################
# End of Makefile #
###################
