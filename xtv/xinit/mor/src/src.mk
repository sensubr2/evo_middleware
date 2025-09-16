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

COMPONENT_C_FILES := xinit.c

ifneq (,$(findstring ENABLE_MIGRATION_OF_FUSION_TO_IVP,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += fusion_migration.c
endif

ifneq ($(NDS_PROJECT), harm_g4)
COMPONENT_C_FILES += xmwinit.c 
COMPONENT_C_FILES += xinit_bg_task.c 
endif

COMPONENT_C_FILES += ../../src/psc_lock.c ../../src/xtv_dispatcher.c

###################
# End of Makefile #
###################
