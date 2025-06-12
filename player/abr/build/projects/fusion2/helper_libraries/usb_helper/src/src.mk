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

COMPONENT_C_FILES :=
COMPONENT_C_FILES += usb_helper.c
ifneq (,$(filter HOTPLUG_SUPPORT, $(FUSION_PROFILE_DEFINES)))
ifneq (STBS, $(findstring STBS, $(NDS_PLATFORM)))
COMPONENT_C_FILES += usb_helper_ex.c
endif
endif

ifneq (,$(filter USB_SUPPORT, $(FUSION_PROFILE_DEFINES)))
ifneq (STBS, $(findstring STBS, $(NDS_PLATFORM)))
COMPONENT_C_FILES += usb_helper_ex.c
endif
endif


