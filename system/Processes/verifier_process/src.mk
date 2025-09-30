#############################################################################
#  Copyright (c) 2014 : Cisco Video Technologies India Pvt Ltd
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling verifier process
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

LOCAL_MSG:= "************In  Verifier Process Files *************"
    $(call WARNING, LOCAL_MSG)


COMPONENT_C_FILES+=main.c
COMPONENT_C_FILES+=verifier_server.c
COMPONENT_C_FILES+=verifier_client.c
COMPONENT_C_FILES+=ipc_glue.c
COMPONENT_C_FILES+=../common/process_priv.c
ifeq (used, $(strip $(FEATURE_ANALYTICS_LOGGER)))
COMPONENT_C_FILES+=../common/crashlogger.c
endif
###################
# End of Makefile #
###################

