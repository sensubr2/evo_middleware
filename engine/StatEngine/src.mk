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

LOCAL_MSG:= "************In  StatisticEngine_files *************"
    $(call WARNING, LOCAL_MSG)

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/hp/platform/mw/src/secore.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/hp/platform/mw/src/sepersistentstore.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/hp/platform/mw/src/sehpquery.c
ifeq ($(FEATURE_SE_NVRAM_TLV), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/hp/platform/mw/src/senvramservices_tlv.c
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/hp/platform/mw/src/senvramservices.c
endif
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/hp/platform/mw/src/seffsservices.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/hp/platform/mw/src/setimer.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/seservices/src/sefeeder.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/seservices/src/seinit.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/seservices/src/sedbm.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/seservices/src/sequery.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/seservices/src/seconfig.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/seservices/src/seutil.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/seservices/src/feed.c

###################
# End of Makefile #
###################
