#############################################################################
#  Copyright (c) 2014  : NDS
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
#  Author       :  Raviteja K
#  Type of file :  makefile
#  Project      :  
#  Description  :  Script to define C source files for compiling JSON Parser Util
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

COMPONENT_C_FILES:=src/json_parser_util_api.c
COMPONENT_C_FILES+=src/json_parser_util_int.c

###################
# End of Makefile #
###################


