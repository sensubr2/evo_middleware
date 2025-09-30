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

COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/gsa_cmdc_plugin_task.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/gsa_cmdc_plugin.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/gsa_cmdc_plugin_handler.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/gsa_cmdc_plugin_int.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/gsa_cmdc_plugin_mem.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/gsa_cmdc_plugin_cfg.c

ifeq ($(FEATURE_GSA_PURCHASE_HISTORY),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/hepc/gsa_hepc_plugin_handler.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/hepc/gsa_hepc_plugin.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/hepc/gsa_hepc_plugin_private.c
endif

ifneq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)gsa_cmdc_plugin_version.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/gsa_cmdc_plugin_cu.c
endif

##FOR_PCLINT=gsa_cmdc_plugin_task.c
##FOR_PCLINT=gsa_cmdc_plugin.c
##FOR_PCLINT=gsa_cmdc_plugin_handler.c
##FOR_PCLINT=gsa_cmdc_plugin_int.c
##FOR_PCLINT=gsa_cmdc_plugin_mem.c
##FOR_PCLINT=gsa_cmdc_plugin_cfg.c
##FOR_PCLINT=gsa_cmdc_plugin_cu.c

