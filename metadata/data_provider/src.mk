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

COMPONENT_C_FILES:=src/dp_api.c

ifeq ($(FEATURE_EMD_SUPPORT),used))
    COMPONENT_C_FILES+=src/dp_cfg.c
    COMPONENT_C_FILES+=src/dp_util.c
endif

ifeq ($(FEATURE_HTTP_SERVER),used)
ifeq ($(FEATURE_EPG_ADS),used))
COMPONENT_C_FILES+=src/dp_file_server.c
else
ifeq ($(FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM),used))
COMPONENT_C_FILES+=src/dp_file_server.c
endif
endif
endif

###################
# End of Makefile #
###################

