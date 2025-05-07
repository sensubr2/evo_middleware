##############################################################################
#  Copyright (c) 2023  : Synamedia Ltd
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in Synamedia Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling this
#                  subcomponent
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

COMPONENT_C_FILES:=

# For now, we assume IRIS_LIVE is required by default for IRIS_CLIENT so we
# do not check if IRIS_LIVE enabled. Once IRIS 2.0 integration complete, we
# can add this check if needed.
COMPONENT_C_FILES+=xcon_iris_live.c
ifeq ($(strip $(IRIS_DATA)),used)
    COMPONENT_C_FILES+=xcon_iris_null.c
endif
COMPONENT_C_FILES+=xcon_iris_dmx_res.c
###################
# End of Makefile #
###################
