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

# BINXML Sources from Expway
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/binxml_src/Sources/decoder-c/core/src/EwBitstream.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/binxml_src/Sources/decoder-c/core/src/EwCodecDecoderInitBuffer.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/binxml_src/Sources/decoder-c/core/src/EwCodecFactory.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/binxml_src/Sources/decoder-c/core/src/EwDecoderControl.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/binxml_src/Sources/decoder-c/core/src/EwDecoderMemoryManager.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/binxml_src/Sources/decoder-c/core/src/EwDecoderStack.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/binxml_src/Sources/decoder-c/core/src/EwFCElement.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/binxml_src/Sources/decoder-c/core/src/EwForwardCompatibility.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/binxml_src/Sources/decoder-c/core/src/EwInterfaceFunctions.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/binxml_src/Sources/decoder-c/core/src/EwParse.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/binxml_src/Sources/decoder-c/core/src/EwParseParts.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/binxml_src/Sources/decoder-c/core/src/EwVirtualMachine.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/binxml_src/Sources/decoder-c/core/src/EwVMExtra.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/binxml_src/Sources/decoder-c/core/src/EwVMTools.c

# BINXML wrapper Sources
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/src/binxml_api.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/src/binxml_decode_listener.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/src/binxml_list_mgr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/src/binxml_mem_mgr.c
