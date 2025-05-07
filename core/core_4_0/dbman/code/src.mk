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

COMPONENT_C_FILES:=allocctl.c
COMPONENT_C_FILES+=allocwdg.c
COMPONENT_C_FILES+=api_vod.c
COMPONENT_C_FILES+=apidbm.c
ifeq ($(FEATURE_SECTION_FILTER_SUPPORT),used)
COMPONENT_C_FILES+=apitb_st.c
COMPONENT_C_FILES+=apitb_tb.c
endif
COMPONENT_C_FILES+=bat_tb.c
COMPONENT_C_FILES+=cdt_st.c
COMPONENT_C_FILES+=cdt_tb.c
COMPONENT_C_FILES+=database.c
COMPONENT_C_FILES+=dbmanger.c

ifeq ($(FEATURE_CORE_DSMCC_OPEN_FILTER),used)
COMPONENT_C_FILES+=dsmcc_st_of.c
COMPONENT_C_FILES+=dsmcc_tb_of.c
COMPONENT_C_FILES+=dsmccdbm_of.c
else
COMPONENT_C_FILES+=dsmcc_st.c
COMPONENT_C_FILES+=dsmcc_tb.c
COMPONENT_C_FILES+=dsmccdbm.c
endif

ifeq ($(FEATURE_VG_SESSION_SUPPORT),used)
COMPONENT_C_FILES+=cat_tb.c
endif

ifneq ($(DISABLE_DVBSI),used)
COMPONENT_C_FILES+=eitdata.c
COMPONENT_C_FILES+=eitinter.c
COMPONENT_C_FILES+=eitsc_db.c
COMPONENT_C_FILES+=eitsc_st.c
endif
COMPONENT_C_FILES+=eitsc_tb.c
COMPONENT_C_FILES+=eitpf_tb.c
COMPONENT_C_FILES+=eitpf_st.c
COMPONENT_C_FILES+=eitrf_tb.c
ifeq ($(FEATURE_EITSC_OPEN_FILTER_MONITORING),used)
COMPONENT_C_FILES+=ts_db.c
COMPONENT_C_FILES+=svc_db.c
COMPONENT_C_FILES+=ts_clnt_db.c
COMPONENT_C_FILES+=eit_db.c
endif

ifeq ($(findstring CORE_CONFIG_TABLE_ARRAY,$(COMPONENT_CC_DEFINES)),CORE_CONFIG_TABLE_ARRAY)
COMPONENT_C_FILES+=config_table.c
endif
ifeq ($(FEATURE_EITPF_OTHERS),used)
COMPONENT_C_FILES+=eitpfo_st.c
COMPONENT_C_FILES+=eitpfo_tb.c
COMPONENT_C_FILES+=ts_db.c
COMPONENT_C_FILES+=svc_db.c
COMPONENT_C_FILES+=ts_clnt_db.c
COMPONENT_C_FILES+=eit_db.c
endif
COMPONENT_C_FILES+=emt_tb.c
COMPONENT_C_FILES+=filtctl.c
COMPONENT_C_FILES+=freelist.c
COMPONENT_C_FILES+=lmt_tb.c
COMPONENT_C_FILES+=nit_st.c
COMPONENT_C_FILES+=bat_st.c
COMPONENT_C_FILES+=nit_tb.c
COMPONENT_C_FILES+=nwplbsi.c
COMPONENT_C_FILES+=oct_tb.c
COMPONENT_C_FILES+=pat_tb.c
COMPONENT_C_FILES+=pdt_st.c
COMPONENT_C_FILES+=pdt_tb.c
COMPONENT_C_FILES+=pmt_st.c
COMPONENT_C_FILES+=pmt_tb.c
COMPONENT_C_FILES+=pristack.c
COMPONENT_C_FILES+=schduler.c
COMPONENT_C_FILES+=sdt_st.c
COMPONENT_C_FILES+=sdt_tb.c
COMPONENT_C_FILES+=sdta_tb.c
COMPONENT_C_FILES+=sdta_st.c
COMPONENT_C_FILES+=section.c
COMPONENT_C_FILES+=smem.c
COMPONENT_C_FILES+=smt_tb.c
COMPONENT_C_FILES+=subtable.c
COMPONENT_C_FILES+=table.c
COMPONENT_C_FILES+=tdt_st.c
COMPONENT_C_FILES+=tdt_tb.c
COMPONENT_C_FILES+=tot_st.c
COMPONENT_C_FILES+=tot_tb.c
COMPONENT_C_FILES+=oct_tb.c

ifeq ($(FEATURE_IPTV),used)
COMPONENT_C_FILES+=dbcnfdoc.c
endif

ifeq ($(FEATURE_MULTI_OFFER),used)
COMPONENT_C_FILES+=moe_st.c
COMPONENT_C_FILES+=moe_tb.c
COMPONENT_C_FILES+=moo_st.c
COMPONENT_C_FILES+=moo_tb.c
COMPONENT_C_FILES+=mox_st.c
COMPONENT_C_FILES+=mox_tb.c
COMPONENT_C_FILES+=moc_st.c
COMPONENT_C_FILES+=moc_tb.c
COMPONENT_C_FILES+=moevent.c
COMPONENT_C_FILES+=mooffer.c
COMPONENT_C_FILES+=moextend.c
COMPONENT_C_FILES+=mocontrol.c
endif

ifeq ($(FEATURE_MHC_SUPPORT),used)
COMPONENT_C_FILES+=mhc_st.c
COMPONENT_C_FILES+=mhc_tb.c
COMPONENT_C_FILES+=mhcdbm.c
endif

ifeq ($(FEATURE_HBBTV_AIT_SUPPORT),used)
COMPONENT_C_FILES+=ait_st.c
COMPONENT_C_FILES+=ait_tb.c
endif

ifeq ($(FEATURE_SCTE_SUBTITLES),used)
COMPONENT_C_FILES+=sctesub_tb.c
COMPONENT_C_FILES+=sctesub_st.c
endif

ifeq ($(FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT),used)
COMPONENT_C_FILES+=tvct_tb.c
endif

ifeq ($(ONDB_SUPPORT),used)
COMPONENT_C_FILES+=ondb_fs.c
COMPONENT_C_FILES+=ondb_query.c
endif

ifeq ($(HBBTV_CUNIT_TEST),used)
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/dbman/test/ait_mock/src.mk
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/dbman/test/ait_test/src.mk
endif

ifeq ($(PMTCACHE_CUNIT_TEST),used)
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/dbman/test/pmtcache_test/src.mk
endif

ifeq ($(FEATURE_NIT_BAT_CACHING),used)
COMPONENT_C_FILES+=table_caching.c
endif

ifeq ($(LINEAR_DAI_DELIVERY_SYSTEM), bdl)
COMPONENT_C_FILES+=skevtb_tb.c
COMPONENT_C_FILES+=skevtb_st.c
endif

###################
# End of Makefile #
###################
