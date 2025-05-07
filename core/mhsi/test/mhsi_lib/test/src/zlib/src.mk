#############################################################################
#  Copyright (c) 2005   NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name      src.mk
#  Version      
#  Type of file   makefile
#  Project      
#  Description    Script to define C source files for compiling mhsi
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

COMPONENT_C_FILES +=$(SOURCE_OFFSET)/zlib/adler32.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/zlib/compress.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/zlib/crc32.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/zlib/deflate.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/zlib/gzio.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/zlib/infback.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/zlib/inffast.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/zlib/inflate.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/zlib/inftrees.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/zlib/minigzip.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/zlib/trees.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/zlib/uncompr.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/zlib/zutil.c

COMPONENT_INCLUDE_PATHS+=$(COMMON_INCDIR)
###################
# End of Makefile #
###################
