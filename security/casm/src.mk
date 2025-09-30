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
##############################################################################

COMPONENT_C_FILES+=$(SOURCE_OFFSET)casm_version.c
include $(SOURCE_OFFSET)app/code/src.mk
include $(SOURCE_OFFSET)core/code/src.mk

#ifeq ($(FEATURE_PVR_WITH_DRM),used)
include $(SOURCE_OFFSET)test/src.mk
#endif

ifeq ($(TEST_HE_PURCHASE_SUPPORT), used)
include $(SOURCE_OFFSET)hep/Test_Purchase/src.mk
endif

ifeq ($(FEATURE_HE_PURCHASE_SUPPORT), used)
include $(SOURCE_OFFSET)hep/code/src.mk
endif

ifeq ($(FEATURE_CAM), used)
include $(SOURCE_OFFSET)hdi/code/src.mk
endif

###################
# End of Makefile #
###################
