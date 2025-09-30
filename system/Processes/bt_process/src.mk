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
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

LOCAL_MSG:= "************In  BT Process Files *************"
    $(call WARNING, LOCAL_MSG)


COMPONENT_C_FILES+=main.c
ifneq ($(FEATURE_BLUETOOTH_RCU_UEI), used)
COMPONENT_C_FILES+=btipc_server.c
endif
COMPONENT_C_FILES+=../common/processmonitor.c
COMPONENT_C_FILES+=../common/process_priv.c


###################
# End of Makefile #
###################
