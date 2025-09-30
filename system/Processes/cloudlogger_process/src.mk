#############################################################################
#  Copyright (c) 2023  : Synamedia Limited
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in Synamedia Limited without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  Makefile
#  Version      :  Initial Version
#  Type of file :  makefile
#  Description  :  Script to define C source files for compiling cloud logger
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision: 1.0 $$Author: vnagamai $$Date: 2023/06/24 18:08:00 $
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

LOCAL_MSG:= "************In cloudlogger Process Files *************"
    $(call WARNING, LOCAL_MSG)

COMPONENT_C_FILES+=main.c
###################
# End of Makefile #
###################
