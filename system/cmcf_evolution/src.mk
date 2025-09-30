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

COMPONENT_C_FILES:=cmcf_version.c
COMPONENT_C_FILES+=cmcf_mutex_init.c

include src/common/systemlocator/src.mk
include src/common/systemstring/src.mk
include src/common/systemlang/src.mk
include src/common/systemconfig/src.mk
include src/common/systemalarm/src.mk
include src/common/systemtime/src.mk
include src/common/dbengine/src.mk
include src/common/diag/src.mk
include src/common/memman/src.mk
include src/common/systemutil/src.mk
include src/common/systemobject/src.mk

ifeq ($(FEATURE_TIME_PROBE), used)
include src/common/timeprobe/src.mk
endif

ifeq (cdi,$(DRIVERS_API))
include src/cdi/systemutil/src.mk
include src/cdi/systemitc/src.mk
else
include src/hdi/systemutil/src.mk
include src/hdi/unistd/src.mk
include src/hdi/systemitc/src.mk
include src/hdi/semaphore/src.mk
endif

###################
# End of Makefile #
###################

