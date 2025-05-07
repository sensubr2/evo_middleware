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

ifeq ($(FEATURE_EMD_SUPPORT),used)
COMPONENT_C_FILES+=port/mem6.c
COMPONENT_C_FILES+=port/sqlitemem.c
ifeq ($(FEATURE_PPVR_SUPPORT),used)
ifeq ($(FEATURE_SAM),used)
COMPONENT_C_FILES+=port/os_xfs.c
COMPONENT_C_FILES+=port/os_posix.c
endif
endif
endif

ifeq ($(FEATURE_VOD_PHASE3),used)
#COMPONENT_C_FILES+=port/mem6.c
#COMPONENT_C_FILES+=port/sqlitemem.c
endif

# To compile zlib support for TEMPFS used
ifeq ($(FEATURE_CORE_SQLITE_VERSION),3_7_17)
COMPONENT_C_FILES+=port/memsys5.c
endif

###################
# End of Makefile #
###################
