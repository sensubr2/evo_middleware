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

COMPONENT_C_FILES:=adam.c
COMPONENT_C_FILES+=api_eve.c
COMPONENT_C_FILES+=api_net.c
COMPONENT_C_FILES+=api_nvod.c
COMPONENT_C_FILES+=apipseud.c
ifeq ($(FEATURE_SECTION_FILTER_SUPPORT),used)
COMPONENT_C_FILES+=apisectn.c
endif
ifneq ($(FEATURE_IP_MULTI_PROCESS_ENV_SUPPORT),used)
COMPONENT_C_FILES+=apiprov.c
endif
COMPONENT_C_FILES+=apiserv.c
COMPONENT_C_FILES+=apisienq.c
COMPONENT_C_FILES+=bat_nq.c
COMPONENT_C_FILES+=batnitnq.c

ifeq ($(FEATURE_CORE_DSMCC_OPEN_FILTER),used)
COMPONENT_C_FILES+=dsm_biop_of.c
COMPONENT_C_FILES+=dsm_nq_of.c
else
COMPONENT_C_FILES+=dsm_biop.c
COMPONENT_C_FILES+=dsm_nq.c
endif

COMPONENT_C_FILES+=dsm_trg.c

ifeq ($(FEATURE_CORE_DSMCC_OPEN_FILTER),used)
COMPONENT_C_FILES+=dsm_util_of.c
else
COMPONENT_C_FILES+=dsm_util.c
endif

ifneq ($(DISABLE_DVBSI),used)
COMPONENT_C_FILES+=eitevent.c
COMPONENT_C_FILES+=huffman.c
COMPONENT_C_FILES+=hufftask.c
COMPONENT_C_FILES+=content_list.c
COMPONENT_C_FILES+=dvbsi_content_list.c
endif
COMPONENT_C_FILES+=eitpf_nq.c
ifneq ($(FEATURE_EMD_SUPPORT),used)
ifeq ($(FEATURE_EXT_EVENT_INFO),used)
ifeq ($(FEATURE_MHSI_SUPPORT), used)
COMPONENT_C_FILES+=eitsc_nq_ex.c
endif
endif
COMPONENT_C_FILES+=eitsc_nq.c
endif
COMPONENT_C_FILES+=enqutils.c
COMPONENT_C_FILES+=eve.c
ifeq ($(FEATURE_NVOD),used)
COMPONENT_C_FILES+=mangnvod.c
endif
COMPONENT_C_FILES+=mos_nq.c
COMPONENT_C_FILES+=nit_nq.c
COMPONENT_C_FILES+=oct_nq.c
COMPONENT_C_FILES+=pat_nq.c
COMPONENT_C_FILES+=pdt_nq.c
COMPONENT_C_FILES+=pmt_nq.c
COMPONENT_C_FILES+=pmt_r_nq.c
COMPONENT_C_FILES+=oct_nq.c
COMPONENT_C_FILES+=sdt_nq.c
COMPONENT_C_FILES+=tdt_nq.c
ifeq ($(findstring ENABLE_CONFIG_DOC_SUPPORT,$(COMPONENT_CC_DEFINES)),ENABLE_CONFIG_DOC_SUPPORT)
COMPONENT_C_FILES+=cfgdc_nq.c
endif


ifeq ($(FEATURE_UPNP_MEDIASERVER), used)
COMPONENT_C_FILES+=eitdb_norm.c
endif

COMPONENT_C_FILES+=core_cmdc_configure.c

ifeq ($(FEATURE_HBBTV_AIT_SUPPORT),used)
COMPONENT_C_FILES+=ait_nq.c
endif

ifeq ($(FEATURE_NPVR_SUPPORT),used)
COMPONENT_C_FILES+=core_server_config.c
else
ifeq ($(FEATURE_VOD_CATALOGUE_ID_FROM_UPM_SUPPORT),used)
COMPONENT_C_FILES+=core_server_config.c
else
ifeq ($(FEATURE_HOUSEHOLD_ID_FROM_UPM_SUPPORT),used)
COMPONENT_C_FILES+=core_server_config.c
endif
endif
endif

ifeq ($(filter-out $(strip $(FEATURE_REMOTEDIAG_PANORAMA)) $(strip $(FEATURE_NOTIFICATION_SERVICES_SUPPORT)) , used),)
COMPONENT_C_FILES+=core_panorama_configure.c
endif

COMPONENT_C_FILES+=api_event_property.c

ifeq ($(LINEAR_DAI_DELIVERY_SYSTEM), bdl)
COMPONENT_C_FILES+=skevtb_parsing.c
endif

###################
# End of Makefile #
###################
