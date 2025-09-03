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

COMPONENT_C_FILES:=devmon.c
COMPONENT_C_FILES+=ehci.c
COMPONENT_C_FILES+=ehci_local.c
COMPONENT_C_FILES+=ohci.c
COMPONENT_C_FILES+=ohci_local.c
COMPONENT_C_FILES+=root_hub.c
COMPONENT_C_FILES+=ucompdev.c
COMPONENT_C_FILES+=uhub.c
COMPONENT_C_FILES+=usb.c
COMPONENT_C_FILES+=usb_quirks.c
COMPONENT_C_FILES+=usb_subr.c
COMPONENT_C_FILES+=usbdi.c
COMPONENT_C_FILES+=usbdi_util.c
COMPONENT_C_FILES+=xfrag.c

###################
# End of Makefile #
###################
