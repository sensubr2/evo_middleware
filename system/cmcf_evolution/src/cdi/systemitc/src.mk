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
ifeq ($(CMCF_INC_SYSTEM_ITC), used)

ifeq (cdi,$(DRIVERS_API))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cdi/systemitc/src/cmcf_systemitc.c
endif

endif

#------------- TEST FILES BELOW -------------#

ifeq ($(ENABLE_CMCF_TEST), used)

ifeq ($(CMCF_INC_SYSTEM_ITC), used)
ifeq (cdi,$(DRIVERS_API))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cdi/systemitc/test/systemitc_test.c
endif
endif

endif
###################
# End of Makefile #
###################
