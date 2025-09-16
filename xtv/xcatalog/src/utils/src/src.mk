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


ifeq ($(MSDB), on)
COMPONENT_C_FILES := appfunc_msdb.c ctlg_virtual.c event.c ctlg_utils_msdb.c proputils_msdb.c ctlg_pbag.c
else 
COMPONENT_C_FILES := appfunc.c ctlg_virtual.c event.c ctlg_utils.c proputils.c ctlg_pbag.c
endif 



## FIT feature ##
ifneq (,$(findstring XTVSER_FEATURE_FIT_SUPPORT,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += fake_event.c
endif


###################
# End of Makefile #
###################
