#############################################################################
# Copyright (c) Synamedia Limited 
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in Synamedia Limited. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  List of C sources for xbt stack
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

COMPONENT_C_FILES :=
COMPONENT_C_FILES+=$(SOURCE_OFFSET)btmanager.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)btmdispatcher.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)btmresponse.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)btmadapters.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)btmrdevice.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)btmhidservice.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)btmheadset.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)btmhci.c
