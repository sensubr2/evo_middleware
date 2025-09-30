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

#general src files:
COMPONENT_C_FILES :=
COMPONENT_C_FILES += hotplug_version.c 
COMPONENT_C_FILES += hotplug_helper.c 
ifneq (,$(filter HOTPLUG_SUPPORTED, $(COMPONENT_CC_DEFINES)))
ifneq (STBS, $(findstring STBS, $(NDS_PLATFORM)))
ifneq (FLIP, $(findstring FLIP, $(NDS_PLATFORM)))
COMPONENT_C_FILES += hotplug_realpath.c 
COMPONENT_C_FILES += hotplug_handler.c
COMPONENT_C_FILES += hotplug_process_2_6_18.c
COMPONENT_C_FILES += hotplug_special_dev.c
COMPONENT_C_FILES += hotplug_subsystem_v1.c
endif
endif
endif
#platform specific src files:
