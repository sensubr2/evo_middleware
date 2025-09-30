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

COMPONENT_C_FILES:=$(SOURCE_OFFSET)/vcpwsc_init.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/vcpwsc_http.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/vcpwsc_task.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/vcpwsc_api.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/vcpwsc_mgr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/vcpwsc_mem.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/vcpwsc_cfg.c
###################
# End of Makefile #
###################
