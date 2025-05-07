#############################################################################
#  Copyright (c) 2008  : NDS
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
#  Description  :  Script to define C source files for compiling fontengine/code/panorama/3rdparty/LLManager font files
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

COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/LLManager/src/bidiuni.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/LLManager/src/glyphiter.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/LLManager/src/glyphobj.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/LLManager/src/LLManager.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/LLManager/src/LLMCallback.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/LLManager/src/LLMFilter.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/LLManager/src/LLMList.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/LLManager/src/LLMMemMan.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/LLManager/src/LLMRunIter.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/LLManager/src/otfiter.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/LLManager/src/shaping.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/LLManager/src/LLMColor.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/LLManager/src/LLMDynamic.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/LLManager/src/LLMWidget.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/LLManager/src/LLMRunCache.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/LLManager/src/LLMLine.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/autogrid.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/bdf.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/cachemgr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/cstream.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/defaultfont.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/fft1hint.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/fnt.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/ghints.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/glyph.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/hstrat97.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/ldecode.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/orion.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/pclread.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/pfrread.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/scoder.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/shapet.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/sniffer.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/spdread.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/strkconv.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/t1.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/t2k.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/t2kextra.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/t2ksbit.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/t2ksc.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/t2kstrk1.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/t2kstrm.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/t2ktt.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/truetype.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/tsimem.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/util.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/rfork.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/fontfusion/code/winfnt.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/otf/src/base.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/otf/src/gdef.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/otf/src/gpos.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/otf/src/gsub.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/otf/src/jstf.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/otf/src/otfcommon.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/otf/src/otffeature.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/otf/src/otflangsys.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/otf/src/otfscript.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/otf/src/placer.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/otf/src/valgpos.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontengine/panorama/3rdparty/v7.0/otf/src/valgsub.c
###################
# End of Makefile #
###################
