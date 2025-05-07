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

COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-blob.cc  
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-buffer-serialize.cc 
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-buffer.cc
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-common.cc
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-face.cc
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-fallback-shape.cc
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-font.cc
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-ft.cc
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-ot-layout.cc
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-ot-map.cc
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-ot-shape-complex-arabic.cc
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-ot-shape-complex-default.cc
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-ot-shape-complex-indic-table.cc
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-ot-shape-complex-indic.cc
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-ot-shape-complex-myanmar.cc
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-ot-shape-complex-sea.cc
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-ot-shape-complex-thai.cc
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-ot-shape-fallback.cc
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-ot-shape-normalize.cc
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-ot-shape.cc
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-ot-tag.cc
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-set.cc
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-shape-plan.cc
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-shape.cc
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-shaper.cc
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-tt-font.cc
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-unicode.cc
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-warning.cc
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-ucdn/ucdn.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/3rdparty/src/hb-ucdn.cc
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/schima/harfbuzz/code/harfbuzzfontengine.c


 

###################
# End of Makefile #
###################
