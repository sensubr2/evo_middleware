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
#  Description  :  Script to define C source files for compiling mhsi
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

include $(SOURCE_OFFSET)cc/src/src.mk
include $(SOURCE_OFFSET)qc/src/src.mk
include $(SOURCE_OFFSET)rmd/qc/src.mk

ifeq ($(FEATURE_IBSI_RMD), on)
include $(SOURCE_OFFSET)rmd/src.mk
endif

ifeq ($(MHSI_CUNIT_TEST), YES)
include $(SOURCE_OFFSET)test/mhc_mock/src.mk
include $(SOURCE_OFFSET)test/mhsi_test/src.mk
endif

ifeq ($(MOCK_FULL_STACK_IBSI), on)
include $(SOURCE_OFFSET)demo/src.mk
endif


###################
# End of Makefile #
###################
