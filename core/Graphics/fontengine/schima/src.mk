#############################################################################
#  Copyright (c)  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/freetype/3rdparty/code.mk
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

ifeq ($(strip $(FEATURE_SCHIMA_SIMPLESCRIPT_FONT)), used)
include $(SOURCE_OFFSET)fontengine/schima/freetype/src.mk
endif
ifeq ($(strip $(FEATURE_SCHIMA_COMPLEXSCRIPT_FONT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/code/schimatextlayoutengine.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/code/langscriptmapsys.c
ifeq ($(strip $(GRAPHICS_SCHIMA_ENABLE_CACHE_SHAPE_ITEM)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/code/shapeCache.c
endif
include $(SOURCE_OFFSET)fontengine/schima/harfbuzz/src.mk
endif


###################
# End of Makefile #
###################

