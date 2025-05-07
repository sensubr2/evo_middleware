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
ifeq ($(ZLIB_SUPPORT),used)
COMPONENT_C_FILES:=adler32.c
COMPONENT_C_FILES+=compress.c
COMPONENT_C_FILES+=crc32.c
COMPONENT_C_FILES+=deflate.c
#COMPONENT_C_FILES+=gzio.c
COMPONENT_C_FILES+=infback.c
COMPONENT_C_FILES+=inffast.c
COMPONENT_C_FILES+=inflate.c
COMPONENT_C_FILES+=inftrees.c
#COMPONENT_C_FILES+=minigzip.c
COMPONENT_C_FILES+=trees.c
COMPONENT_C_FILES+=uncompr.c
COMPONENT_C_FILES+=zutil.c
COMPONENT_C_FILES+=patch.c
COMPONENT_C_FILES+=zlibmem.c

ifeq ($(ZLIB_MULTI_FS_SUPPORT),used)
COMPONENT_C_FILES+=port/zlib_port.c
endif

ifeq ($(ZLIB_OFS_SUPPORT),used)
COMPONENT_C_FILES+=port/ofs_port.c
endif

endif

