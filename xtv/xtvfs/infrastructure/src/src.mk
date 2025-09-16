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
ifeq ($(FEATURE_DAI_ZAPPER), used)
COMPONENT_C_FILES := xi64.c
else
COMPONENT_C_FILES :=  portkern.c util.c xdbg_printf.c xi64.c pushsem.c infrastructure_ver.c
COMPONENT_C_FILES +=  ClusterBuffer.c xbit.c XtvfsProc.c
COMPONENT_C_FILES +=  driver_stubs.c platform_testssupport.c ndstime.c ndstask.c primary_driver_stubs.c XtvfsMessageMultiContainer.c

# Seperating between the ms (windows) platform, xtvfs format, xtvfs utility,(ansisysdate.c)
# and all other platforms(getsysdate.c)
# excepting FUSION, which doesn't use this src.mk file
 $(warning WARNING COMPONENT_NAME = $(COMPONENT_NAME))
ifeq ($(PLATFORM), ms)  
 COMPONENT_C_FILES += ansisysdate.c
 $(warning WARNING using ansisysdate.c)
else 
ifeq ($(COMPONENT_NAME),xtvfs_format)
  COMPONENT_C_FILES += ansisysdate.c
  $(warning WARNING using ansisysdate.c)
else 
ifeq ($(COMPONENT_NAME),xtvfs_utils)
  COMPONENT_C_FILES += ansisysdate.c
  $(warning WARNING using ansisysdate.c)
else
  COMPONENT_C_FILES += getsysdate.c
  $(warning WARNING using getsysdate.c)
endif
endif
endif
endif

###################
# End of Makefile #
###################
