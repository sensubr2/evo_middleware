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

COMPONENT_C_FILES:=ndldapi.c
COMPONENT_C_FILES+=ndldcrc.c
COMPONENT_C_FILES+=ndldend.c
COMPONENT_C_FILES+=ndlderr.c

ifeq ($(FEATURE_BSLCOMM_DEVICE_SUPPORT),used)
COMPONENT_C_FILES+=ndld_bslcomm_fdca.c
else
COMPONENT_C_FILES+=ndldfdca.c
endif

ifeq ($(FEATURE_FLASH_HEADER_DEVICE_UNSUPPORTED),used)
COMPONENT_C_FILES+=ndldvi.c
else
COMPONENT_C_FILES+=ndldflsh.c
endif

COMPONENT_C_FILES+=ndldtask.c
COMPONENT_C_FILES+=ndldver.c

ifeq ($(FEATURE_MGW_IPC_SW_DLD_SERVER_SUPPORT), used)
COMPONENT_C_FILES+=ndldmgw.c
endif

ifeq ($(FEATURE_MGW_IPC_SW_DLD_CLIENT_SUPPORT), used)
COMPONENT_C_FILES+=ndldipc.c
endif

###################
# End of Makefile #
###################
