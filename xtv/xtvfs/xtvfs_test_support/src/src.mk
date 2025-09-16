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

COMPONENT_C_FILES :=  xtvfs_fragmentation_util.c BadSector_util.c logger.c xtvfs_internal_test_support.c 
COMPONENT_C_FILES += nds_ATA_Wrapper.c LowLevelSupport.c
# we currently avoid compiling dats in WIN because xtvfs_utils is not supported in WIN  
ifneq ($(PLATFORM), ms) 
COMPONENT_C_FILES += device_access_test_support.c
endif
###################
# End of Makefile #
###################
