#############################################################################
#  Copyright (c) 2015  : NDS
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
#  Description  :  Script to define C source files for compiling http server agent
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
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/hsa_linkedlist_util.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/hsa_freelist_util.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/hsa_threadpool_util.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/hsa_config_util.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/hsa_mem_util.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/hsa_httpserver_util.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/hsa_diag_util.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/hsa_os_util.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/hsa_int.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/hsa_api.c
###################
# End of Makefile #
###################
