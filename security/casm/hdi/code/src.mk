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

COMPONENT_C_FILES+=$(SOURCE_OFFSET)hdi/code/cica.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)hdi/code/cidt.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)hdi/code/cihc.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)hdi/code/cimmicb.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)hdi/code/cimmimgr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)hdi/code/cinvram.c

##FOR_PCLINT=cica.c
##FOR_PCLINT=cidt.c
##FOR_PCLINT=cihc.c
##FOR_PCLINT=cimmicb.c
##FOR_PCLINT=cimmimgr.c
##FOR_PCLINT=cinvram.c

###################
# End of Makefile #
###################
