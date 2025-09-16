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
COMPONENT_C_FILES := platform_ver.c ../../src/xi64h.c
else
COMPONENT_C_FILES := platform_ver.c ../../src/xi64h.c
COMPONENT_C_FILES += xtvhdlinux.c xhddpower.c


ifeq ($(COMPONENT_NAME), xtvfs_format)
  COMPONENT_C_FILES += ../../src/xdatstubs.c
  COMPONENT_C_FILES += linux_os.c p_msg.c p_sema.c XHddLowTestStubs.c taskhandlestub.c
else 
ifeq ($(COMPONENT_NAME), xtvfs_utils)
  COMPONENT_C_FILES += ../../src/xdatstubs.c
  COMPONENT_C_FILES += linux_os.c p_msg.c p_sema.c XHddLowTestStubs.c taskhandlestub.c
else 
ifeq ($(BUILD_SYSTEM), FUSION)
  COMPONENT_C_FILES += ../../src/xdatstubs.c
endif
endif
endif
endif

###################
# End of Makefile #
###################
