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
#  Description  :  List of C sources for ffv stack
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
#  FFV_SOURCE_OFFSET                        Offset from the source location
#
##############################################################################

COMPONENT_C_FILES :=
ifeq ($(filter-out epg droid, $(APP)),)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)voiceinputmanager.c
include $(SOURCE_OFFSET)../test/src.mk
endif
include $(FFV_SOURCE_OFFSET)audiohelper/src.mk
include $(FFV_SOURCE_OFFSET)echohelper/src.mk
include $(FFV_SOURCE_OFFSET)ffvipc/src.mk
include $(FFV_SOURCE_OFFSET)ffvmgr/src.mk
include $(FFV_SOURCE_OFFSET)debug/src.mk
