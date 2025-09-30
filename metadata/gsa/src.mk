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
#  Description  :  Script to define C source files for compiling gsa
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

LOCAL_MSG:= "************In  gsa_files *************"
    $(call WARNING, LOCAL_MSG)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/gsa_api.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/gsa_listmgr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/gsa_parammgr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/gsa_sessmgr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/gsa_pluginmgr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/gsa_task.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/gsa_list.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/gsa_util.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/code/gsa_pluginmgr_util.c
COMPONENT_C_FILES+=$(PORT_OFFSET)/$(GSA_MIDDLEWARE)/src/gsa_mem_port.c
COMPONENT_C_FILES+=$(PORT_OFFSET)/$(GSA_MIDDLEWARE)/src/gsa_os_port.c

##FOR_PCLINT=src/code/gsa_api.c
##FOR_PCLINT=src/code/gsa_listmgr.c
##FOR_PCLINT=src/code/gsa_parammgr.c
##FOR_PCLINT=src/code/gsa_sessmgr.c
##FOR_PCLINT=src/code/gsa_pluginmgr.c
##FOR_PCLINT=src/code/gsa_task.c
##FOR_PCLINT=src/code/gsa_list.c
##FOR_PCLINT=src/code/gsa_util.c
##FOR_PCLINT=src/code/gsa_pluginmgr_util.c
##FOR_PCLINT=port/evolution/src/gsa_mem_port.c
##FOR_PCLINT=port/evolution/src/gsa_os_port.c

###################
# End of Makefile #
###################
