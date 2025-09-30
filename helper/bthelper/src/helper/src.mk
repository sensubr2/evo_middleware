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
COMPONENT_C_FILES+=$(SOURCE_OFFSET)helper/xbt.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)helper/xbthandler.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)helper/xbtdebug.c
ifeq ($(findstring BT, $(ALL_PROCESS)),BT)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)helper/xbtclient.c
endif
endif

