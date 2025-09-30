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
ifeq (used, $(strip $(ASM_MPL_SESSION_STUB)))
COMPONENT_C_FILES := asm_mpl_session_stub.c
else
COMPONENT_C_FILES := asm_mpl_session.c
endif

ifeq (used, $(strip $(ASM_MPL_STORAGE_STUB)))
COMPONENT_C_FILES += asm_mpl_data_storage_stub.c
else
COMPONENT_C_FILES += asm_mpl_data_storage.c
endif

COMPONENT_C_FILES += asm_mpl_fsm.c

ifeq (used, $(strip $(ASM_MPL_INDEX_STUB)))
COMPONENT_C_FILES += asm_mpl_index_stub.c
else
COMPONENT_C_FILES += asm_mpl_index.c
endif

ifeq (used, $(strip $(ASM_MPL_MFS_STUB)))
COMPONENT_C_FILES += asm_mpl_mfs_stub.c
else
COMPONENT_C_FILES += asm_mpl_mfs.c
endif

ifeq (used, $(strip $(ASM_MPL_VGV_STUB)))
COMPONENT_C_FILES += asm_mpl_vgv_stub.c
else
COMPONENT_C_FILES += asm_mpl_vgv.c
endif
###################
# End of Makefile #
###################
