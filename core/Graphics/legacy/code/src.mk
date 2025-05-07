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

COMPONENT_C_FILES+=$(SOURCE_OFFSET)legacy/code/bitmap.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)legacy/code/davinci2.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)legacy/code/draw.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)legacy/code/gfxtask.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)legacy/code/fp_bitmap.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)legacy/code/listman.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)legacy/code/listobj.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)legacy/code/marq.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)legacy/code/object.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)legacy/code/scrnman.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)legacy/code/scale.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)legacy/code/still.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)legacy/code/string.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)legacy/code/stubs.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)legacy/code/text.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)legacy/code/textwrap.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)legacy/code/video.c
#subtitle and FP are rendered by EPG in HDI platforms
ifeq ($(strip $(DRIVERS_API)), hdi)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)legacy/code/graphicobject.c
endif
###################
# End of Makefile #
###################
