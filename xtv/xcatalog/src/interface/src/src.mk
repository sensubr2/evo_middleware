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
COMPONENT_C_FILES := view_msdb.c search_msdb.c program_msdb.c properties_msdb.c skip_points_msdb.c addins.c ctlg_wl.c  ctlg_obj.c
else 
COMPONENT_C_FILES := view.c search.c program.c properties.c skip_points.c addins.c ctlg_wl.c  ctlg_obj.c
endif

###################
# End of Makefile #
###################
