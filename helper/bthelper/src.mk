#############################################################################
#  Copyright (c) 2016  : CISCO
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in CISCO Ltd. without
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
include $(SOURCE_OFFSET)helper/src.mk

ifeq ($(BLUEZ_VERSION), 4.x)
include $(SOURCE_OFFSET)bluez4/src/src.mk
else
ifeq ($(BLUEZ_VERSION), 5.x)
include $(SOURCE_OFFSET)bluez5/src/src.mk
else
ifeq ($(BLUEZ_VERSION), MTKSDK)
include $(SOURCE_OFFSET)mtksdk/src/src.mk
endif
endif
endif

