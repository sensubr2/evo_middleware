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
#  COMPONENT_C_FILES    Exported list of ".c" & ".cpp" files to be compiled,
#                       including relative path
#
##############################################################################

-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk

COMPONENT_C_FILES += ncm.c
COMPONENT_C_FILES += ncm_comm.c
COMPONENT_C_FILES += ncm_msg.c
#COMPONENT_C_FILES += evolution_ncm_set_static_config_test.c

###################
# End of Makefile #
###################
