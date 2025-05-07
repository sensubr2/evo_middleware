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
ifeq (debug, $(NDS_BUILD_TYPE))
COMPONENT_C_FILES:=debug_init.c
endif
COMPONENT_C_FILES+=jhost_init.c
COMPONENT_C_FILES+=jinit.c
COMPONENT_C_FILES+=jos_bus.c
COMPONENT_C_FILES+=jos_device.c
COMPONENT_C_FILES+=jos_driver.c
COMPONENT_C_FILES+=jos_entry.c
COMPONENT_C_FILES+=jos_general.c
COMPONENT_C_FILES+=jos_mem.c
COMPONENT_C_FILES+=jos_sync.c
COMPONENT_C_FILES+=jos_mbuf.c


###################
# End of Makefile #
###################
