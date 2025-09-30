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

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/dupm_init.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/dupm_int.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/dupm_task.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/dupm_api.c

ifeq ($(FEATURE_CONTENT_USER_RATING),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/dupm_cmdc_agent.c
endif

ifeq ($(ENABLE_DUPM_COMPILATION),true)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/dupmc_http.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/dupmc_cache.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/dupmc_int.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/dupm_prop_listener.c
endif

ifeq ($(FEATURE_NOTIFICATION_SERVICES_SUPPORT),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/dupmc_ns.c
endif

#COMPONENT_C_FILES+=$(SOURCE_OFFSET)/dupm_test.c
###################
# End of Makefile #
###################
