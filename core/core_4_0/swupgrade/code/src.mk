#############################################################################
#  Copyright (c) 2005  : CISCO Systems inc
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in CISCO Systems inc. without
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


COMPONENT_C_FILES+=swupgradeservice.cpp
COMPONENT_C_FILES+=swupgradeservice_proxy.cpp

COMPONENT_C_FILES+=api_dev_swupgrade.c
COMPONENT_C_FILES+=swupgrade_session.c
COMPONENT_C_FILES+=swupgrade_rfremote.c
COMPONENT_C_FILES+=swupgrade.c
###################
# End of Makefile #
###################
