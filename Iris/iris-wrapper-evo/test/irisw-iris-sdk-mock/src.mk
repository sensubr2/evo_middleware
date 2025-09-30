#############################################################################
#  Copyright (c) 2020  : SYNAMEDIA
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in SYNAMEDIA Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  C source files for CUNIT FILES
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
#  $(DAI_ROOT)                        Offset from the source location
#
##############################################################################

ifeq ($(strip $(IRIS_CLIENT_PLUGIN_ARCH)), used)
COMPONENT_C_FILES+=iris-sdkif-mock.c
COMPONENT_C_FILES+=iris-plugin-api-mock.c
COMPONENT_C_FILES+=iris-client-api-mock.c
endif

COMPONENT_C_FILES+=iris-impl-test-irisapi-mock.c

###################
# End of Makefile #
###################
