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
COMPONENT_C_FILES += src/strerror.c
COMPONENT_C_FILES += src/memchr.c
COMPONENT_C_FILES += src/putc.c
COMPONENT_C_FILES += src/strdup.c
        
# exclude some c files of this component for the MISRA check (open source files)
COMPONENT_EXCLUDE_LINT_C_FILES := $(COMPONENT_C_FILES)

#include all the C files for the GCOV check (developped by NDS)
COMPONENT_EXCLUDE_GCOV_C_FILES:=$(COMPONENT_C_FILES)

###################
# End of Makefile #
###################
