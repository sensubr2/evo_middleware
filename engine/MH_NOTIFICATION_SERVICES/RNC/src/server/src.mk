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
#  Description  :  Script to define C source files for compiling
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
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled,
#                       including relative path
#
##############################################################################
COMPONENT_C_FILES :=

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_C_FILES += rnc_version.c
endif

COMPONENT_LINT_C_FILES := 

ifeq ($(RNC_BUILD_METHOD), full_make)
ifeq ($(RNC_MK_CFG_CONNECTION_MGR), YES)
COMPONENT_C_FILES += rnc_network_mngr.c
endif
#COMPONENT_LINT_C_FILES += rnc_main.c rnc_stub.c rnc_network_mngr.c
#COMPONENT_LINT_C_FILES += rnc_msg_client.c
else
COMPONENT_C_FILES += rnc_server_dummy.c
#COMPONENT_LINT_C_FILES += rnc_server_dummy.c
endif


###################
# End of Makefile #
###################
