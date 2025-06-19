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
#  Description  :  Script to define C source files for compiling mhsi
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

LOCAL_MSG:= "************In Storageutil_files *************"
COMPONENT_C_FILES+=$(SOURCE_OFFSET)storage_version.c

ifeq ($(strip $(FEATURE_EPGE_NVRAM_TLV_FORMAT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/nvram/code/nvram_tlv.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/nvram/code/nvmap.c
ifdef EPGE_TLV_NVRAM_MAPPER
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/nvram/code/tlvmapper/tlvmap.c
endif
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/nvram/code/nvram.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/nvram/code/nvmapper/engnvmapper.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/nvram/code/nvmapper/nvrammapper.c
ifeq ($(strip $(FEATURE_EPGE_NVRAM_MAPPER)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/nvram/code/nvmapper/jepgnvmapper/jepgnvmapper.c
endif
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/storage_api.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/storage_config.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/nvram/code/nvutil.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/nvram/code/nvrecover.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/nvram/code/nvreset.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/flash/code/storage_ffs.c

ifeq ($(CUSTOMER), HATHWAY)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/nvram/code/nvmapper/jepgnvmapper/legacy/jnvmap_hath.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/nvram/code/nvmapper/nonjepgnvmapper/hathway/nonjepgnvmapper.c
endif

ifeq ($(CUSTOMER), DENZapper)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/nvram/code/nvmapper/jepgnvmapper/legacy/jnvmap_den.c
endif

ifeq ($(CUSTOMER), Akado)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/nvram/code/nvmapper/jepgnvmapper/legacy/jnvmap_akado.c
endif

ifeq ($(CUSTOMER_CONFIG), GETSDPVR)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/nvram/code/nvmapper/nonjepgnvmapper/get_sdpvr/nonjepgnvmapper.c
endif

ifeq ($(CUSTOMER), DBSSDPVR)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/nvram/code/nvmapper/nonjepgnvmapper/dbs_sdpvr/nonjepgnvmapper.c
endif

ifeq (used, $(strip $(FEATURE_EPGE_CUSTOM_NVRAM_MAPPER)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/nvram/code/tlvmapper/$(CUSTOMER)/$(TARGET)/custommap.c
endif

###################
# End of Makefile #
###################
