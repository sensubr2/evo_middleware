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

COMPONENT_C_FILES:=src/service_api.c
COMPONENT_C_FILES+=src/service_bat.c
COMPONENT_C_FILES+=src/service_blk.c
COMPONENT_C_FILES+=src/service_db.c
COMPONENT_C_FILES+=src/service_fav.c
COMPONENT_C_FILES+=src/service_sdt.c
COMPONENT_C_FILES+=src/service_task.c
COMPONENT_C_FILES+=src/service_cfg.c
COMPONENT_C_FILES+=src/service_cmdc.c
COMPONENT_C_FILES+=src/service_access.c
COMPONENT_C_FILES+=src/service_util.c
ifeq (used, $(strip $(FEATURE_MOST_VIEWED_SERVICES)))
COMPONENT_C_FILES+=src/service_statistics.c
endif

#ONS Related files
COMPONENT_C_FILES+=src/ons/src/service_ons.c
COMPONENT_C_FILES+=src/ons/src/service_onsdb.c
COMPONENT_C_FILES+=src/ons/src/service_onsutil.c
COMPONENT_C_FILES+=src/ons/src/service_onsmapper.c
###################
# End of Makefile #
###################

