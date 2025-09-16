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
#  Description  :  Script to define C source files for compiling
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
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled,
#                       including relative path
#
##############################################################################

COMPONENT_C_FILES := gms.c gms_alarm.c gms_conn.c gms_misc.c gms_program.c gms_sems.c gms_setup.c gms_time.c stubs_xtt367.c
COMPONENT_C_FILES += temp_stubs.c gms_time_utils.c

ifeq ($(MIDDLEWARE),otv) 
COMPONENT_C_FILES += stubs_opentvx.c stubs_ocp.c gms_locator_otv.c
else
COMPONENT_C_FILES += gms_locator_core.c
endif

###################
# End of Makefile #
###################
