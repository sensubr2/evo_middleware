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

COMPONENT_C_FILES :=	campman.c
COMPONENT_C_FILES +=	ingestion.c
COMPONENT_C_FILES +=	substitution.c
COMPONENT_C_FILES +=	campman_parser.c
COMPONENT_C_FILES +=	campman_manager.c
COMPONENT_C_FILES +=	db_updater.c
COMPONENT_C_FILES +=	daily_cap_monitor.c
COMPONENT_C_FILES +=	file_updater.c

ifneq (,$(findstring ATM_CAMPMAN_DEBUG_ON,$(PROJECT_DEFINES)))
COMPONENT_C_FILES +=	debug_utils.c
endif

###################
# End of Makefile #
###################
