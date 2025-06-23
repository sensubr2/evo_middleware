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
#  Description  :  Script to define C source files for compiling sdb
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

LOCAL_MSG:= "************ServiceDataBase files*************"
    $(call WARNING, LOCAL_MSG)

COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/sdbm.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/sdbm_batdb.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/sdbm_helpers.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/sdbm_init.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/sdbm_config.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/sdbm_core.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/sdbm_event.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/sdbm_util.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/sdbmtest.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/sdbm_favdb.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/sdbm_blkdb.c
ifeq ($(strip $(FEATURE_SKIPPED_SERVICE)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/sdbm_skchdb.c
endif
COMPONENT_C_FILES+=$(SOURCE_OFFSET)sdbm_version.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/sdbm_onsdb.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/sdbm_onsutil.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/sdbm_onsmapper.c

###################
# End of Makefile #
###################
