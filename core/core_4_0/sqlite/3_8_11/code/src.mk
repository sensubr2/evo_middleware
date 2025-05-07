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

COMPONENT_C_FILES:=sqlite3.c
COMPONENT_C_FILES+=port/os_ofs.c

ifeq ($(FEATURE_MHSI_SUPPORT), used)
ifeq ($(FEATURE_BFS_SUPPORT),used)
COMPONENT_C_FILES+=port/os_bfs.c
endif
endif

ifneq (,$(strip $(FEATURE_CORE_SQLITE_VERSION)))
COMPONENT_C_FILES+=port/memsys5.c
endif

ifeq ($(FEATURE_EMD_SUPPORT),used)

ifeq ($(FEATURE_PPVR_SUPPORT),used)
ifeq ($(FEATURE_SAM),used)
COMPONENT_C_FILES+=port/os_xfs.c
COMPONENT_C_FILES+=port/os_posix.c
COMPONENT_C_FILES+=port/os_sam.c
endif
endif
endif

###################
# End of Makefile #
###################
