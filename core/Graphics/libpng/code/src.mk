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
#  Description  :  Script to define C source files for compiling graphics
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
ifeq ($(strip $(FEATURE_PNGDECODE)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libpng/code/png.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libpng/code/pngerror.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libpng/code/pngget.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libpng/code/pngmem.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libpng/code/pngpread.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libpng/code/pngread.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libpng/code/pngrio.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libpng/code/pngrtran.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libpng/code/pngrutil.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libpng/code/pngset.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libpng/code/pngtrans.c
endif
###################
# End of Makefile #
###################
