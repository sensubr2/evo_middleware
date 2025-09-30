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
#  Author       :  MAHIND PG
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling PVR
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
##############################################################################

COMPONENT_C_FILES+=src/ppvr_if.c
COMPONENT_C_FILES+=src/ppvr_task.c
COMPONENT_C_FILES+=src/ppvr_search_handler.c
COMPONENT_C_FILES+=src/ppvr_ac_search_handler.c
COMPONENT_C_FILES+=src/ppvr_search_util.c
COMPONENT_C_FILES+=src/dbo_pvr_db.c

###################
# End of Makefile #
###################

