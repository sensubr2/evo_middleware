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
#  Author       :  MAHIND PG
#  Type of file :  makefile
#  Project      :  
#  Description  :  Script to define C source files for compiling PVR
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
##############################################################################

COMPONENT_C_FILES:=src/dbo_cmdc_task.c
COMPONENT_C_FILES+=src/dbo_cmdc_if.c
COMPONENT_C_FILES+=src/dbo_cmdc_search_handler.c
COMPONENT_C_FILES+=src/dbo_cmdc_log.c

ifeq ($(findstring ENABLE_CMDC_SUPPORT,$(COMPONENT_CC_DEFINES)),ENABLE_CMDC_SUPPORT)
COMPONENT_C_FILES+=src/dbo_cmdc_search.c
COMPONENT_C_FILES+=src/dbo_cmdc_set_filter_params.c
COMPONENT_C_FILES+=src/dbo_cmdc_set_sort_params.c
COMPONENT_C_FILES+=src/dbo_cmdc_grid_list.c
COMPONENT_C_FILES+=src/dbo_cmdc_autocomplete_handler.c
COMPONENT_C_FILES+=src/dbo_cmdc_autocomplete_response.c
ifeq ($(ODCMDC_MEMDBG), ON)
COMPONENT_C_FILES+=src/dbo_cmdc_memdbg.c
endif
else
COMPONENT_C_FILES+=stubs/stubs_dbo_cmdc_autocomplete_handler.c
endif

###################
# End of Makefile #
###################

