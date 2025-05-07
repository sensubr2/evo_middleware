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


###############################################################################

COMPONENT_C_FILES:=code/apiffs.c

ifeq ($(FILE_SYSTEM),JFFS)
COMPONENT_C_FILES+=code/ffs_util.c
endif

ifeq ($(FILE_SYSTEM),FFS)
COMPONENT_C_FILES+=code/ffscache.c
COMPONENT_C_FILES+=code/ffscheck.c
COMPONENT_C_FILES+=code/ffscnsl.c
COMPONENT_C_FILES+=code/ffscreat.c
COMPONENT_C_FILES+=code/ffsdbg.c
COMPONENT_C_FILES+=code/ffsdelet.c
COMPONENT_C_FILES+=code/ffsflash.c
COMPONENT_C_FILES+=code/ffsformt.c
COMPONENT_C_FILES+=code/ffsgetin.c
COMPONENT_C_FILES+=code/ffsid.c
COMPONENT_C_FILES+=code/ffsinit.c
COMPONENT_C_FILES+=code/ffsread.c
COMPONENT_C_FILES+=code/ffstask.c
COMPONENT_C_FILES+=code/ffswrite.c
COMPONENT_C_FILES+=code/ffsmap.c
ifeq ($(FFS_CUNIT_TEST),used)
COMPONENT_C_FILES+=test/ffstest.c
endif
endif

###############################################################################

###################
# End of Makefile #
###################
