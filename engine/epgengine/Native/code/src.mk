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
#  SOURCE_LOCATION      Source root directory
#
##############################################################################

include $(SOURCE_OFFSET)com/nds/src.mk

ifeq ($(STD_VM), on)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)dc_utils/stdvm/natdata_std.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)dc_utils/stdvm/natdata_stdutil.c
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)dc_utils/mchaivm/natdata_mchai.c
endif

ifeq ($(strip $(FEATURE_EPG_FREEZE_ON_ITV_TRANSITION)), used)
ifeq ($(strip $(FEATURE_FREEZED_JAVA_HEAP_COMPRESSION)), used)
include $(SOURCE_OFFSET)zlib/src.mk
endif
endif

ifeq ($(strip $(FEATURE_GIRGIT_MANAGER)), used)
ifeq ($(strip $(FEATURE_GiM_COMPRESSSION_SUPPORT)), used)
include $(SOURCE_OFFSET)zlib/src.mk
endif
endif

ifeq ($(strip $(FEATURE_ZLIB_COMPRESSION_SUPPORT)), used)
include $(SOURCE_OFFSET)zlib/src.mk
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)epgengver.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)natutil.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)natrputil.c

ifeq ($(strip $(FEATURE_GLOBAL_SEARCH)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)natsystemutil.c
else
ifeq ($(strip $(FEATURE_RICH_METADATA)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)natsystemutil.c
else
ifeq ($(strip $(FEATURE_METADATA_IMAGE_CACHING)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)natsystemutil.c
endif
endif
endif

###################
# End of Makefile #
###################
