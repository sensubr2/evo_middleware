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


COMPONENT_C_FILES:=apicdb.c
ifeq ($(FEATURE_MHSI_SUPPORT),used)
COMPONENT_C_FILES+=cdbmhsi.c
else


ifeq ($(FEATURE_ADVANCE_SEARCH),used)
ifneq ($(FEATURE_EMD_SUPPORT),used)
COMPONENT_C_FILES+=cdbctrl.c
endif
COMPONENT_C_FILES+=cdbtask.c
ifeq ($(FEATURE_SARFT_SUPPORT),used)
COMPONENT_C_FILES+=ngbproggrid.c
else
ifneq ($(FEATURE_EMD_SUPPORT),used)
COMPONENT_C_FILES+=proggrid.c
endif
endif
COMPONENT_C_FILES+=advsearc.c
COMPONENT_C_FILES+=azsearch.c
COMPONENT_C_FILES+=cdbcomn.c
COMPONENT_C_FILES+=proggrid_common.c
ifneq ($(FEATURE_EMD_SUPPORT),used)
COMPONENT_C_FILES+=sidb.c
endif
endif

ifeq ($(FEATURE_EMD_SUPPORT),used)
COMPONENT_C_FILES+=cdbtask.c
COMPONENT_C_FILES+=advsearc.c
COMPONENT_C_FILES+=azsearch.c
COMPONENT_C_FILES+=cdbcomn.c
COMPONENT_C_FILES+=proggrid_common.c
endif


endif



###################
# End of Makefile #
###################
