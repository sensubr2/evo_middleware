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
#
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
ifeq ($(CMCF_INC_SYSTEM_STRING), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemstring/src/cmcf_systemstring_utf8.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemstring/src/cmcf_systemstring_utf16.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemstring/src/cmcf_systemstring_private.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemstring/src/cmcf_systemstring_conv.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemstring/src/cmcf_systemstring.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemstring/src/cmcf_systemstring_base64.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemstring/src/cmcf_systemstring_iso.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemstring/src/cmcf_systemstring_gb2312.c
endif

#------------- TEST FILES BELOW -------------#

ifeq ($(ENABLE_CMCF_TEST), used)

ifeq ($(CMCF_INC_SYSTEM_STRING), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemstring/test/systemstringlong_test.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemstring/test/systemstring_test.c
endif

endif
###################
# End of Makefile #
###################
