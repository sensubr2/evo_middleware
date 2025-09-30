#############################################################################
#  Copyright (c) 2017 : Cisco Video Technologies India Pvt Ltd.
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

COMPONENT_C_FILES:=src/moca_api.c
COMPONENT_C_FILES+=src/moca_lib_interface.c
COMPONENT_C_FILES+=src/moca_task.c
COMPONENT_C_FILES+=src/moca_cfg.c
COMPONENT_C_FILES+=src/moca_mgr.c
COMPONENT_C_FILES+=src/moca_event_handler.c
COMPONENT_C_FILES+=src/moca_app_services.c
###################
# End of Makefile #
###################

