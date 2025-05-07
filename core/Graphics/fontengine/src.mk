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
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/bitmap/bitmapfontengine.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/corefont/corefont.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/code/davincifm.c
ifeq ($(strip $(FEATURE_PANORAMA_FONT)), used)
include $(SOURCE_OFFSET)fontengine/panorama/src.mk
include $(SOURCE_OFFSET)fontengine/panorama/3rdparty/v5.5/src.mk
endif

ifeq ($(strip $(FEATURE_MONOTYPE_FONT)), used)
include $(SOURCE_OFFSET)fontengine/wtle/src.mk
endif

ifeq ($(strip $(FEATURE_PANORAMAV7_FONT)), used)
include $(SOURCE_OFFSET)fontengine/panorama/src.mk
include $(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/src.mk
endif
ifeq ($(strip $(FEATURE_FONT_FUSION_FONT)), used)
include $(SOURCE_OFFSET)fontengine/fontfusn/src.mk
endif
ifeq ($(strip $(FEATURE_BORAZONE_FONT)), used)
include $(SOURCE_OFFSET)fontengine/borazone/src.mk
endif
ifeq ($(strip $(FEATURE_SINOTYPE_FONT)), used)
include $(SOURCE_OFFSET)fontengine/sinofont/src.mk
endif

include $(SOURCE_OFFSET)fontengine/schima/src.mk

###################
# End of Makefile #
###################
