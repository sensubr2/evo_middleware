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
ifeq ($(CMCF_INC_SYSTEM_LOCATOR), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemlocator/src/cmcf_systemlocator.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemlocator/src/cmcf_systemlocator_init.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemlocator/src/cmcf_systemlocator_internal.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemlocator/src/cmcf_systemlocator_mapping.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemlocator/src/cmcf_systemlocator_translation.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemlocator/src/cmcf_systemlocator_uri.c
endif

#------------- TEST FILES BELOW -------------#

ifeq ($(ENABLE_CMCF_TEST), used)

ifeq ($(CMCF_INC_SYSTEM_LOCATOR), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemlocator/test/systemlocator_test.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemlocator/test/systemlocator_test_common.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemlocator/test/systemlocator_test_suite_0.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemlocator/test/systemlocator_test_suite_1.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemlocator/test/systemlocator_test_suite_2.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemlocator/test/systemlocator_test_suite_3.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemlocator/test/systemlocator_test_suite_4.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemlocator/test/systemlocator_test_suite_5.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemlocator/test/systemlocator_test_suite_6.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemlocator/test/systemlocator_test_suite_7.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemlocator/test/systemlocator_test_suite_8.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemlocator/test/systemlocator_test_suite_9.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemlocator/test/systemlocator_test_suite_10.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemlocator/test/systemlocator_test_suite_11.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemlocator/test/systemlocator_test_suite_tva.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemlocator/test/systemlocator_test_suite_headend.c
endif

endif
###################
# End of Makefile #
###################
