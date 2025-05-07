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
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/autogrid.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/bdf.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/cstream.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/fft1hint.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/fnt.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/ghints.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/glyph.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/hstrat97.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/ldecode.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/orion.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/pclread.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/pfrread.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/scoder.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/shapet.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/sniffer.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/spdread.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/strkconv.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/t1.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/t2k.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/t2kextra.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/t2ksbit.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/t2ksc.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/t2kstrk1.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/t2kstrm.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/t2ktt.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/truetype.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/tsimem.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/3rdparty/code/util.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/fontfusn/code/bitstreamfontfusion.c
###################
# End of Makefile #
###################
