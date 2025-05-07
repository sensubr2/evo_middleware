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

ifeq ($(FEATURE_TELETEXT_MAGAZINE_DECODER),used)
#COMPONENT_C_FILES:=cappres.c
COMPONENT_C_FILES+=cappres_magazine_api.c
COMPONENT_C_FILES+=cappres_magazine_driver.c
COMPONENT_C_FILES+=cappres_magazine_p.c
COMPONENT_C_FILES+=cappres_magazine_pes.c
COMPONENT_C_FILES+=cwb_array.c
COMPONENT_C_FILES+=longlong.c
COMPONENT_C_FILES+=teletext_driver.c
COMPONENT_C_FILES+=ttx_idp_bloc.c
COMPONENT_C_FILES+=ttx_idp_decode.c
COMPONENT_C_FILES+=ttx_idp_main.c
COMPONENT_C_FILES+=ttx_idp_page.c
COMPONENT_C_FILES+=cappres_ttx_hamming.c
COMPONENT_C_FILES+=ttxt_if.c
COMPONENT_C_FILES+=systemutil_rbtree.c
endif

###################
# End of Makefile #
###################
