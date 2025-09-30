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

ifeq (used, $(strip $(ATM_MPL_CONTENT_STUB)))
COMPONENT_C_FILES := atm_mpl_content_stub.c
COMPONENT_C_FILES += atm_mpl_content_pcat_stub.c
else
ifeq ($(findstring ENABLE_DAI_SCD,$(COMPONENT_CC_DEFINES)),ENABLE_DAI_SCD)
COMPONENT_C_FILES := atm_mpl_content_scd.c 
COMPONENT_C_FILES += atm_mpl_content_pcat_scd.c 
else
COMPONENT_C_FILES := atm_mpl_content.c 
COMPONENT_C_FILES += atm_mpl_content_pcat.c
endif
endif

###################
# End of Makefile #
###################
