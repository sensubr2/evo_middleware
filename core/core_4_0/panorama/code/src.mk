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


COMPONENT_C_FILES:=autogrid.c
COMPONENT_C_FILES+=base.c
COMPONENT_C_FILES+=bdf.c
COMPONENT_C_FILES+=bidiuni.c
COMPONENT_C_FILES+=cachemgr.c
COMPONENT_C_FILES+=cstream.c
COMPONENT_C_FILES+=demoview.cpp
COMPONENT_C_FILES+=fft1hint.c
COMPONENT_C_FILES+=fnt.c
COMPONENT_C_FILES+=gdef.c
COMPONENT_C_FILES+=ghints.c
COMPONENT_C_FILES+=glyph.c

COMPONENT_C_FILES+=glyphiter.cpp
COMPONENT_C_FILES+=glyphobj.cpp
COMPONENT_C_FILES+=gpos.c
COMPONENT_C_FILES+=gsub.c
COMPONENT_C_FILES+=hstrat97.c
COMPONENT_C_FILES+=jstf.c
COMPONENT_C_FILES+=ldecode.c
COMPONENT_C_FILES+=llmanager.cpp
COMPONENT_C_FILES+=llmcallback.cpp
COMPONENT_C_FILES+=llmcolor.cpp

COMPONENT_C_FILES+=llmdynamic.cpp
COMPONENT_C_FILES+=llmfilter.c
COMPONENT_C_FILES+=llmlist.c
COMPONENT_C_FILES+=llmmemman.c
COMPONENT_C_FILES+=llmruniter.cpp
COMPONENT_C_FILES+=orion.c
COMPONENT_C_FILES+=otfcommon.c
COMPONENT_C_FILES+=otffeature.c
COMPONENT_C_FILES+=otfiter.cpp

COMPONENT_C_FILES+=otflangsys.c
COMPONENT_C_FILES+=otfscript.c
COMPONENT_C_FILES+=panormif.c
COMPONENT_C_FILES+=pclread.c
COMPONENT_C_FILES+=pfrread.c
COMPONENT_C_FILES+=placer.c
COMPONENT_C_FILES+=scoder.c
COMPONENT_C_FILES+=shapet.c
COMPONENT_C_FILES+=shaping.c
COMPONENT_C_FILES+=sniffer.c
COMPONENT_C_FILES+=spdread.c

COMPONENT_C_FILES+=strkconv.c
COMPONENT_C_FILES+=t1.c
COMPONENT_C_FILES+=t2k.c
COMPONENT_C_FILES+=t2kextra.c
COMPONENT_C_FILES+=t2ksbit.c
COMPONENT_C_FILES+=t2ksc.c
COMPONENT_C_FILES+=t2kstrk1.c
COMPONENT_C_FILES+=t2kstrm.c
COMPONENT_C_FILES+=t2ktt.c
COMPONENT_C_FILES+=truetype.c
COMPONENT_C_FILES+=tsimem.c
COMPONENT_C_FILES+=util.c
COMPONENT_C_FILES+=valgpos.c
COMPONENT_C_FILES+=valgsub.c
COMPONENT_C_FILES+=rfork.c
COMPONENT_C_FILES+=winfnt.c


###################
# End of Makefile #
###################
