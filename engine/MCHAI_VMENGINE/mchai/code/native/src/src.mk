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
#  SOURCE_LOCATION      Source root directory
#
##############################################################################

include $(SOURCE_OFFSET)native/src/java/src.mk

COMPONENT_C_FILES+=$(SOURCE_OFFSET)native/src/load.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)native/src/mchai.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)native/src/mchai_reflect.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)native/src/nat_intf.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)native/src/native.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)native/src/platform.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)native/src/startup.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)native/src/swap.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)native/src/vm_profiling.c
ifeq ($(strip $(FEATURE_MCHAI_DEBUGGER)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)native/src/jdwp.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)native/src/jdwp_debug.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)native/src/jni.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)native/src/jvmdi.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)native/src/tcpJDWP.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)native/src/jdwp_comms.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)native/src/ReHeatCommand.c
endif

###################
# End of Makefile #
###################
