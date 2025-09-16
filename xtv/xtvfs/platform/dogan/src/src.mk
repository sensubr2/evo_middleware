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

COMPONENT_C_FILES := ../../src/xhddlowdma.c ../../src/xi64h.c  
COMPONENT_C_FILES += platform_ver.c 
 

# Stubs per platform & project
ifdef XHDDLOWTESTABORTASYNCH_STUB
COMPONENT_C_FILES += ../../src/xhddlowtestabortasynch_stub.c
endif

ifdef XHDDLOWTESTEXECUTEONDISK_STUB
COMPONENT_C_FILES += ../../src/xhddlowtestexecuteondisk_stub.c
endif

ifdef XHDDLOWTESTABORT_STUB
COMPONENT_C_FILES += ../../src/xhddlowtestabort_stub.c
endif

ifdef XHDDLOWTESTGETINFO_STUB
COMPONENT_C_FILES += ../../src/xhddlowtestgetinfo_stub.c
endif
	
###################
# End of Makefile #
###################
