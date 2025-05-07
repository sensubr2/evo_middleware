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


###############################################################################

COMPONENT_C_FILES:=Basic.c

COMPONENT_C_FILES+=Console.c
COMPONENT_C_FILES+=CUError.c
COMPONENT_C_FILES+=MyMem.c
COMPONENT_C_FILES+=TestDB.c
COMPONENT_C_FILES+=TestRun.c
COMPONENT_C_FILES+=Util.c
##Commented out compilation of below file since it introduce compile error on HDI plastform, due to fopen##
ifeq ($(DRIVERS_API),cdi)
COMPONENT_C_FILES+=Automated.c
##COMPONENT_C_FILES+=Curses.c
endif

###############################################################################

###################
# End of Makefile #
###################
