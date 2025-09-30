#############################################################################
#  Copyright (c) 2015  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Version      :  1.0
#  Author       :  Dilip K
#  Type of file :  makefile
#  Project      :  PPM
#  Description  :  Script to define C source files for compiling PPS plugin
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

COMPONENT_C_FILES:=src/dbo_pps_if.c
COMPONENT_C_FILES+=src/dbo_pps_log.c
COMPONENT_C_FILES+=src/dbo_pps_task.c
COMPONENT_C_FILES+=src/dbo_pps_set_filter_params.c
COMPONENT_C_FILES+=src/dbo_pps_search_handler.c
COMPONENT_C_FILES+=src/dbo_pps_search.c

###################
# End of Makefile #
###################

