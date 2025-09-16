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

ifeq ($(findstring XTVSER_FEATURE_EMD_SUPPORT, $(PROJECT_DEFINES)), XTVSER_FEATURE_EMD_SUPPORT)
COMPONENT_C_FILES :=	xdb_xdat.c cache.c dbport.c dbutil.c dbpower.c index.c tbl_emd.c xdb.c roll.c
else
COMPONENT_C_FILES :=	xdb_xdat.c cache.c dbport.c dbutil.c dbpower.c index.c tbl.c xdb.c roll.c
endif
###################
# End of Makefile #
###################
