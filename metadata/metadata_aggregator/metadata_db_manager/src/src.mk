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

-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk

COMPONENT_C_FILES += ma_db_callbacks.c
COMPONENT_C_FILES += ma_db_read.c
COMPONENT_C_FILES += ma_db_write.c
COMPONENT_C_FILES += ma_db_init.c
COMPONENT_C_FILES += ma_db.c
COMPONENT_C_FILES += ma_db_if.c
COMPONENT_C_FILES += ma_db_cmcf_util.c
COMPONENT_C_FILES += ma_db_task.c
COMPONENT_C_FILES += sql_stream_obj.c
COMPONENT_C_FILES += ma_db_port.c

###################
# End of Makefile #
###################
