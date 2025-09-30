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
COMPONENT_C_FILES := asm.c asm_memman.c asm_session.c asm_sysinit_event.c asm_deviceman.c asm_deviceman_event.c asm_section.c asm_index.c asm_playlist.c
ifeq ($(ENABLE_ASM_TEST_TRIGGER),TRUE)
COMPONENT_C_FILES += asm_test.c
endif
#../../asm_version.c

###################
# End of Makefile #
###################
