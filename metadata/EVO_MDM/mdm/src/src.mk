#############################################################################
#  Copyright (c) 2011  : NDS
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

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mdm_version.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/common/src/mdm_api_common.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/common/src/mdm_client_common.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/common/src/mdm_controller.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/common/src/mdm_utils.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/agents/src/mdm_mda_interface.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/cache_mgr/src/mdm_cache_mgr.c

ifeq ($(MDM_ONDEMAND_ENABLED),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/richui/src/mdm_api_ondemand.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/richui/src/mdm_rmd_client_interface.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/richui/src/mdm_rmd_client_internal.c
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/stubs/mdm_ondemand_stubs.c
endif

ifeq ($(FEATURE_IP_CMDC_CLIENT),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/agents/src/mdm_mda_cmdc.c
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/stubs/mdm_mda_cmdc_stubs.c
endif

ifeq ($(MDM_MRDVR_ENABLED),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/agents/src/mdm_mda_mrdvr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/common/src/mdm_mrdvr_ext.c
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/stubs/mdm_mda_mrdvr_stubs.c
endif

# Use Media/Metadata aggregator interface
ifeq ($(MDM_MRDVR_CACHE_ENABLED),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/agents/src/mdm_mda_cache.c
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/stubs/mdm_mda_cache_stubs.c
endif


ifeq ($(FEATURE_PCDB_SUPPORT),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/agents/src/mdm_mda_pcdb_interface.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/agents/src/mdm_mda_pcdb_internal.c
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/stubs/mdm_mda_pcdb_stubs.c
endif

ifeq ($(IMAGE_CACHING),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/common/src/mdm_api_imagemanager.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/common/src/mdm_mdxcim_interface.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/common/src/mdm_dbe_sqlite.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/common/src/mdm_storage.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/agents/src/mdm_mda_http.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/common/src/mdm_storage_hdd.c
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/stubs/mdm_common_stubs.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/stubs/mdm_mda_http_stubs.c
endif


ifeq ($(FEATURE_CHANNEL_LOGO),IP)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/chl/src/mdm_chl_cm_client.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/chl/src/mdm_dbe_chl.c
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/stubs/mdm_chllogo_stubs.c
endif

ifeq ($(FEATURE_VOD_PHASE3), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/vod/src/mdm_vod_cm_client.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/vod/src/mdm_dbe_vod.c
else
ifeq ($(FEATURE_MDM_THUMBNAIL_CACHING),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/tnl/src/mdm_tnl_cm_client.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/tnl/src/mdm_dbe_tnl.c
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/stubs/mdm_thumbnail_stubs.c
endif
endif

ifeq ($(FEATURE_ENC),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/enc/enc_core.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/enc/enc_handler.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/enc/enc_store.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/enc/enc_toc_sqlite.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/enc/enc_task.c
ifeq ($(FEATURE_IBSI_RMD),on)
ifneq ($(DISABLE_ENC_HOUSE_KEEPING_SUPPORT),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/enc/enc_housekeeping.c
endif
endif
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/enc/enc_service_logo_toc.c
endif

##FOR_PCLINT=common/src/mdm_api_common.c
##FOR_PCLINT=common/src/mdm_client_common.c
##FOR_PCLINT=common/src/mdm_controller.c
##FOR_PCLINT=common/src/mdm_utils.c
##FOR_PCLINT=agents/src/mdm_mda_interface.c
##FOR_PCLINT=cache_mgr/src/mdm_cache_mgr.c
##FOR_PCLINT=richui/src/mdm_api_ondemand.c
##FOR_PCLINT=richui/src/mdm_rmd_client_interface.c
##FOR_PCLINT=richui/src/mdm_rmd_client_internal.c
##FOR_PCLINT=stubs/mdm_ondemand_stubs.c
##FOR_PCLINT=agents/src/mdm_mda_cmdc.c
##FOR_PCLINT=stubs/mdm_mda_cmdc_stubs.c
##FOR_PCLINT=agents/src/mdm_mda_mrdvr.c
##FOR_PCLINT=common/src/mdm_mrdvr_ext.c
##FOR_PCLINT=stubs/mdm_mda_pcdb_stubs.c
##FOR_PCLINT=common/src/mdm_api_imagemanager.c
##FOR_PCLINT=common/src/mdm_mdxcim_interface.c
##FOR_PCLINT=common/src/mdm_dbe_sqlite.c
##FOR_PCLINT=common/src/mdm_storage.c
##FOR_PCLINT=agents/src/mdm_mda_http.c
##FOR_PCLINT=common/src/mdm_storage_hdd.c
##FOR_PCLINT=stubs/mdm_common_stubs.c
##FOR_PCLINT=stubs/mdm_mda_http_stubs.c
##FOR_PCLINT=chl/src/mdm_chl_cm_client.c
##FOR_PCLINT=chl/src/mdm_dbe_chl.c
##FOR_PCLINT=stubs/mdm_chllogo_stubs.c
##FOR_PCLINT=tnl/src/mdm_tnl_cm_client.c
##FOR_PCLINT=tnl/src/mdm_dbe_tnl.c
##FOR_PCLINT=stubs/mdm_thumbnail_stubs.c
