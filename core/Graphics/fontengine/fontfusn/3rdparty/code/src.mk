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
ifeq ($(strip $(FEATURE_FONT_FUSION_FONT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/autogrid.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/bdf.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/cstream.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/fft1hint.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/fnt.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/ghints.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/glyph.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/hstrat97.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/ldecode.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/orion.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/pclread.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/pfrread.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/scoder.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/shapet.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/sniffer.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/spdread.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/strkconv.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/t1.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/t2k.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/t2kextra.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/t2ksbit.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/t2ksc.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/t2kstrk1.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/t2kstrm.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/t2ktt.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/truetype.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/tsimem.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontfusn/code/util.c
endif
###################
# End of Makefile #
###################
