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

ifeq (cdi,$(DRIVERS_API))

ifeq ($(CMCF_INC_SYSTEMUTIL_MUTEX), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cdi/systemutil/src/cmcf_systemutil_mutex.c
endif

ifeq ($(CMCF_INC_SYSTEMUTIL_THREAD), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cdi/systemutil/src/cmcf_systemutil_thread.c
endif

ifeq ($(CMCF_INC_SYSTEMUTIL_COND_VARIABLE), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cdi/systemutil/src/cmcf_systemutil_cond.c
endif

ifeq ($(CMCF_INC_SYSTEM_LOCATOR), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cdi/systemutil/src/cmcf_systemutil_cond.c
endif

endif

#------------- TEST FILES BELOW -------------#

ifeq ($(ENABLE_CMCF_TEST), used)

ifeq (cdi,$(DRIVERS_API))

ifeq ($(CMCF_INC_SYSTEMUTIL_COND_VARIABLE), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cdi/systemutil/test/system_cnvariable_test.c
endif


ifeq ($(CMCF_INC_SYSTEMUTIL_MUTEX), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cdi/systemutil/test/systemmutex_test.c
endif


endif
endif

###################
# End of Makefile #
###################
