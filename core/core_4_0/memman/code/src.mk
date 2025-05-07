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
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  SOURCE_OFFSET                        Offset from the source location
#
##############################################################################

COMPONENT_C_FILES:=apimem.c
COMPONENT_C_FILES+=cmmtask.c
COMPONENT_C_FILES+=compact.c
COMPONENT_C_FILES+=discard.c
COMPONENT_C_FILES+=init.c
COMPONENT_C_FILES+=lock.c
COMPONENT_C_FILES+=mcompact.c
COMPONENT_C_FILES+=mdiscard.c
COMPONENT_C_FILES+=mlock.c
COMPONENT_C_FILES+=mrelease.c
COMPONENT_C_FILES+=mrequest.c
COMPONENT_C_FILES+=mstats.c
COMPONENT_C_FILES+=mw_mem.c
COMPONENT_C_FILES+=owner.c
COMPONENT_C_FILES+=pdyn.c
COMPONENT_C_FILES+=prelease.c
COMPONENT_C_FILES+=prequest.c
COMPONENT_C_FILES+=release.c
COMPONENT_C_FILES+=request.c
COMPONENT_C_FILES+=setdisc.c
COMPONENT_C_FILES+=shrink.c
COMPONENT_C_FILES+=stats.c

ifeq ($(CORE_FUTURE_USE),used)
COMPONENT_C_FILES+=mowner.c
COMPONENT_C_FILES+=msetdisc.c
COMPONENT_C_FILES+=mshrink.c
endif

ifeq ($(FEATURE_DLMM_HEAP_SUPPORT),used)
COMPONENT_C_FILES+=dlbucket.c
COMPONENT_C_FILES+=dlmalloc.c
COMPONENT_C_FILES+=dlcommon.c
COMPONENT_C_FILES+=dlapiheap.c
#COMPONENT_C_FILES+=dlcoreheap.c
#COMPONENT_C_FILES+=dlheapstats.c
else
COMPONENT_C_FILES+=heap.c
endif

ifeq ($(CMI_MEMORY_USAGE_STAT),used)
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/memman/test/src.mk
endif

###################
# End of Makefile #
###################
