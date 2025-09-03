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
#  File Name    :  xp_tu_src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling xp tests
#
##############################################################################


# Component source files
COMPONENT_C_FILES += ../../../HDI_CDI_SHIM_2_0/xp_tests/unit/code/common/src/test_shim_decoder.c

ifeq ($(FEATURE_VOICE_RECOGNITION),used)
COMPONENT_C_FILES += ../../../HDI_CDI_SHIM_2_0/xp_tests/unit/code/userio/src/test_shim_genericrw.c
COMPONENT_C_FILES += ../../../HDI_CDI_SHIM_2_0/xp_tests/unit/code/userio/src/test_shim_vendor_data.c
endif

###################
# End of Makefile #
###################
