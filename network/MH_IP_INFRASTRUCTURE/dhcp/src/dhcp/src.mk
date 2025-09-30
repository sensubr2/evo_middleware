#############################################################################
#  Copyright (c) 2012  : NDS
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
#  Description  :  Script to define C source files for compiling itvmgr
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

COMPONENT_C_FILES :=
COMPONENT_C_FILES += src/dhcp_api.c
COMPONENT_C_FILES += src/dhcp_util.c
COMPONENT_C_FILES += src/dhcp_iscdhcp.c
COMPONENT_C_FILES += src/dhcp_sysinit.c
        
#include all the C files for the MISRA check (developped by NDS)
COMPONENT_LINT_C_FILES := $(COMPONENT_C_FILES)

#include all the C files for the GCOV check (developped by NDS)
COMPONENT_GCOV_C_FILES :=$(COMPONENT_C_FILES)

###################
# End of Makefile #
###################
