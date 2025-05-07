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

COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_dir_db.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_slt.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_intf.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_db_mgr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_query_mgr.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_iftocc.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_search_task.c

ifeq ($(FEATURE_ADVANCE_SEARCH), used)
    COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_search_mgr.c
    COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_search_mgr_rel.c
    COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_search_mgr_rel_az.c
else
ifeq ($(FEATURE_LOCALSI_PLUGIN), used)
    COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_search_mgr.c
    COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_search_mgr_rel.c
    COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_search_mgr_rel_az.c
else
    COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_search_mgr_stub.c
endif
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_binxml_filters.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_content_schema.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_grp_schema.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_svcfilter.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_event_schema.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_evt_extract_ex.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_svc_extract.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_svc_group_extract.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_tools.c

ifneq ($(FEATURE_IBSI_SUPPORT), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_binxml_hlpr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_decoder_init.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_event_decoder_init.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_grp_decoder_init.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_group_db.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_evt_extract.c
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_binxml_stub.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)qc/src/mhsi_qc_evt_extract_ib.c
endif

# For PCLint
##FOR_PCLINT=mhsi_qc_dir_db.c
##FOR_PCLINT=mhsi_qc_slt.c
##FOR_PCLINT=mhsi_qc_intf.c
##FOR_PCLINT=mhsi_qc_db_mgr.c
##FOR_PCLINT=mhsi_qc_query_mgr.c
##FOR_PCLINT=mhsi_qc_evt_extract.c
##FOR_PCLINT=mhsi_qc_iftocc.c
##FOR_PCLINT=mhsi_qc_search_task.c
##FOR_PCLINT=mhsi_qc_search_mgr.c
##FOR_PCLINT=mhsi_qc_search_mgr_rel.c
##FOR_PCLINT=mhsi_qc_binxml_hlpr.c
##FOR_PCLINT=mhsi_qc_content_schema.c
##FOR_PCLINT=mhsi_qc_decoder_init.c
##FOR_PCLINT=mhsi_qc_group_db.c
##FOR_PCLINT=mhsi_qc_grp_decoder_init.c
##FOR_PCLINT=mhsi_qc_grp_schema.c
##FOR_PCLINT=mhsi_qc_svcfilter.c
##FOR_PCLINT=mhsi_qc_event_decoder_init.c
##FOR_PCLINT=mhsi_qc_event_schema.c
##FOR_PCLINT=mhsi_qc_evt_extract_ex.c

