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

#COMPONENT_C_FILES=block_dev.c
COMPONENT_C_FILES=bus.c
COMPONENT_C_FILES+=entry.c
COMPONENT_C_FILES+=general.c
COMPONENT_C_FILES+=jungo_x_nds_if.c
COMPONENT_C_FILES+=acm_dev.c
COMPONENT_C_FILES+=net_dev.c
ifeq ($(NDS_CHIPSET),5202)
COMPONENT_C_FILES+=hal_st5202.c
else
ifeq ($(NDS_CHIPSET),5211)
COMPONENT_C_FILES+=hal_st5202.c
else
ifeq ($(NDS_CHIPSET),BCM7454)
COMPONENT_C_FILES+=hal_bcm7454.c
else
ifeq ($(NDS_CHIPSET),BCM7324)
COMPONENT_C_FILES+=hal_bcm7324.c
else
ifeq ($(NDS_CHIPSET),BCM7400S_LE)
COMPONENT_C_FILES+=hal_bcm7324.c
endif
endif
endif
endif
endif


COMPONENT_C_FILES+=mem.c
COMPONENT_C_FILES+=stdlib.c
COMPONENT_C_FILES+=sync.c


###################
# End of Makefile #
###################
