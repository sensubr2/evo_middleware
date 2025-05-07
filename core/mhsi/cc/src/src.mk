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
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cc/src/mhsi_cc_collection.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cc/src/mhsi_api_cc.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cc/src/mhsi_task.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cc/src/mhsi_cc.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cc/src/mhsi_state_mngmnt.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cc/src/mhsi_cc_directory_db.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cc/src/mhsi_cc_file_loader.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cc/src/mhsi_cc_utility.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cc/src/mhsi_cc_iftoqc.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cc/src/mhsi_cc_sdal.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cc/src/mhsi_cc_fmgr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cc/src/mhsi_cc_depth_decider.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cc/src/mhsi_cc_mhch_int.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cc/src/mhsi_cc_mhch.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cc/src/mhsi_cc_partition.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cc/src/mhsi_memman.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cc/src/mhsi_cfg.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cc/src/mhsi_cc_collection_multimemory.c
ifeq ($(FEATURE_IBSI_SUPPORT), used)
ifeq ($(FEATURE_OPEN_APP_SUPPORT),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cc/src/ibsi.c
endif
endif

ifeq ($(FEATURE_EXTENDED_MHSI_SUPPORT), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cc/src/mhsi_extended.c
endif

# For PCLint
##FOR_PCLINT=mhsi_cc_collection.c
##FOR_PCLINT=mhsi_api_cc.c
##FOR_PCLINT=mhsi_task.c
##FOR_PCLINT=mhsi_cc.c
##FOR_PCLINT=mhsi_state_mngmnt.c
##FOR_PCLINT=mhsi_cc_directory_db.c
##FOR_PCLINT=mhsi_cc_file_loader.c
##FOR_PCLINT=mhsi_cc_utility.c
##FOR_PCLINT=mhsi_cc_iftoqc.c
##FOR_PCLINT=mhsi_cc_sdal.c
##FOR_PCLINT=mhsi_cc_fmgr.c
##FOR_PCLINT=mhsi_cc_depth_decider.c
##FOR_PCLINT=mhsi_cc_mhch_int.c
##FOR_PCLINT=mhsi_cc_mhch.c
##FOR_PCLINT=mhsi_memman.c
##FOR_PCLINT=mhsi_cfg.c

