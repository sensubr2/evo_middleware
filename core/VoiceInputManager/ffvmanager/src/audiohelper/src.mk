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
ifeq ($(filter-out epg droid, $(APP)),)
COMPONENT_C_FILES+=$(FFV_SOURCE_OFFSET)audiohelper/xaudioipcclient.c
endif
ifeq ($(filter-out FFV, $(APP)), )
COMPONENT_C_FILES+=$(FFV_SOURCE_OFFSET)audiohelper/xaudioipcserver.c
COMPONENT_C_FILES+=$(FFV_SOURCE_OFFSET)audiohelper/xaudiohelperwrapper.c
endif


