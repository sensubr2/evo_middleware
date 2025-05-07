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

#------------- SOURCE FILES BELOW -------------#

ifeq ($(CMCF_INC_SYSTEMUTIL_DLIST), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/src/cmcf_systemutil_dlist.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/src/cmcf_utility.c
endif

ifeq ($(CMCF_INC_SYSTEMUTIL_CTX), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/src/cmcf_systemutil_ctx.c
endif


ifeq ($(CMCF_INC_ZLIB), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/src/cmcf_zlib_util.c
else
ifeq (used, $(BUILD_TEST_APPLICATION))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/src/cmcf_zlib_wrapper.c	
endif
endif

ifeq ($(CMCF_INC_NSA), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/src/cmcf_systemutil_nsa.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/src/cmcf_systemutil_crc32.c
endif

#------------- TEST FILES BELOW -------------#

ifeq ($(ENABLE_CMCF_TEST), used)

ifeq ($(CMCF_INC_NSA), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/test/sysmtemutil_nsa_test.c
endif

ifeq ($(CMCF_INC_SYSTEMUTIL_DLIST), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/test/systemdlist_test.c
endif



endif
###################
# End of Makefile #
###################
