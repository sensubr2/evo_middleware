/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DBManager: Sub-table lists and Sub-table Association list
*  File Name           :  freelist.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  Initialisation of list of subtables for every tables
*                         and routines to get nodes from the list.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.39  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:54:44  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"

/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"
#include "hdifront.h"
#include "hdidemux.h"
#include "device.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif
#include "hdievent.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apidbm.h"
#include "apisvm.h"
#include "apisienq.h"
#ifdef ENABLE_SECTION_FILTER_SUPPORT
#include "apisectn.h"
#endif

#ifdef HBBTV_AIT_SUPPORT
#include "api_ait.h"
#endif /* HBBTV_AIT_SUPPORT */

/* Intermodule includes */
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#include "dbconfig.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "eitscan.h"
#include "eitsc.h"
#include "eitscfl.h"
#include "eitsc_st.h"
#if defined (ENABLE_EITPF_OTHERS_SUPPORT) || defined (EITSC_OPEN_FILTER_MONITORING)
#include "ts_db.h"
#include "svc_db.h"
#endif /* ENABLE_EITPF_OTHERS_SUPPORT/EITSC_OPEN_FILTER_MONITORING */
#ifdef EITSC_OPEN_FILTER_MONITORING
#include "ts_clnt_db.h"
#endif /* #ifdef EITSC_OPEN_FILTER_MONITORING */
#include "eitsc_tb.h"
#include "eitdata.h"
#include "pmt_st.h"
#include "pmt_tb.h"
#include "sdt_st.h"
#include "sdt_tb.h"
#include "sdta_tb.h"
#include "eitrf_tb.h"
#include "eitpf_st.h"
#include "eitpf_tb.h"

#ifdef CORE_DSMCC_OPEN_FILTER
#include "dsmcc_tb_of.h"
#include "dsmcc_st_of.h"
#else
#include "dsmcc_tb.h"
#include "dsmcc_st.h"
#endif /* CORE_DSMCC_OPEN_FILTER */

#include "freelist.h"
#include "pristack.h"
#include "cdt_tb.h"
#include "cdt_st.h"
#include "bat_tb.h"
#include "pdt_tb.h"
#include "pdt_st.h"
#include "tdt_tb.h"
#include "tot_tb.h"
#include "nit_st.h"
#include "bat_st.h"
#include "nit_tb.h"
#ifdef ENABLE_ATSC_SUPPORT
#include "tvct_tb.h"
#endif

#ifdef HBBTV_AIT_SUPPORT
#include "ait_st.h"
#include "ait_tb.h"
#endif /* HBBTV_AIT_SUPPORT */

#ifdef NORTH_AMERICAN_CABLE
#include "dea_tb.h"
#endif

#ifdef AZ_MODULE
#include "lmt_tb.h"
#include "smt_tb.h"
#include "emt_tb.h"
#endif

#ifdef OCT_USED
#include "oct_tb.h"
#endif

#ifdef PPV_MULTIOFFER_SUPPORT
#include "moe_st.h"
#include "moo_st.h"

#include"moe_tb.h"
#include"moo_tb.h"
#include"mox_tb.h"
#include"moc_tb.h"
#endif /* PPV_MULTIOFFER_SUPPORT */

#ifdef ENABLE_EITPF_OTHERS_SUPPORT
#include "eitpfo_st.h"
#include "eitpfo_tb.h"
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */

#ifdef ENABLE_MHC_SUPPORT
#include"mhcmwif.h"
#include"mhc_tb.h"
#include"mhc_st.h"
#endif /* ENABLE_MHC_SUPPORT */

#ifdef ENABLE_SCTE_SUBTITLES
#include "dbmevent.h"
#include "sctesub_st.h"
#include "sctesub_tb.h"
#endif

#ifdef ENABLE_SECTION_FILTER_SUPPORT
#include "apitb_tb.h"
#include "apitb_st.h"
#endif

#include "cat_st.h"

#ifdef SKEVT_B_SCHEDULE
#include "skevtb_st.h"
#include "skevtb_tb.h"
#endif
#ifndef NUM_OF_PAT_SUB_TABLES
#define NUM_OF_PAT_SUB_TABLES               (3)         /* one per demux */
#endif
#ifndef NUM_OF_NIT_SUB_TABLES
#define NUM_OF_NIT_SUB_TABLES               (2)         /* one global */
#endif
#ifdef ENABLE_BAT_OPEN_FILTER_COLLECTION
#define NUM_OF_BAT_SUB_TABLES               (CORE_CONFIG_MAX_NUM_OF_BAT_TO_ACQUIRE + 2) /* one global */
#else
#define NUM_OF_BAT_SUB_TABLES               (2)         /* one global */
#endif
#define NUM_OF_CDT_SUB_TABLES               (1)         /* one only in live-viewing */
#define NUM_OF_TDT_SUB_TABLES               (1)         /* one global */
#define NUM_OF_PDT_SUB_TABLES               (16)        /* eight per frontend */
#define NUM_OF_TOT_SUB_TABLES               (1)         /* one global */
#ifndef NUM_OF_PMT_SUB_TABLES
#define NUM_OF_PMT_SUB_TABLES               (6)         /* two per demux (svm and download */
#endif
#ifdef HBBTV_AIT_SUPPORT
#define NUM_OF_AIT_SUB_TABLES               (9)        /* Three application_types, three pids */
#endif /* HBBTV_AIT_SUPPORT */
#ifdef NORTH_AMERICAN_CABLE
#define NUM_OF_OCT_SUB_TABLES               (2)
#else
#define NUM_OF_OCT_SUB_TABLES               (1)
#endif

#ifdef VG_SESSION_SUPPORT
#define NUM_OF_CAT_SUB_TABLES               (4)         /* one global */
#else
#define NUM_OF_CAT_SUB_TABLES               (0)         /* one global */
#endif

/*
 * North American Cable
 * used to define the number of free floating sub-tables,
 * this is used when supplementary sections are added by
 * the application.
 */
#define NUM_OF_FREE_FLOATING_SUB_TABLES     (10)

#ifdef NORTH_AMERICAN_CABLE
/* For US Cable we can have > 32 transport streams due to the number of analogue channels */
#define NUM_OF_SDT_SUB_TABLES               (135)      /* Supports up to 256 Transport streams */
#define NUM_OF_DEA_SUB_TABLES               (1)        /* one global */
#else
#ifndef MAX_SDT_SUB_TABLES
#define NUM_OF_SDT_SUB_TABLES               (32)        /* Supports up to 32 Transport streams */
#else
#define NUM_OF_SDT_SUB_TABLES               (MAX_SDT_SUB_TABLES)
#endif

#define NUM_OF_DEA_SUB_TABLES               (0)         /* if not in use -- zero extra subtables req'd */
#endif

#ifdef AZ_MODULE
#define NUM_OF_LMT_SUB_TABLES               (1)
#define NUM_OF_SMT_SUB_TABLES               (1)
#define NUM_OF_EMT_SUB_TABLES               (26 + 1)    /* Supports 26 English charecters + special charecters */
#define NUM_OF_AZ_TABLES                    (NUM_OF_LMT_SUB_TABLES + NUM_OF_SMT_SUB_TABLES + NUM_OF_EMT_SUB_TABLES)
#else
#define NUM_OF_AZ_TABLES                    (0)
#endif


#define NUM_OF_SDTA_SUB_TABLES              (XC_MAX_NUM_DEMUXES)         /* defined as max value, 3 will be in use(per demux) */
#define NUM_OF_EIT_PF_SUB_TABLES            (9)         /* 3 per demux */
/*#define NUM_OF_EIT_REF_SUB_TABLES                     defined in dbconfig.h */
/*#define NUM_OF_EIT_SC_SUB_TABLES                      defined in dbconfig.h */

#ifdef DSMCC_USED
#ifdef CORE_DSMCC_OPEN_FILTER
#define DSMCC_OPEN_FILTER_SUBTABLE_CNT      (2)
#else
#define DSMCC_OPEN_FILTER_SUBTABLE_CNT      (0)
#endif /* CORE_DSMCC_OPEN_FILTER */

#ifdef CORE_CONFIG_MAX_MODULE_SUPPORTED
#define NUM_OF_DSMCC_SUB_TABLES             (DSMCC_OPEN_FILTER_SUBTABLE_CNT + CORE_CONFIG_MAX_MODULE_SUPPORTED)
#else
#define NUM_OF_DSMCC_SUB_TABLES             (DSMCC_OPEN_FILTER_SUBTABLE_CNT + 22)        /* only in live-viewing */
#endif /* CORE_CONFIG_MAX_MODULE_SUPPORTED */
#else
#define NUM_OF_DSMCC_SUB_TABLES             (0)
#endif /* DSMCC_USED */

#ifdef ENABLE_MHC_SUPPORT
#define NUM_OF_MHC_SUB_TABLES               (60)
#else
#define NUM_OF_MHC_SUB_TABLES               (0)
#endif /* ENABLE_MHC_SUPPORT */

#ifdef PPV_MULTIOFFER_SUPPORT
#define NUM_OF_MOE_SUB_TABLES               (1)
#define NUM_OF_MOO_SUB_TABLES               (1)
#define NUM_OF_MOX_SUB_TABLES               (1)
#define NUM_OF_MOC_SUB_TABLES               (1)
#define NUM_OF_MULTIOFFER_SUB_TABLES        (NUM_OF_MOE_SUB_TABLES + NUM_OF_MOO_SUB_TABLES + NUM_OF_MOX_SUB_TABLES + NUM_OF_MOC_SUB_TABLES)
#else
#define NUM_OF_MULTIOFFER_SUB_TABLES        (0)
#endif /* PPV_MULTIOFFER_SUPPORT */

#ifdef CORE_DISABLE_DVBSI
/* Overwrite if EITPF_OTHERRS is not suported to avoid association added */
#undef NUM_OF_EIT_SC_SUB_TABLES
#define NUM_OF_EIT_SC_SUB_TABLES            (0)
#endif /* CORE_DISABLE_DVBSI */

#ifdef ENABLE_SCTE_SUBTITLES
#define NUM_OF_SCTE_SUBTITLE_SUB_TABLES     ( 1 )
#else
#define NUM_OF_SCTE_SUBTITLE_SUB_TABLES     ( 0 )
#endif

#ifdef ENABLE_ATSC_SUPPORT
#define NUM_OF_TVCT_SUB_TABLES              (1)
#else
#define NUM_OF_TVCT_SUB_TABLES              (0)
#endif

#ifdef ENABLE_SECTION_FILTER_SUPPORT
#define NUM_OF_APIT_SUB_TABLES              (MAX_NUM_SECTION_REQUESTS)
#else
#define NUM_OF_APIT_SUB_TABLES              (0)
#endif

#define NUM_OF_SUB_TABLE_ASSOCS             (NUM_OF_PAT_SUB_TABLES + NUM_OF_NIT_SUB_TABLES + NUM_OF_BAT_SUB_TABLES + \
                                            NUM_OF_CDT_SUB_TABLES + NUM_OF_TDT_SUB_TABLES + NUM_OF_PDT_SUB_TABLES + \
                                            NUM_OF_TOT_SUB_TABLES + NUM_OF_PMT_SUB_TABLES + NUM_OF_SDT_SUB_TABLES + \
                                            NUM_OF_SDTA_SUB_TABLES + NUM_OF_EIT_PF_SUB_TABLES + NUM_OF_EIT_REF_SUB_TABLES + \
                                            NUM_OF_EIT_SC_SUB_TABLES + NUM_OF_DSMCC_SUB_TABLES + \
                                            NUM_OF_DEA_SUB_TABLES + NUM_OF_OCT_SUB_TABLES + NUM_OF_FREE_FLOATING_SUB_TABLES + \
                                            NUM_OF_AZ_TABLES + NUM_OF_MULTIOFFER_SUB_TABLES + NUM_OF_EIT_PFO_SUB_TABLES + \
                                            NUM_OF_MHC_SUB_TABLES + NUM_OF_SCTE_SUBTITLE_SUB_TABLES + NUM_OF_TVCT_SUB_TABLES + \
                                            NUM_OF_APIT_SUB_TABLES + NUM_OF_CAT_SUB_TABLES + NUM_OF_SKEVT_B_SUB_TABLES)

/* methods for freelist */
static void FreeListPush(FREE_LIST *self, void *linkable);
static void * FreeListPop(FREE_LIST *self);
static void FreeListPushSubTable(FREE_LIST *self, void *linkable);/*CQ 993996*/


static SUB_TABLE_ASSOC * CreateSubTableAssoc(int offset);
static SUB_TABLE_PMT * CreatePmtSubTable(int offset);

#ifdef HBBTV_AIT_SUPPORT
static SUB_TABLE_AIT * CreateAitSubTable(int offset);
#endif /* HBBTV_AIT_SUPPORT */

static SUB_TABLE_SDT * CreateSdtSubTable(int offset);
static SUB_TABLE * CreateSdtaSubTable(int offset);
static SUB_TABLE_EIT_PF * CreateEitPfSubTable(int offset);
static SUB_TABLE * CreateEitRefSubTable(int offset);
#ifndef CORE_DISABLE_DVBSI
static SUB_TABLE_EIT_SC * CreateEitScSubTable(int offset);
#endif /* !CORE_DISABLE_DVBSI */
#ifdef SKEVT_B_SCHEDULE
static SUB_TABLE_SKEVTB_SC * CreateSkevtbSubTable(int offset);
#endif /* SKEVT_B_SCHEDULE */
static SUB_TABLE_DSMCC * CreateDsmccSubTable(int offset);
static SUB_TABLE * CreatePatSubTable(int offset);
static SUB_TABLE_NIT * CreateNitSubTable(int offset);
static SUB_TABLE_BAT * CreateBatSubTable(int offset);
static SUB_TABLE_CDT * CreateCdtSubTable(int offset);
static SUB_TABLE * CreateTdtSubTable(int offset);
static SUB_TABLE_PDT * CreatePdtSubTable(int offset);
static SUB_TABLE * CreateTotSubTable(int offset);

#ifdef OCT_USED
static SUB_TABLE * CreateOctSubTable(int offset);
#endif /* OCT_USED */

#ifdef NORTH_AMERICAN_CABLE
static SUB_TABLE * CreateDeaSubTable(int offset);
#endif
#ifdef PPV_MULTIOFFER_SUPPORT
static SUB_TABLE_MOE* CreateMoeSubTable(int offset);
static SUB_TABLE_MOO* CreateMooSubTable(int offset);
static SUB_TABLE* CreateMoxSubTable(int offset);
static SUB_TABLE* CreateMocSubTable(int offset);
#endif /* PPV_MULTIOFFER_SUPPORT */

#ifdef ENABLE_EITPF_OTHERS_SUPPORT
static SUB_TABLE_EIT_PFO * CreateEitPfoSubTable(int offset);
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */

#ifdef ENABLE_MHC_SUPPORT
static SUB_TABLE_MHC * CreateMhcSubTable(int offset);
#endif /* ENABLE_MHC_SUPPORT */

#ifdef ENABLE_SCTE_SUBTITLES
static SUB_TABLE_SCTE_SUB* CreateSCTESubTable( int offset );
#endif

static void InitFreeSubTableAssocs(void);
static void InitFreePmtSubTables(void);

#ifdef HBBTV_AIT_SUPPORT
static void InitFreeAitSubTables(void);
#endif /* HBBTV_AIT_SUPPORT */

static void InitFreeSdtSubTables(void);
static void InitFreeSdtaSubTables(void);
static void InitFreeEitPfSubTables(void);
#ifndef CORE_DISABLE_DVBSI
static void InitFreeEitScSubTables(void);
#endif /* !CORE_DISABLE_DVBSI */
#ifdef SKEVT_B_SCHEDULE
static void InitFreeSkevtbSubTables(void);
#endif /* SKEVT_B_SCHEDULE */
static void InitFreeEitRefSubTables(void);
#ifdef DSMCC_USED
static void InitFreeDsmccSubTables(void);
#endif /* DSMCC_USED */
static void InitFreePatSubTables(void);
static void InitFreeNitSubTables(void);
static void InitFreeBatSubTables(void);
static void InitFreeCdtSubTables(void);
static void InitFreeTdtSubTables(void);
static void InitFreePdtSubTables(void);
static void InitFreeTotSubTables(void);

#ifdef OCT_USED
static void InitFreeOctSubTables(void);
#endif /* OCT_USED */

#ifdef NORTH_AMERICAN_CABLE
static void InitFreeDeaSubTables(void);
#endif

#ifdef AZ_MODULE
static SUB_TABLE *CreateLmtSubTable(int offset);
static SUB_TABLE *CreateSmtSubTable(int offset);
static SUB_TABLE *CreateEmtSubTable(int offset);
static void InitFreeLmtSubTables(void);
static void InitFreeSmtSubTables(void);
static void InitFreeEmtSubTables(void);
#endif

#ifdef PPV_MULTIOFFER_SUPPORT
static void InitFreeMoeSubTables(void);
static void InitFreeMooSubTables(void);
static void InitFreeMoxSubTables(void);
static void InitFreeMocSubTables(void);
#endif /* PPV_MULTIOFFER_SUPPORT */

#ifdef ENABLE_EITPF_OTHERS_SUPPORT
static void InitFreeEitPfoSubTables(void);
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */

#ifdef ENABLE_MHC_SUPPORT
static void InitFreeMhcSubTables(void);
#endif /* ENABLE_MHC_SUPPORT */

#ifdef ENABLE_SCTE_SUBTITLES
static void InitFreeSCTESubTables( void );
#endif

#ifdef ENABLE_ATSC_SUPPORT
static void InitFreeTVCTSubTables(void);
static SUB_TABLE* CreateTVCTSubTable(int offset);
#endif

#ifdef ENABLE_SECTION_FILTER_SUPPORT
static void InitFreeApitSubTables(void);
static SUB_TABLE_APIT* CreateApitSubTable(int offset);
#endif

#ifdef VG_SESSION_SUPPORT
static SUB_TABLE_CAT *CreateCatSubTable (int offset);
static void InitFreeCatSubTables(void);
#endif

static SUB_TABLE free_floating_sub_table_pool[NUM_OF_FREE_FLOATING_SUB_TABLES];
static SUB_TABLE *CreateFreeFloatingSubTable(int offset);
static void InitFreeFloatingSubTables(void);
static void *GetSubTableClass(TABLE *table);
static FREE_LIST *GetFreeList(TABLE *table);

extern const SUB_TABLE_CLASS sub_table_class_sdta;

/* define FreeList for each subclass */

FREE_LIST free_floating_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};

FREE_LIST free_sub_table_assocs =
{
    FreeListPush,
    FreeListPop,
    NULL,
    0
};

FREE_LIST free_pmt_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};

#ifdef HBBTV_AIT_SUPPORT
FREE_LIST free_ait_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};
#endif /* HBBTV_AIT_SUPPORT */

FREE_LIST free_sdt_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};

FREE_LIST free_sdta_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};

FREE_LIST free_eit_pf_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};

FREE_LIST free_eit_ref_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};

#ifndef CORE_DISABLE_DVBSI
FREE_LIST free_eit_sc_sub_tables =
{
  FreeListPushSubTable,
  FreeListPop,
  NULL,
  0
};
#endif /* !CORE_DISABLE_DVBSI */

#ifdef SKEVT_B_SCHEDULE
FREE_LIST free_skevtb_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};
#endif /* SKEVT_B_SCHEDULE */

FREE_LIST free_eit_global_sub_tables =
{
  FreeListPushSubTable,
  FreeListPop,
  NULL,
  0
};

#ifdef DSMCC_USED
FREE_LIST free_dsmcc_sub_tables =
{
  FreeListPushSubTable,
  FreeListPop,
  NULL,
  0
};

#ifdef CORE_DSMCC_OPEN_FILTER
FREE_LIST free_dsmcc_global_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};
#endif /* CORE_DSMCC_OPEN_FILTER */
#endif /* DSMCC_USED */


#ifdef ENABLE_MHC_SUPPORT
FREE_LIST free_mhc_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};
#endif /* ENABLE_MHC_SUPPORT */
FREE_LIST free_pat_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};

FREE_LIST free_cat_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};

FREE_LIST free_nit_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};

FREE_LIST free_bat_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};

FREE_LIST free_cdt_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};

FREE_LIST free_tdt_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};

FREE_LIST free_pdt_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};

FREE_LIST free_tot_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};

#ifdef OCT_USED
FREE_LIST free_oct_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};
#endif /* OCT_USED */

#ifdef NORTH_AMERICAN_CABLE
FREE_LIST free_dea_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};
#endif

#ifdef AZ_MODULE
FREE_LIST free_lmt_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};

FREE_LIST free_smt_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};

FREE_LIST free_emt_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};

static SUB_TABLE lmt_sub_table_pool[NUM_OF_LMT_SUB_TABLES];
static SUB_TABLE smt_sub_table_pool[NUM_OF_SMT_SUB_TABLES];
static SUB_TABLE emt_sub_table_pool[NUM_OF_EMT_SUB_TABLES];
#endif /* AZ_MODULE */

#ifdef ENABLE_SCTE_SUBTITLES
FREE_LIST free_scte_sub_tables =
{
    FreeListPush,
    FreeListPop,
    NULL,
    0
};
#endif /* ENABLE_SCTE_SUBTITLES */

#ifdef ENABLE_ATSC_SUPPORT
FREE_LIST free_tvct_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};
#endif

#ifdef PPV_MULTIOFFER_SUPPORT
FREE_LIST free_moe_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};

FREE_LIST free_moo_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};

FREE_LIST free_mox_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};

FREE_LIST free_moc_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};

static SUB_TABLE_MOE sub_table_pool_moe[NUM_OF_MOE_SUB_TABLES];
static SUB_TABLE_MOO sub_table_pool_moo[NUM_OF_MOO_SUB_TABLES];
static SUB_TABLE sub_table_pool_mox[NUM_OF_MOX_SUB_TABLES];
static SUB_TABLE sub_table_pool_moc[NUM_OF_MOC_SUB_TABLES];
#endif /* PPV_MULTIOFFER_SUPPORT */


#ifdef ENABLE_EITPF_OTHERS_SUPPORT
FREE_LIST free_eit_pfo_sub_tables =
{
    FreeListPushSubTable,
    FreeListPop,
    NULL,
    0
};

static SUB_TABLE_EIT_PFO sub_table_pool_eit_pfo[NUM_OF_EIT_PFO_SUB_TABLES];
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */

#ifdef ENABLE_SECTION_FILTER_SUPPORT
FREE_LIST free_apit_sub_tables =
{
    FreeListPush,
    FreeListPop,
    NULL,
    0
};
#endif

static SUB_TABLE_ASSOC sub_table_assoc_pool[NUM_OF_SUB_TABLE_ASSOCS];
static SUB_TABLE_PMT sub_table_pool_pmt[NUM_OF_PMT_SUB_TABLES];
#ifdef SDT_OPEN_FILTER_MONITORING
#define SDT_OPEN_FILTER_SUBTABLE_CNT    1
static SUB_TABLE_SDT sub_table_pool_sdt[NUM_OF_SDT_SUB_TABLES + SDT_OPEN_FILTER_SUBTABLE_CNT];
#else
static SUB_TABLE_SDT sub_table_pool_sdt[NUM_OF_SDT_SUB_TABLES];
#endif
static SUB_TABLE sub_table_pool_sdta[NUM_OF_SDTA_SUB_TABLES];
static SUB_TABLE_EIT_PF sub_table_pool_eit_pf[NUM_OF_EIT_PF_SUB_TABLES];
static SUB_TABLE sub_table_pool_eit_ref[NUM_OF_EIT_REF_SUB_TABLES];
#ifndef CORE_DISABLE_DVBSI


#if defined (EITSC_FAST_LOAD) || defined (EITSC_OPEN_FILTER_MONITORING)
#define EITSC_OPEN_FILTER_SUBTABLE_CNT		4 /*maximum number of days of schedule/ 2 */
static SUB_TABLE_EIT_SC sub_table_pool_eit_sc[NUM_OF_EIT_SC_SUB_TABLES + EITSC_OPEN_FILTER_SUBTABLE_CNT];
#else /* #if defined (EITSC_FAST_LOAD) || defined (EITSC_OPEN_FILTER_MONITORING) */
static SUB_TABLE_EIT_SC sub_table_pool_eit_sc[NUM_OF_EIT_SC_SUB_TABLES];
#endif /* #if defined (EITSC_FAST_LOAD) || defined (EITSC_OPEN_FILTER_MONITORING) */

#endif /* !CORE_DISABLE_DVBSI */

#ifdef SKEVT_B_SCHEDULE
static SUB_TABLE_SKEVTB_SC sub_table_pool_skevtb[NUM_OF_SKEVT_B_SUB_TABLES];
#endif /* SKEVT_B_SCHEDULE */

#ifdef DSMCC_USED
static SUB_TABLE_DSMCC sub_table_pool_dsmcc[NUM_OF_DSMCC_SUB_TABLES];
#endif /* DSMCC_USED */

static SUB_TABLE sub_table_pool_pat[NUM_OF_PAT_SUB_TABLES];
static SUB_TABLE_NIT sub_table_pool_nit[NUM_OF_NIT_SUB_TABLES];
static SUB_TABLE_BAT sub_table_pool_bat[NUM_OF_BAT_SUB_TABLES];
static SUB_TABLE_CDT sub_table_pool_cdt[NUM_OF_CDT_SUB_TABLES];
static SUB_TABLE sub_table_pool_tdt[NUM_OF_TDT_SUB_TABLES];
static SUB_TABLE_PDT sub_table_pool_pdt[NUM_OF_PDT_SUB_TABLES];
static SUB_TABLE sub_table_pool_tot[NUM_OF_TOT_SUB_TABLES];

#ifdef  VG_SESSION_SUPPORT
static SUB_TABLE_CAT sub_table_pool_cat[NUM_OF_CAT_SUB_TABLES];
#endif /*VG_SESSION_SUPPORT*/

#ifdef HBBTV_AIT_SUPPORT
static SUB_TABLE_AIT sub_table_pool_ait[NUM_OF_AIT_SUB_TABLES];
#endif /* HBBTV_AIT_SUPPORT */

#ifdef OCT_USED
static SUB_TABLE oct_sub_table_pool[NUM_OF_OCT_SUB_TABLES];
#endif /* OCT_USED */

#ifdef NORTH_AMERICAN_CABLE
static SUB_TABLE sub_table_pool_dea[NUM_OF_DEA_SUB_TABLES];
#endif

#ifdef ENABLE_MHC_SUPPORT
static SUB_TABLE_MHC sub_table_pool_mhc[NUM_OF_MHC_SUB_TABLES];
#endif /* ENABLE_MHC_SUPPORT */

#ifdef ENABLE_SCTE_SUBTITLES
static SUB_TABLE_SCTE_SUB sub_table_pool_scte_subtitles[NUM_OF_SCTE_SUBTITLE_SUB_TABLES];
#endif

#ifdef ENABLE_ATSC_SUPPORT
static SUB_TABLE sub_table_pool_tvct[NUM_OF_TVCT_SUB_TABLES];
#endif

#ifdef ENABLE_SECTION_FILTER_SUPPORT
static SUB_TABLE_APIT sub_table_pool_apit[NUM_OF_APIT_SUB_TABLES];
#endif

/*******************************************************************************
 *
 *  Function Name : FreeListPush
 *  Description   : Pushes current object onto a free list.
 *
 *  Parameters    : Free list object and current object pointers.
 *  Changes       : Current object next field and free list item count and top
 *                  fields.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void FreeListPush(FREE_LIST *self, void *linkable)
{
  ((LINKABLE *)linkable)->next = self->top;
  self->top = linkable;
  self->item_count += 1;
  return;
}

/*******************************************************************************
 *
 *  Function Name : FreeListPushSubTable
 *  Description   : Initializes subtable internal parameters and pushes current object onto a free list.
 *
 *  Parameters    : Free list object and current object pointers.
 *  Changes       : Current object next field and free list item count and top
 *                  fields.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void FreeListPushSubTable(FREE_LIST *self, void *linkable)
{
    SUB_TABLE *sub_table = (SUB_TABLE *)linkable;

    sub_table->status = ST_EMPTY;
    sub_table->section = NULL;
    sub_table->section_count = 0;
    sub_table->xconnection = XCONNECTION_INVALID;
    sub_table->version_number = 0;

    FreeListPush(self, linkable);
    return;
}

/*******************************************************************************
 *
 *  Function Name : FreeListPop
 *  Description   : Pops top object from a free list and initialises its fields.
 *
 *  Parameters    : Free list object pointer.
 *  Changes       : Free lists top and item_count fields and the popped objects
 *                  fields.
 *  Returns       : Pointer to popped object.
 *
 ******************************************************************************/
static void * FreeListPop(FREE_LIST *self)
{
  LINKABLE *linkable;

  if ( self->item_count == 0 )
  {
    return (self->top);
  }
  else
  {
    linkable = self->top;
    self->top = linkable->next;
    linkable->next = NULL;
    self->item_count -= 1;
    return (linkable);
  }
}

/*******************************************************************************
 *
 *  Function Name : CreateSubTableAssoc
 *  Description   : Get the subtable association with offset provided.
 *
 *  Parameters    : int offset
 *  Changes       : None
 *  Returns       : SUB_TABLE_ASSOC *
 *
 ******************************************************************************/
static SUB_TABLE_ASSOC * CreateSubTableAssoc(int offset)
{
  SUB_TABLE_ASSOC *new_sta;

  new_sta = &sub_table_assoc_pool[offset];
  return (new_sta);
}

/*******************************************************************************
 *
 *  Function Name : CreatePmtSubTable
 *  Description   : Get PMT subtable from list of free subtables and initialise
 *                  the internal parameters.
 *
 *  Parameters    : int offset
 *  Changes       : sub_table_pool_pmt
 *  Returns       : SUB_TABLE_PMT *
 *
 ******************************************************************************/
static SUB_TABLE_PMT * CreatePmtSubTable(int offset)
{
  SUB_TABLE_PMT *new_sub_table;

  new_sub_table = &sub_table_pool_pmt[offset];

  /* method overriding. its own methods */
  new_sub_table->class = &sub_table_class_pmt;

  new_sub_table->status = ST_EMPTY;
  new_sub_table->section = NULL;
  new_sub_table->section_count = 0;
  new_sub_table->xconnection = XCONNECTION_INVALID;
  /* Added for more severe HDI checking */
  new_sub_table->version_number = 0;
  new_sub_table->parent = (TABLE *)&table_pmt;
  memset(new_sub_table->sub_table_handle, 0,
        MAX_NUM_ST_CLBCK_FNS * sizeof(*new_sub_table->sub_table_handle)); /* initialise array */
  return (new_sub_table);
}

#ifdef HBBTV_AIT_SUPPORT
/*******************************************************************************
 *
 *  Function Name : CreateAitSubTable
 *  Description   : Get AIT subtable from list of free subtables and initialise
 *                  the internal parameters.
 *
 *  Parameters    : int offset
 *  Changes       : sub_table_pool_ait
 *  Returns       : SUB_TABLE_AIT *
 *
 ******************************************************************************/
static SUB_TABLE_AIT * CreateAitSubTable(int offset)
{
  SUB_TABLE_AIT *new_sub_table;

  new_sub_table = &sub_table_pool_ait[offset];

  /* method overriding. its own methods */
  new_sub_table->class = &sub_table_class_ait;

  new_sub_table->status = ST_EMPTY;
  new_sub_table->section = NULL;
  new_sub_table->section_count = 0;
  new_sub_table->xconnection = XCONNECTION_INVALID;
  /* Added for more severe HDI checking */
  new_sub_table->version_number = 0;
  new_sub_table->parent = (TABLE *)(void *)&table_ait;
  new_sub_table->pid = 0;
  return (new_sub_table);
}
#endif /* HBBTV_AIT_SUPPORT */
/*******************************************************************************
 *
 *  Function Name : CreateSdtSubTable
 *  Description   : Get SDT subtable from list of free subtables and initialise
 *                  the internal parameters.
 *
 *  Parameters    : int offset
 *  Changes       : sub_table_pool_sdt
 *  Returns       : SUB_TABLE_SDT *
 *
 ******************************************************************************/
static SUB_TABLE_SDT * CreateSdtSubTable(int offset)
{
  SUB_TABLE_SDT *new_sub_table;

  new_sub_table = &sub_table_pool_sdt[offset];

  /* method overriding. methods used by tables acquired in common xconn */
  new_sub_table->class = &sub_table_class_sdt;

  new_sub_table->status = ST_EMPTY;
  new_sub_table->section = NULL;
  new_sub_table->section_count = 0;
  new_sub_table->xconnection = XCONNECTION_INVALID;
  /* Added for more severe HDI checking */
  new_sub_table->version_number = 0;
  new_sub_table->parent = (TABLE *)&table_sdt;
  new_sub_table->incoming_section = NULL;
  new_sub_table->incoming_section_count = 0;

  return (new_sub_table);
}

/*******************************************************************************
 *
 *  Function Name : CreateSdtaSubTable
 *  Description   : Get SDT subtable from list of free subtables and initialise
 *                  the internal parameters.
 *
 *  Parameters    : int offset
 *  Changes       : sub_table_pool_sdt
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
static SUB_TABLE * CreateSdtaSubTable(int offset)
{
  SUB_TABLE *new_sub_table;

  new_sub_table = &sub_table_pool_sdta[offset];

  /* method overriding. methods used by tables acquired in common xconn */
  new_sub_table->class = &sub_table_class_sdta;

  new_sub_table->status = ST_EMPTY;
  new_sub_table->section = NULL;
  new_sub_table->section_count = 0;
  new_sub_table->xconnection = XCONNECTION_INVALID;
  /* Added for more severe HDI checking */
  new_sub_table->version_number = 0;
  new_sub_table->parent = (TABLE *)&table_sdta;
  return (new_sub_table);
}

/*******************************************************************************
 *
 *  Function Name : CreateEitPfSubTable
 *  Description   : Get EIT-PF subtable from list of free subtables and initialise
 *                  the internal parameters.
 *
 *  Parameters    : int offset
 *  Changes       : sub_table_pool_eit_pf
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
static SUB_TABLE_EIT_PF * CreateEitPfSubTable(int offset)
{
  SUB_TABLE_EIT_PF *new_sub_table;

  new_sub_table = &sub_table_pool_eit_pf[offset];

  /* method overriding. methods used by tables acquired in several xconn */
  new_sub_table->class = &sub_table_class_eit_pf;

  new_sub_table->status = ST_EMPTY;
  new_sub_table->section = NULL;
  new_sub_table->section_count = 0;
  new_sub_table->section_ptr = NULL;
  new_sub_table->xconnection = XCONNECTION_INVALID;

  /* Added for more severe HDI checking */
  new_sub_table->version_number = 0;
  new_sub_table->parent = (TABLE *)&table_eit_pf;

  /* Added for CORE_Enable... interface */
  /*CQ 897288*/
  new_sub_table->api_enabled = (UBYTE)FALSE;
  memset(new_sub_table->sub_table_handle, 0,
        MAX_NUM_ST_CLBCK_FNS * sizeof(*new_sub_table->sub_table_handle)); /* initialise array */

  return (new_sub_table);
}

/*******************************************************************************
 *
 *  Function Name : CreateEitRefSubTable
 *  Description   : Get EIT_REF subtable from list of free subtables and initialise
 *                  the internal parameters.
 *
 *  Parameters    : int offset
 *  Changes       : sub_table_pool_eit_ref
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
static SUB_TABLE * CreateEitRefSubTable(int offset)
{
  SUB_TABLE *new_sub_table;

  new_sub_table = &sub_table_pool_eit_ref[offset];

  /* method overriding. methods used by tables acquired only in one xconn */
  new_sub_table->class = &sub_table_class_common;

  new_sub_table->status = ST_EMPTY;
  new_sub_table->section = NULL;
  new_sub_table->section_count = 0;
  new_sub_table->xconnection = XCONNECTION_INVALID;
  /* Added for more severe HDI checking */
  new_sub_table->version_number = 0;
  new_sub_table->parent = (TABLE *)&table_eit_ref;
  return (new_sub_table);
}

#ifndef CORE_DISABLE_DVBSI
/*******************************************************************************
 *
 *  Function Name : CreateEitScSubTable
 *  Description   : Get EIT-SCH subtable from list of free subtables and initialise
 *                  the internal parameters.
 *
 *  Parameters    : int offset
 *  Changes       : sub_table_pool_eit_sc
 *  Returns       : SUB_TABLE_EIT_SC *
 *
 ******************************************************************************/
static SUB_TABLE_EIT_SC * CreateEitScSubTable(int offset)
{
  SUB_TABLE_EIT_SC *new_sub_table;

  new_sub_table = &sub_table_pool_eit_sc[offset];

  /* method overriding. its own methods */
  new_sub_table->class = &sub_table_class_eit_sc;

  new_sub_table->parent = (TABLE *)&table_eit_sc;
  new_sub_table->xconnection = XCONNECTION_INVALID;
  return (new_sub_table);
}
#endif /* !CORE_DISABLE_DVBSI */

#ifdef SKEVT_B_SCHEDULE
/*******************************************************************************
 *
 *  Function Name : CreateSkevtbSubTable
 *  Description   : .
 *
 *  Parameters    : int offset
 *  Changes       : sub_table_pool_skevtb
 *  Returns       : SUB_TABLE_SKEVTB_SC *
 *
 ******************************************************************************/
static SUB_TABLE_SKEVTB_SC * CreateSkevtbSubTable(int offset)
{
    SUB_TABLE_SKEVTB_SC *new_sub_table;

    new_sub_table = &sub_table_pool_skevtb[offset];

    /* method overriding. its own methods */
    new_sub_table->class = &sub_table_class_skevtb_sc;
    new_sub_table->table_id_extension_1 = 0x0;
    new_sub_table->table_id_extension_2 = 0x0;
    new_sub_table->table_id_extension_3 = 0x0;
    new_sub_table->type = 0x0;
    new_sub_table->version_number = 0;
    new_sub_table->section_count = 0;
    new_sub_table->section = NULL;
    new_sub_table->parent = (TABLE *)&table_skevtb_sc;
    new_sub_table->status = ST_EMPTY;
    new_sub_table->xconnection = XCONNECTION_INVALID;

    return (new_sub_table);
}
#endif /* SKEVT_B_SCHEDULE */

/*******************************************************************************
 *
 *  Function Name : CreateDsmccSubTable
 *  Description   : Get DSMCC subtable from list of free subtables and initialise
 *                  the internal parameters.
 *
 *  Parameters    : int offset
 *  Changes       : sub_table_pool_dsmcc
 *  Returns       : SUB_TABLE_DSMCC *
 *
 ******************************************************************************/
static SUB_TABLE_DSMCC * CreateDsmccSubTable(int offset)
{
  SUB_TABLE_DSMCC *new_sub_table;

  new_sub_table = &sub_table_pool_dsmcc[offset];

  /* method overriding. its own methods */
  new_sub_table->class = &sub_table_class_dsmcc;

  new_sub_table->status = ST_EMPTY;
  new_sub_table->section = NULL;
  new_sub_table->section_count = 0;
  new_sub_table->xconnection = XCONNECTION_INVALID;
  /* Added for more severe HDI checking */
  new_sub_table->version_number = 0;
  new_sub_table->parent = (TABLE*)&table_dsmcc;
  return (new_sub_table);
}

#ifdef ENABLE_SCTE_SUBTITLES
/*******************************************************************************
 *
 *  Function Name : CreateSCTESubTable
 *  Description   : Get SCTE27 subtitles subtable from list of free subtables and
 *                  initialise the internal parameters.
 *
 *  Parameters    : int offset
 *  Changes       : sub_table_pool_dsmcc
 *  Returns       : SUB_TABLE_DSMCC *
 *
 ******************************************************************************/
static SUB_TABLE_SCTE_SUB* CreateSCTESubTable( int offset )
{
    SUB_TABLE_SCTE_SUB* new_sub_table = NULL;

    new_sub_table = &sub_table_pool_scte_subtitles[offset];

    /* method overriding. its own methods */
    new_sub_table->class          = &sub_table_class_scte_sub;
    new_sub_table->parent         = (TABLE*)&table_scte_subtitles;
    new_sub_table->xconnection    = XCONNECTION_INVALID;
    new_sub_table->status         = ST_EMPTY;
    new_sub_table->section        = NULL;
    new_sub_table->section_count  = 0;
    new_sub_table->version_number = 0;
    new_sub_table->pid            = 0;
    new_sub_table->request_handle = 0;

    return (new_sub_table);
}
#endif

#ifdef ENABLE_ATSC_SUPPORT
/*******************************************************************************
 *
 *  Function Name : CreateTVCTSubTable
 *  Description   : Get TVCT subtable from list of free subtables and
 *                  initialise the internal parameters.
 *
 *  Parameters    : int offset
 *  Changes       : sub_table_pool_tvct
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
static SUB_TABLE* CreateTVCTSubTable( int offset )
{
    SUB_TABLE* new_sub_table = NULL;

    new_sub_table = &sub_table_pool_tvct[offset];

    /* method overriding. its own methods */
    new_sub_table->class          = &sub_table_class_xconn;
    new_sub_table->parent         = (TABLE*)&table_tvct;

    return (new_sub_table);
}
#endif

#ifdef ENABLE_MHC_SUPPORT
/*******************************************************************************
 *
 *  Function Name : CreateMhcSubTable
 *  Description   : Get MHC subtable from list of free subtables and initialise
 *                  the internal parameters.
 *
 *  Parameters    : int offset
 *  Changes       : sub_table_pool_mhc
 *  Returns       : SUB_TABLE_MHC *
 *
 ******************************************************************************/
static SUB_TABLE_MHC * CreateMhcSubTable(int offset)
{
    SUB_TABLE_MHC *new_sub_table;

    new_sub_table = &sub_table_pool_mhc[offset];

    /* method overriding. its own methods */
    new_sub_table->class = &sub_table_class_mhc;

    new_sub_table->status = ST_EMPTY;
    new_sub_table->section = NULL;
    new_sub_table->section_count = 0;
    new_sub_table->xconnection = XCONNECTION_INVALID;
    /* Added for more severe HDI checking */
    new_sub_table->version_number = 0;
    new_sub_table->parent = (TABLE*)&table_mhc;
    return (new_sub_table);
}
#endif /* ENABLE_MHC_SUPPORT */
/*******************************************************************************
 *
 *  Function Name : CreatePatSubTable
 *  Description   : Get PAT subtable from list of free subtables and initialise
 *                  the internal parameters.
 *
 *  Parameters    : int offset
 *  Changes       : sub_table_pool_pat
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
static SUB_TABLE * CreatePatSubTable(int offset)
{
  SUB_TABLE *new_sub_table;

  new_sub_table = &sub_table_pool_pat[offset];

  /* method overriding. methods used by tables acquired in several xconn */
  new_sub_table->class = &sub_table_class_xconn;

  new_sub_table->status = ST_EMPTY;
  new_sub_table->section = NULL;
  new_sub_table->section_count = 0;
  new_sub_table->xconnection = XCONNECTION_INVALID;
  /* Added for more severe HDI checking */
  new_sub_table->version_number = 0;
  new_sub_table->parent = (TABLE *)&table_pat;
  return (new_sub_table);
}

/*******************************************************************************
 *
 *  Function Name : CreateNitSubTable
 *  Description   : Get NIT subtable from list of free subtables and initialise
 *                  the internal parameters.
 *
 *  Parameters    : int offset
 *  Changes       : sub_table_pool_nit
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
static SUB_TABLE_NIT * CreateNitSubTable(int offset)
{
  SUB_TABLE_NIT *new_sub_table;

  new_sub_table = &sub_table_pool_nit[offset];

  /* method overriding. methods used by tables acquired only in one xconn */
  new_sub_table->class = &sub_table_class_nit;

  new_sub_table->status = ST_EMPTY;
  new_sub_table->section = NULL;
  new_sub_table->section_count = 0;
  new_sub_table->xconnection = XCONNECTION_INVALID;
  /* Added for more severe HDI checking */
  new_sub_table->version_number = 0;
  new_sub_table->parent = (TABLE *)&table_nit;
  new_sub_table->incoming_section = NULL;
  new_sub_table->incoming_section_count = 0;
  return (new_sub_table);
}

/*******************************************************************************
 *
 *  Function Name : CreateBatSubTable
 *  Description   : Get BAT subtable from list of free subtables and initialise
 *                  the internal parameters.
 *
 *  Parameters    : int offset
 *  Changes       : sub_table_pool_bat
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
static SUB_TABLE_BAT * CreateBatSubTable(int offset)
{
  SUB_TABLE_BAT *new_sub_table;

  new_sub_table = &sub_table_pool_bat[offset];

  /* method overriding. methods used by tables acquired only in one xconn */
  new_sub_table->class = &sub_table_class_bat;

  new_sub_table->status = ST_EMPTY;
  new_sub_table->section = NULL;
  new_sub_table->section_count = 0;
  new_sub_table->xconnection = XCONNECTION_INVALID;
  /* Added for more severe HDI checking */
  new_sub_table->version_number = 0;
  new_sub_table->parent = (TABLE *)&table_bat;
  new_sub_table->incoming_section = NULL;
  new_sub_table->incoming_section_count = 0;
  return (new_sub_table);
}

/*******************************************************************************
 *
 *  Function Name : CreateCdtSubTable
 *  Description   : Get CDT subtable from list of free subtables and initialise
 *                  the internal parameters.
 *
 *  Parameters    : int offset
 *  Changes       : sub_table_pool_cdt
 *  Returns       : SUB_TABLE_CDT *
 *
 ******************************************************************************/
static SUB_TABLE_CDT * CreateCdtSubTable(int offset)
{
  SUB_TABLE_CDT *new_sub_table;

  new_sub_table = &sub_table_pool_cdt[offset];

  /* method overriding. its own methods */
  new_sub_table->class = &sub_table_class_cdt;

  new_sub_table->status = ST_EMPTY;
  new_sub_table->section = NULL;
  new_sub_table->section_count = 0;
  new_sub_table->xconnection = XCONNECTION_INVALID;
  /* Added for more severe HDI checking */
  new_sub_table->version_number = 0;
  new_sub_table->section_number = 0;

  new_sub_table->parent = (TABLE *)&table_cdt;
  new_sub_table->pid = ERROR;
  return (new_sub_table);
}

/*******************************************************************************
 *
 *  Function Name : CreateTdtSubTable
 *  Description   : Get TDT subtable from list of free subtables and initialise
 *                  the internal parameters.
 *
 *  Parameters    : int offset
 *  Changes       : sub_table_pool_tdt
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
static SUB_TABLE * CreateTdtSubTable(int offset)
{
  SUB_TABLE *new_sub_table;

  new_sub_table = &sub_table_pool_tdt[offset];

  /* method overriding. its own methods */
  new_sub_table->class = &sub_table_class_tdt;

  new_sub_table->status = ST_EMPTY;
  new_sub_table->section = NULL;
  new_sub_table->section_count = 0;
  new_sub_table->xconnection = XCONNECTION_INVALID;
  /* Added for more severe HDI checking */
  new_sub_table->version_number = 0;
  new_sub_table->parent = (TABLE *)&table_tdt;
  return (new_sub_table);
}

/*******************************************************************************
 *
 *  Function Name : CreatePdtSubTable
 *  Description   : Get PDT subtable from list of free subtables and initialise
 *                  the internal parameters.
 *
 *  Parameters    : int offset
 *  Changes       : sub_table_pool_pdt
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
static SUB_TABLE_PDT * CreatePdtSubTable(int offset)
{
  SUB_TABLE_PDT *new_sub_table;
  new_sub_table = &sub_table_pool_pdt[offset];

  /* method overriding. its own methods */
  new_sub_table->class = &sub_table_class_pdt;

  new_sub_table->status = ST_EMPTY;
  new_sub_table->section = NULL;
  new_sub_table->section_count = 0;
  new_sub_table->section_ptr = NULL;
  new_sub_table->xconnection = XCONNECTION_INVALID;
  /* Added for more severe HDI checking */
  new_sub_table->version_number = 0;
  new_sub_table->parent = (TABLE *)&table_pdt;
  new_sub_table->locked = 0;
#ifdef USE_OSAL_INTERFACE_API
  OSAL_CreateMutex(&new_sub_table->mutex,NULL);
#else
  new_sub_table->semaphore = OSSemCreate(1);
#endif
  memset(new_sub_table->sub_table_handle, 0,
        MAX_NUM_ST_CLBCK_FNS * sizeof(*new_sub_table->sub_table_handle)); /* initialise array */
  return (new_sub_table);
}

/*******************************************************************************
 *
 *  Function Name : CreateTotSubTable
 *  Description   : Get TOT subtable from list of free subtables and initialise
 *                  the internal parameters.
 *
 *  Parameters    : int offset
 *  Changes       : sub_table_pool_tot
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
static SUB_TABLE * CreateTotSubTable(int offset)
{
  SUB_TABLE *new_sub_table;

  new_sub_table = &sub_table_pool_tot[offset];

  /* method overriding. its own methods */
  new_sub_table->class = &sub_table_class_tot;

  new_sub_table->status = ST_EMPTY;
  new_sub_table->section = NULL;
  new_sub_table->section_count = 0;
  new_sub_table->xconnection = XCONNECTION_INVALID;
  /* Added for more severe HDI checking */
  new_sub_table->version_number = 0;
  new_sub_table->parent = (TABLE *)&table_tot;
  return (new_sub_table);
}

#ifdef NORTH_AMERICAN_CABLE
/*******************************************************************************
 *
 *  Function Name : CreateDeaSubTable
 *  Description   : Get DEA subtable from list of free subtables and initialise
 *                  the internal parameters.
 *
 *  Parameters    : int offset
 *  Changes       : sub_table_pool_tot
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
static SUB_TABLE * CreateDeaSubTable(int offset)
{
  SUB_TABLE *new_sub_table;

  new_sub_table = &sub_table_pool_dea[offset];

  /* method overriding. its own methods */
  new_sub_table->class = &sub_table_class_common;

  new_sub_table->status = ST_EMPTY;
  new_sub_table->section = NULL;
  new_sub_table->section_count = 0;
  new_sub_table->xconnection = XCONNECTION_INVALID;
  /* Added for more severe HDI checking */
  new_sub_table->version_number = 0;
  new_sub_table->parent = &table_dea;
  return (new_sub_table);
}
#endif

/*******************************************************************************
 *
 *  Function Name : InitFreeSubTableAssocs
 *  Description   : Initialises the free_sub_table_assocs free list with all the
 *                  available sub-table association objects.
 *
 *  Parameters    : None.
 *  Changes       : The contents of the free_sub_table_assocs free list.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void InitFreeSubTableAssocs(void)
{
  int cnt;
  SUB_TABLE_ASSOC *sta;

  for (cnt = 0; cnt < NUM_OF_SUB_TABLE_ASSOCS; cnt++)
  {
    sta = CreateSubTableAssoc(cnt);
    (*free_sub_table_assocs.Push)(&free_sub_table_assocs, sta);
  }
  return;
}

/*******************************************************************************
 *
 *  Function Name : InitFreePmtSubTables
 *  Description   : Initialises the free_pmt_sub_tables free list with all the
 *                  available pmt-sub-table objects.
 *
 *  Parameters    : None.
 *  Changes       : The contents of the free_pmt_sub_tables free list.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void InitFreePmtSubTables(void)
{
  int cnt;
  SUB_TABLE_PMT *sub_table;

  for (cnt = 0; cnt < NUM_OF_PMT_SUB_TABLES; cnt++)
  {
    sub_table = CreatePmtSubTable(cnt);
    (*free_pmt_sub_tables.Push)(&free_pmt_sub_tables, sub_table);
  }
  return;
}

#ifdef HBBTV_AIT_SUPPORT
/*******************************************************************************
 *
 *  Function Name : InitFreePmtSubTables
 *  Description   : Initialises the free_pmt_sub_tables free list with all the
 *                  available pmt-sub-table objects.
 *
 *  Parameters    : None.
 *  Changes       : The contents of the free_pmt_sub_tables free list.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void InitFreeAitSubTables(void)
{
    int cnt = 0;
  SUB_TABLE_AIT *sub_table;

  for (cnt = 0; cnt < NUM_OF_AIT_SUB_TABLES; cnt++)
  {
    sub_table = CreateAitSubTable(cnt);
    (*free_ait_sub_tables.Push)(&free_ait_sub_tables, sub_table);
  }
  return;
}
#endif /* HBBTV_AIT_SUPPORT */
/*******************************************************************************
 *
 *  Function Name : InitFreeSdtSubTables
 *  Description   : Initialises the free_sdt_sub_tables free list with all the
 *                  available sdt-sub-table objects.
 *
 *  Parameters    : None.
 *  Changes       : The contents of the free_sdt_sub_tables free list.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void InitFreeSdtSubTables(void)
{
  int cnt;
  SUB_TABLE_SDT *sub_table;

  for (cnt = 0; cnt < NUM_OF_SDT_SUB_TABLES; cnt++)
  {
    sub_table = CreateSdtSubTable(cnt);
    (*free_sdt_sub_tables.Push)(&free_sdt_sub_tables, sub_table);
  }
  return;
}

/*******************************************************************************
 *
 *  Function Name : InitFreeSdtaSubTables
 *  Description   : Initialises the free_sdta_sub_tables free list with all the
 *                  available sdta-sub-table objects.
 *
 *  Parameters    : None.
 *  Changes       : The contents of the free_sdt_sub_tables free list.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void InitFreeSdtaSubTables(void)
{
  int cnt;
  SUB_TABLE *sub_table;

  for (cnt = 0; cnt < NUM_OF_SDTA_SUB_TABLES; cnt++)
  {
    sub_table = CreateSdtaSubTable(cnt);
    (*free_sdta_sub_tables.Push)(&free_sdta_sub_tables, sub_table);
  }
  return;
}

/*******************************************************************************
 *
 *  Function Name : InitFreeEitPfSubTables
 *  Description   : Initialises the free_eit_pf_sub_tables free list with all the
 *                  available eit-pf-sub-table objects.
 *
 *  Parameters    : None.
 *  Changes       : The contents of the free_eit_pf_sub_tables free list.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void InitFreeEitPfSubTables(void)
{
  int cnt;
  SUB_TABLE_EIT_PF *sub_table;

  for (cnt = 0; cnt < NUM_OF_EIT_PF_SUB_TABLES; cnt++)
  {
    sub_table = CreateEitPfSubTable(cnt);
    (*free_eit_pf_sub_tables.Push)(&free_eit_pf_sub_tables, sub_table);
  }
  return;
}

/*******************************************************************************
 *
 *  Function Name : InitFreeEitRefSubTables
 *  Description   : Initialises the free_eit_pf_sub_tables free list with all the
 *                  available eit-ref-sub-table objects.
 *
 *  Parameters    : None.
 *  Changes       : The contents of the free_eit_ref_sub_tables free list.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void InitFreeEitRefSubTables(void)
{
  int cnt;
  SUB_TABLE *sub_table;

  for (cnt = 0; cnt < NUM_OF_EIT_REF_SUB_TABLES; cnt++)
  {
    sub_table = CreateEitRefSubTable(cnt);
    (*free_eit_ref_sub_tables.Push)(&free_eit_ref_sub_tables, sub_table);
  }
  return;
}

#ifndef CORE_DISABLE_DVBSI
/*******************************************************************************
 *
 *  Function Name : InitFreeEitScSubTables
 *  Description   : Initialises the free_eit_sc_sub_tables free lists with all
 *                  the available eit-sc-sub-table objects.
 *  Parameters    : None.
 *  Changes       : The contents of the free_eit_sc_sub_tables free lists.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void InitFreeEitScSubTables(void)
{
  int cnt;
  SUB_TABLE_EIT_SC *sub_table;

  for (cnt = 0; cnt < NUM_OF_EIT_SC_SUB_TABLES; cnt++)
  {
    sub_table = CreateEitScSubTable(cnt);
    (*free_eit_sc_sub_tables.Push)(&free_eit_sc_sub_tables, sub_table);
  }

#if defined (EITSC_FAST_LOAD) || defined (EITSC_OPEN_FILTER_MONITORING)
  for (cnt = NUM_OF_EIT_SC_SUB_TABLES; cnt < (NUM_OF_EIT_SC_SUB_TABLES+EITSC_OPEN_FILTER_SUBTABLE_CNT); cnt++)
  {
    sub_table = CreateEitScSubTable(cnt);
    (*free_eit_global_sub_tables.Push)(&free_eit_global_sub_tables, sub_table);
  }
#endif

  return;
}
#endif /* !CORE_DISABLE_DVBSI */

#ifdef SKEVT_B_SCHEDULE
/*******************************************************************************
 *
 *  Function Name : InitFreeSkevtbSubTables
 *  Description   :
 *  Parameters    : None.
 *  Changes       : The contents of the free_skevtb_sub_tables free lists.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void InitFreeSkevtbSubTables(void)
{
    int cnt;
    SUB_TABLE_SKEVTB_SC *sub_table;

    for (cnt = 0; cnt < NUM_OF_SKEVT_B_SUB_TABLES; cnt++)
    {
        sub_table = CreateSkevtbSubTable(cnt);
        (*free_skevtb_sub_tables.Push)(&free_skevtb_sub_tables, sub_table);
    }

    return;
}
#endif /* SKEVT_B_SCHEDULE */

#ifdef DSMCC_USED
/*******************************************************************************
 *
 *  Function Name : InitFreeDsmccSubTables
 *  Description   : Initialises the free_dsmcc_sub_tables free list with all the
 *                  available sub-table objects.
 *
 *  Parameters    : None.
 *  Changes       : The contents of the free_dsmcc_sub_tables free list.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void InitFreeDsmccSubTables(void)
{
  int cnt;
  SUB_TABLE_DSMCC *sub_table;

#ifdef CORE_DSMCC_OPEN_FILTER
    for(cnt = 0; cnt < DSMCC_OPEN_FILTER_SUBTABLE_CNT; cnt++)
    {
        sub_table = CreateDsmccSubTable(cnt);
        (*free_dsmcc_global_sub_tables.Push)(&free_dsmcc_global_sub_tables, sub_table);
    }
#endif /* CORE_DSMCC_OPEN_FILTER */

    for(cnt = DSMCC_OPEN_FILTER_SUBTABLE_CNT; cnt < NUM_OF_DSMCC_SUB_TABLES; cnt++)
  {
    sub_table = CreateDsmccSubTable(cnt);
    (*free_dsmcc_sub_tables.Push)(&free_dsmcc_sub_tables, sub_table);
  }
    
  return;
}
#endif /* DSMCC_USED */

#ifdef ENABLE_SCTE_SUBTITLES
/*******************************************************************************
 *
 *  Function Name : InitFreeSCTESubTables
 *  Description   : Initialises the free_scte_sub_tables free list with all the
 *                  available sub-table objects.
 *
 *  Parameters    : None.
 *  Changes       : The contents of the free_scte_sub_tables free list.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void InitFreeSCTESubTables(void)
{
    int cnt = 0;
    SUB_TABLE_SCTE_SUB *sub_table = NULL;

    for (cnt = 0; cnt < NUM_OF_SCTE_SUBTITLE_SUB_TABLES; cnt++)
    {
        sub_table = CreateSCTESubTable(cnt);
        (*free_scte_sub_tables.Push)(&free_scte_sub_tables, sub_table);
    }
}
#endif /* ENABLE_SCTE_SUBTITLES */

#ifdef ENABLE_ATSC_SUPPORT
/*******************************************************************************
 *
 *  Function Name : InitFreeTVCTSubTables
 *  Description   : Initialises the free_tvct_sub_tables free list with all the
 *                  available sub-table objects.
 *
 *  Parameters    : None.
 *  Changes       : The contents of the free_tvct_sub_tables free list.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void InitFreeTVCTSubTables(void)
{
    int cnt = 0;
    SUB_TABLE *sub_table = NULL;

    for (cnt = 0; cnt < NUM_OF_TVCT_SUB_TABLES; cnt++)
    {
        sub_table = CreateTVCTSubTable(cnt);
        (*free_tvct_sub_tables.Push)(&free_tvct_sub_tables, sub_table);
    }
}
#endif

#ifdef ENABLE_MHC_SUPPORT
/*******************************************************************************
 *
 *  Function Name : InitFreeMhcSubTables
 *  Description   : Initialises the free_mhc_sub_tables free list with all the
 *                  available sub-table objects.
 *
 *  Parameters    : None.
 *  Changes       : The contents of the free_mhc_sub_tables free list.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void InitFreeMhcSubTables(void)
{
    int cnt;
    SUB_TABLE_MHC *sub_table;

    for (cnt = 0; cnt < NUM_OF_MHC_SUB_TABLES; cnt++)
    {
        sub_table = CreateMhcSubTable(cnt);
        (*free_mhc_sub_tables.Push)(&free_mhc_sub_tables, sub_table);
    }
    return;
}
#endif /* ENABLE_MHC_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : InitFreePatSubTables
 *  Description   : Initialises the free_pat_sub_tables free list with all the
 *                  available sub-table objects.
 *
 *  Parameters    : None.
 *  Changes       : The contents of the free_pat_sub_tables free list.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void InitFreePatSubTables(void)
{
  int cnt;
  SUB_TABLE *sub_table;

  for (cnt = 0; cnt < NUM_OF_PAT_SUB_TABLES; cnt++)
  {
    sub_table = CreatePatSubTable(cnt);
    (*free_pat_sub_tables.Push)(&free_pat_sub_tables, sub_table);
  }
  return;
}

/*******************************************************************************
 *
 *  Function Name : InitFreeNitSubTables
 *  Description   : Initialises the free_nit_sub_tables free list with all the
 *                  available sub-table objects.
 *
 *  Parameters    : None.
 *  Changes       : The contents of the free_nit_sub_tables free list.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void InitFreeNitSubTables(void)
{
  int cnt;
  SUB_TABLE_NIT *sub_table;

  for (cnt = 0; cnt < NUM_OF_NIT_SUB_TABLES; cnt++)
  {
    sub_table = CreateNitSubTable(cnt);
    (*free_nit_sub_tables.Push)(&free_nit_sub_tables, sub_table);
  }
  return;
}

/*******************************************************************************
 *
 *  Function Name : InitFreeBatSubTables
 *  Description   : Initialises the free_bat_sub_tables free list with all the
 *                  available sub-table objects.
 *
 *  Parameters    : None.
 *  Changes       : The contents of the free_bat_sub_tables free list.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void InitFreeBatSubTables(void)
{
  int cnt;
  SUB_TABLE_BAT *sub_table;

  for (cnt = 0; cnt < NUM_OF_BAT_SUB_TABLES; cnt++)
  {
    sub_table = CreateBatSubTable(cnt);
    (*free_bat_sub_tables.Push)(&free_bat_sub_tables, sub_table);
  }
  return;
}

/*******************************************************************************
 *
 *  Function Name : InitFreeCdtSubTables
 *  Description   : Initialises the free_cdt_sub_tables free list with all the
 *                  available sub-table objects.
 *
 *  Parameters    : None.
 *  Changes       : The contents of the free_cdt_sub_tables free list.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void InitFreeCdtSubTables(void)
{
  int cnt;
  SUB_TABLE_CDT *sub_table;

  for (cnt = 0; cnt < NUM_OF_CDT_SUB_TABLES; cnt++)
  {
    sub_table = CreateCdtSubTable(cnt);
    (*free_cdt_sub_tables.Push)(&free_cdt_sub_tables, sub_table);
  }
  return;
}

/*******************************************************************************
 *
 *  Function Name : InitFreePdtSubTables
 *  Description   : Initialises the free_pdt_sub_tables free list with all the
 *                  available sub-table objects.
 *
 *  Parameters    : None.
 *  Changes       : The contents of the free_pdt_sub_tables free list.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void InitFreePdtSubTables(void)
{
  int cnt;
  SUB_TABLE_PDT *sub_table;

  for (cnt = 0; cnt < NUM_OF_PDT_SUB_TABLES; cnt++)
  {
    sub_table = CreatePdtSubTable(cnt);
    (*free_pdt_sub_tables.Push)(&free_pdt_sub_tables, sub_table);
  }
  return;
}

/*******************************************************************************
 *
 *  Function Name : InitFreeTdtSubTables
 *  Description   : Initialises the free_tdt_sub_tables free list with all the
 *                  available sub-table objects.
 *
 *  Parameters    : None.
 *  Changes       : The contents of the free_tdt_sub_tables free list.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void InitFreeTdtSubTables(void)
{
  int cnt;
  SUB_TABLE *sub_table;

  for (cnt = 0; cnt < NUM_OF_TDT_SUB_TABLES; cnt++)
  {
    sub_table = CreateTdtSubTable(cnt);
    (*free_tdt_sub_tables.Push)(&free_tdt_sub_tables, sub_table);
  }
  return;
}

/*******************************************************************************
 *
 *  Function Name : InitFreeTotSubTables
 *  Description   : Initialises the free_tot_sub_tables free list with all the
 *                  available sub-table objects.
 *
 *  Parameters    : None.
 *  Changes       : The contents of the free_tot_sub_tables free list.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void InitFreeTotSubTables(void)
{
  int cnt;
  SUB_TABLE *sub_table;

  for (cnt = 0; cnt < NUM_OF_TOT_SUB_TABLES; cnt++)
  {
    sub_table = CreateTotSubTable(cnt);
    (*free_tot_sub_tables.Push)(&free_tot_sub_tables, sub_table);
  }
  return;
}

#ifdef NORTH_AMERICAN_CABLE
/*******************************************************************************
 *
 *  Function Name : InitFreeDeaSubTables
 *  Description   : Initialises the free_dea_sub_tables free list with all the
 *                  available sub-table objects.
 *
 *  Parameters    : None.
 *  Changes       : The contents of the free_tot_sub_tables free list.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void InitFreeDeaSubTables(void)
{
  int cnt;
  SUB_TABLE *sub_table;

  for (cnt = 0; cnt < NUM_OF_DEA_SUB_TABLES; cnt++)
  {
    sub_table = CreateDeaSubTable(cnt);
    (*free_dea_sub_tables.Push)(&free_dea_sub_tables, sub_table);
  }
  return;
}
#endif


#ifdef  VG_SESSION_SUPPORT
/*******************************************************************************
 *
 *  Function Name : CreateCatSubTable
 *  Description   : This funciton will initialise and return a free sub-table.
 *
 *  Parameters    : int offset  - the offset of the sub-table in the
 *                :               associated sub-table list.
 *
 *  Changes       : None
 *  Returns       : SUB_TABLE_CAT *
 *
 ******************************************************************************/
static SUB_TABLE_CAT * CreateCatSubTable(int offset)
{
  SUB_TABLE_CAT *new_sub_table;

  new_sub_table = &sub_table_pool_cat[offset];

  /* method overriding. methods used by tables acquired in several xconn */
  new_sub_table->class = &sub_table_class_xconn;

  new_sub_table->status = ST_EMPTY;
  new_sub_table->section = NULL;
  new_sub_table->section_count = 0;
  new_sub_table->xconnection = XCONNECTION_INVALID;
  /* Added for more severe HDI checking */
  new_sub_table->version_number = 0;
  new_sub_table->parent = (TABLE *)&table_cat;
  memset(new_sub_table->sub_table_handle, 0,
        MAX_NUM_ST_CLBCK_FNS * sizeof(*new_sub_table->sub_table_handle)); /* initialise array */
  return (new_sub_table);
}

/*******************************************************************************
 *
 *  Function Name : InitFreeCatSubTables
 *  Description   : Initialises the free_cat_sub_tables free list with all the
 *                  available sub-table objects.
 *
 *  Parameters    : None.
 *  Changes       : The contents of the free_cat_sub_tables free list.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void InitFreeCatSubTables(void)
{
  int cnt;
  SUB_TABLE_CAT *sub_table;

  for (cnt = 0; cnt < NUM_OF_CAT_SUB_TABLES; cnt++)
  {
    sub_table = CreateCatSubTable(cnt);
    (*free_cat_sub_tables.Push)(&free_cat_sub_tables, sub_table);
  }
  return;
}

#endif

/*******************************************************************************
 *
 *  Function Name : InitFreeLists
 *  Description   : Initialise the free list of every tables.
 *
 *  Parameters    : None.
 *  Changes       : All free_...
 *  Returns       : None.
 *
 ******************************************************************************/
void InitialiseFreeLists(void)
{
  InitFreeSubTableAssocs();
  InitFreePmtSubTables();

#ifdef HBBTV_AIT_SUPPORT
  InitFreeAitSubTables();
#endif /* HBBTV_AIT_SUPPORT */

  InitFreeSdtSubTables();
  InitFreeSdtaSubTables();
  InitFreeEitPfSubTables();
#ifndef CORE_DISABLE_DVBSI
  InitFreeEitScSubTables();
#endif /* !CORE_DISABLE_DVBSI */
#ifdef SKEVT_B_SCHEDULE
  InitFreeSkevtbSubTables();
#endif /* SKEVT_B_SCHEDULE */
  InitFreeEitRefSubTables();
#ifdef DSMCC_USED
  InitFreeDsmccSubTables();
#endif /* DSMCC_USED */
  InitFreePatSubTables();
  InitFreeNitSubTables();
  InitFreeBatSubTables();
  InitFreeCdtSubTables();
  InitFreeTdtSubTables();
  InitFreePdtSubTables();
  InitFreeTotSubTables();
  InitFreeFloatingSubTables();
#ifdef NORTH_AMERICAN_CABLE
  InitFreeDeaSubTables();
#endif
#ifdef AZ_MODULE
  InitFreeLmtSubTables();
  InitFreeSmtSubTables();
  InitFreeEmtSubTables();
#endif
#ifdef OCT_USED
  InitFreeOctSubTables();
#endif

#ifdef PPV_MULTIOFFER_SUPPORT
  InitFreeMoeSubTables();
  InitFreeMooSubTables();
  InitFreeMoxSubTables();
  InitFreeMocSubTables();
#endif /* PPV_MULTIOFFER_SUPPORT */

#ifdef ENABLE_EITPF_OTHERS_SUPPORT
  InitFreeEitPfoSubTables();
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
#ifdef ENABLE_MHC_SUPPORT
    InitFreeMhcSubTables();
#endif /* ENABLE_MHC_SUPPORT */
#ifdef ENABLE_SCTE_SUBTITLES
    InitFreeSCTESubTables( );
#endif
#ifdef ENABLE_ATSC_SUPPORT
    InitFreeTVCTSubTables();
#endif
#ifdef ENABLE_SECTION_FILTER_SUPPORT
    InitFreeApitSubTables();
#endif

#ifdef VG_SESSION_SUPPORT
   InitFreeCatSubTables();
#endif
}

/*******************************************************************************
 *
 *  Function Name : CreateFreeFloatingSubTable
 *  Description   : This funciton will initialise and return a free sub-table.
 *
 *  Parameters    : int offset  - the offset of the sub-table in the
 *                :               associated sub-table list.
 *
 *  Changes       : None
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
static SUB_TABLE *CreateFreeFloatingSubTable(int offset)
{
    SUB_TABLE *new_sub_table;

    new_sub_table = &free_floating_sub_table_pool[offset];

    new_sub_table->class = &sub_table_class_common; /* base class methods */
    new_sub_table->status = ST_EMPTY;
    new_sub_table->section = NULL;
    new_sub_table->section_count = 0;
    new_sub_table->version_number = 0;
    new_sub_table->parent = NULL;       /* the parent of the table will be assigned later */
    new_sub_table->section = NULL;  /* section pointers will be added later */

    return(new_sub_table);
}

#ifdef OCT_USED
/*******************************************************************************
 *
 *  Function Name : CreateOctSubTable
 *  Description   : This funciton will initialise and return a free sub-table.
 *
 *  Parameters    : int offset  - the offset of the sub-table in the
 *                :               associated sub-table list.
 *
 *  Changes       : None
 *  Returns       : OOB_CFG_SUB_TABLE *
 *
 ******************************************************************************/
static SUB_TABLE *CreateOctSubTable(int offset)
{
    SUB_TABLE *new_sub_table;

    new_sub_table = &oct_sub_table_pool[offset];
    new_sub_table->class = &sub_table_class_common;    /* method overriding */
    new_sub_table->status = ST_EMPTY;
    new_sub_table->section = NULL;
    new_sub_table->section_count = 0;
    /* Added for more severe HDI checking */
    new_sub_table->version_number = 0;
    new_sub_table->parent = (TABLE *)&oob_configuration_table;

    return (new_sub_table);
}

/*******************************************************************************
 *
 *  Function Name : InitFreeOctSubTables
 *  Description   : This funciton will initialise free OCT sub-tables
 *                : and form the free_oct_sub_tables list for use by the
 *                : Core when adding OCT sub-tables.
 *
 *  Parameters    : void
 *
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
static void InitFreeOctSubTables(void)
{
    int i;
    SUB_TABLE *sub_table;

    for (i = 0; i < NUM_OF_OCT_SUB_TABLES; i++)
    {
        sub_table = CreateOctSubTable(i);
        FreeListPush(&free_oct_sub_tables, sub_table);
    }
    return;
}
#endif /*OCT_USED*/

/*******************************************************************************
 *
 *  Function Name : InitFreeFloatingSubTables
 *  Description   : This funciton will initialise all free floating sub-tables
 *                : and form the free_floating_sub_tables list for use by the
 *                : Core when adding supplementary sections.
 *
 *  Parameters    : void
 *
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
static void InitFreeFloatingSubTables(void)
{
    int i;
    SUB_TABLE *sub_table;

    for (i = 0; i < NUM_OF_FREE_FLOATING_SUB_TABLES; i++)
    {
        sub_table = CreateFreeFloatingSubTable(i);
        FreeListPush(&free_floating_sub_tables, sub_table);
    }
    return;
}


/*******************************************************************************
 *
 *  Function Name : GetFreeList
 *  Description   : This function will return the free list associated with a
 *                : specific table type, or NULL if the table type is not
 *                : recognised.
 *
 *  Parameters    : TABLE *table
 *  Changes       : free lists
 *  Returns       : FREE_LIST *
 *
 ******************************************************************************/
static FREE_LIST *GetFreeList(TABLE *table)
{
    FREE_LIST *free_list = NULL;

    switch(table->type)
    {
        case PMT:
            free_list = &free_pmt_sub_tables;
            break;
        case SDT:
            free_list = &free_sdt_sub_tables;
            break;
#ifndef CORE_DISABLE_DVBSI
        case EIT_SCHED:
            free_list = &free_eit_sc_sub_tables;
            break;
#endif /* !CORE_DISABLE_DVBSI */
#ifdef SKEVT_B_SCHEDULE
        case SKEVT_B:
            free_list = &free_skevtb_sub_tables;
            break;
#endif /* SKEVT_B_SCHEDULE */
        case EIT_PF:
            free_list = &free_eit_pf_sub_tables;
            break;
        case PDT:
            free_list = &free_pdt_sub_tables;
            break;
        case EIT_REF:
            free_list = &free_eit_ref_sub_tables;
            break;
        case NIT:
            free_list = &free_nit_sub_tables;
            break;
#ifdef DSMCC_USED
        case DSMCC:
            free_list = &free_dsmcc_sub_tables;
            break;
#endif /* DSMCC_USED */
#ifdef ENABLE_MHC_SUPPORT
        case MHC:
            free_list = &free_mhc_sub_tables;
            break;
#endif /* ENABLE_MHC_SUPPORT */
#ifdef AZ_MODULE
        case LMT:
            free_list = &free_lmt_sub_tables;
            break;
        case SMT:
            free_list = &free_smt_sub_tables;
            break;
        case EMT:
            free_list = &free_emt_sub_tables;
            break;
#endif
#ifdef OCT_USED
        case OCT:
            free_list = &free_oct_sub_tables;
            break;
#endif /* OCT_USED */
#ifdef PPV_MULTIOFFER_SUPPORT
        case MOE:
            free_list = &free_moe_sub_tables;
            break;
        case MOO:
            free_list = &free_moo_sub_tables;
            break;
        case MOX:
            free_list = &free_mox_sub_tables;
            break;
        case MOC:
            free_list = &free_moc_sub_tables;
            break;
#endif /* PPV_MULTIOFFER_SUPPORT */

#ifdef ENABLE_EITPF_OTHERS_SUPPORT
        case EIT_PFO:
            free_list = &free_eit_pfo_sub_tables;
            break;
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
    /* the following types all use generic TABLE and SUB_TABLE definitions */
        case PAT:
        case CAT:
        case BAT:
        case TOT:
        case TDT:
        case CDT:
        case DEA:
            free_list = &free_floating_sub_tables;
            break;

#ifdef HBBTV_AIT_SUPPORT
        case AIT:
            free_list = &free_ait_sub_tables;
            break;
#endif /* HBBTV_AIT_SUPPORT */

#ifdef ENABLE_SCTE_SUBTITLES
        case SCTE_SUB:
            free_list = &free_scte_sub_tables;
            break;
#endif

        default:
            break;
    }

    return(free_list);
}

/*******************************************************************************
 *
 *  Function Name : GetSubTableClass()
 *  Description   : This function will return the sub-table class pointer to
 *                : be assigned to sub-tables of that table.
 *
 *  Parameters    : TABLE *table
 *  Changes       : free lists
 *  Returns       : FREE_LIST *
 *
 ******************************************************************************/
static void *GetSubTableClass(TABLE *table)
{
    void *p_class;

    switch(table->type)
    {
        case CDT:
            p_class = (void*)&sub_table_class_cdt;
            break;
        case PMT:
            p_class = (void*)&sub_table_class_pdt;
            break;
#ifndef CORE_DISABLE_DVBSI
        case EIT_SCHED:
            p_class = (void*)&sub_table_class_eit_sc;
            break;
#endif /* !CORE_DISABLE_DVBSI */
#ifdef SKEVT_B_SCHEDULE
        case SKEVT_B:
            p_class = (void*)&sub_table_class_skevtb_sc;
            break;
#endif /* SKEVT_B_SCHEDULE */
        case DSMCC:
            p_class = (void*)&sub_table_class_dsmcc;
            break;
#ifdef ENABLE_MHC_SUPPORT
        case MHC:
            p_class = (void*)&sub_table_class_mhc;
            break;
#endif /* ENABLE_MHC_SUPPORT */
        case TOT:
            p_class = (void*)&sub_table_class_tot;
            break;
        case TDT:
            p_class = (void*)&sub_table_class_tdt;
            break;
#ifdef AZ_MODULE
        case LMT:
            p_class = (void*)&sub_table_class_common;
            break;
        case SMT:
            p_class = (void*)&sub_table_class_common;
            break;
        case EMT:
            p_class = (void*)&sub_table_class_common;
            break;
#endif
#ifdef OCT_USED
        case OCT:
            p_class = (void*)&sub_table_class_common;
            break;
#endif /* OCT_USED */
#ifdef PPV_MULTIOFFER_SUPPORT
        case MOE:
            p_class = (void*)&sub_table_class_moe;
            break;
        case MOO:
            p_class = (void*)&sub_table_class_moo;
            break;
        case MOX:
            p_class = (void*)&sub_table_class_mox;
            break;
        case MOC:
            p_class = (void*)&sub_table_class_moc;
            break;
#endif /* PPV_MULTIOFFER_SUPPORT */

#ifdef ENABLE_EITPF_OTHERS_SUPPORT
        case EIT_PFO:
            p_class = (void*)&sub_table_class_eit_pfo;
            break;
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */

#ifdef HBBTV_AIT_SUPPORT
        case AIT:
            p_class = (void*)&sub_table_class_ait;
            break;
#endif /* HBBTV_AIT_SUPPORT */

#ifdef ENABLE_SCTE_SUBTITLES
        case SCTE_SUB:
            p_class = (void*)&sub_table_class_scte_sub;
            break;
#endif

    /* the following types all use generic TABLE and SUB_TABLE definitions */
        case PDT:
        case EIT_REF:
        case EIT_PF:
        case SDT:
        case PAT:
        case CAT:
        case NIT:
        case BAT:
        case DEA:
        default:
            p_class = (void*)&sub_table_class_common;
            break;
    }

    return(p_class);
}

/*******************************************************************************
 *
 *  Function Name : GetFreeSubTable
 *  Description   : This function will locate a tables free list and pop a new
 *                : sub-table from it.
 *
 *  Parameters    : TABLE *table
 *  Changes       : free lists
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
SUB_TABLE *GetFreeSubTable(TABLE *table)
{
    FREE_LIST *free_list;
    SUB_TABLE *sub_table = NULL;

    if(table != NULL)
    {
        free_list = GetFreeList(table);

        if(free_list != NULL)
        {
            sub_table = (*free_list->Pop)(free_list);

            if(free_list == &free_floating_sub_tables)
            {
                /*
                 * this table is using the free floating sub-tables, and
                 * so we must associate with it the parent table.
                 */
                sub_table->parent = table;
                sub_table->class = GetSubTableClass(table);
            }
        }
    }

    return(sub_table);
}

/*******************************************************************************
 *
 *  Function Name : ReturnFreeSubTable
 *  Description   : This function will return a table to its parent free list,
 *                : this is the sister routine of GetFreeSubTable()
 *
 *  Parameters    : SUB_TABLE *sub_table
 *  Changes       : free lists
 *  Returns       : void
 *
 ******************************************************************************/
void ReturnFreeSubTable(SUB_TABLE *sub_table)
{
    FREE_LIST *free_list;

    if(sub_table != NULL)
    {
        free_list = GetFreeList(sub_table->parent);

        if(free_list != NULL)
        {
            (*free_list->Push)(free_list, sub_table);
        }
    }
}

#ifdef AZ_MODULE
/*******************************************************************************
 *
 *  Function Name : CreateLmtSubTable
 *  Description   : This funciton will initialise and return a free sub-table.
 *
 *  Parameters    : int offset  - the offset of the sub-table in the
 *                :               associated sub-table list.
 *
 *  Changes       : None
 *  Returns       : LMT_SUB_TABLE *
 *
 ******************************************************************************/
static SUB_TABLE * CreateLmtSubTable(int offset)
{
    SUB_TABLE *new_sub_table;

    new_sub_table = &lmt_sub_table_pool[offset];
    new_sub_table->class = &sub_table_class_common;    /* method overriding */
    new_sub_table->status = ST_EMPTY;
    new_sub_table->section = NULL;
    new_sub_table->section_count = 0;
    /* Added for more severe HDI checking */
    new_sub_table->version_number = 0;
    new_sub_table->parent = (TABLE*)&language_module_table;
    return (new_sub_table);
}

/*******************************************************************************
 *
 *  Function Name : CreateSmtSubTable
 *  Description   : This funciton will initialise and return a free sub-table.
 *
 *  Parameters    : int offset  - the offset of the sub-table in the
 *                :               associated sub-table list.
 *
 *  Changes       : None
 *  Returns       : SMT_SUB_TABLE *
 *
 ******************************************************************************/
static SUB_TABLE * CreateSmtSubTable(int offset)
{
    SUB_TABLE *new_sub_table;

    new_sub_table = &smt_sub_table_pool[offset];
    new_sub_table->class = &sub_table_class_common;    /* method overriding */
    new_sub_table->status = ST_EMPTY;
    new_sub_table->section = NULL;
    new_sub_table->section_count = 0;
    /* Added for more severe HDI checking */
    new_sub_table->version_number = 0;
    new_sub_table->parent = (TABLE*)&service_module_table;
    return (new_sub_table);
}

/*******************************************************************************
 *
 *  Function Name : CreateEmtSubTable
 *  Description   : This funciton will initialise and return a free sub-table.
 *
 *  Parameters    : int offset  - the offset of the sub-table in the
 *                :               associated sub-table list.
 *
 *  Changes       : None
 *  Returns       : EMT_SUB_TABLE *
 *
 ******************************************************************************/
static SUB_TABLE * CreateEmtSubTable(int offset)
{
    SUB_TABLE *new_sub_table;

    new_sub_table = &emt_sub_table_pool[offset];
    new_sub_table->class = &sub_table_class_common;    /* method overriding */
    new_sub_table->status = ST_EMPTY;
    new_sub_table->section = NULL;
    new_sub_table->section_count = 0;
    /* Added for more severe HDI checking */
    new_sub_table->version_number = 0;
    new_sub_table->parent = (TABLE*)&event_module_table;
    return (new_sub_table);
}

/*******************************************************************************
 *
 *  Function Name : InitFreeLmtSubTables
 *  Description   : This funciton will initialise free LMT sub-tables
 *                : and form the free_lmt_sub_tables list for use by the
 *                : Core when adding LMT sub-tables.
 *
 *  Parameters    : void
 *
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
void InitFreeLmtSubTables(void)
{
    int i;
    SUB_TABLE *sub_table;

    for (i = 0; i < NUM_OF_LMT_SUB_TABLES; i++)
    {
        sub_table = CreateLmtSubTable(i);
        FreeListPush(&free_lmt_sub_tables, sub_table);
    }
    return;
}

/*******************************************************************************
 *
 *  Function Name : InitFreeSmtSubTables
 *  Description   : This funciton will initialise free SMT sub-tables
 *                : and form the free_smt_sub_tables list for use by the
 *                : Core when adding SMT sub-tables.
 *
 *  Parameters    : void
 *
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
void InitFreeSmtSubTables(void)
{
    int i;
    SUB_TABLE *sub_table;

    for (i = 0; i < NUM_OF_SMT_SUB_TABLES; i++)
    {
        sub_table = CreateSmtSubTable(i);
        FreeListPush(&free_smt_sub_tables, sub_table);
    }
    return;
}

/*******************************************************************************
 *
 *  Function Name : InitFreeEmtSubTables
 *  Description   : This funciton will initialise free EMT sub-tables
 *                : and form the free_emt_sub_tables list for use by the
 *                : Core when adding EMT sub-tables.
 *
 *  Parameters    : void
 *
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
void InitFreeEmtSubTables(void)
{
    int i;
    SUB_TABLE *sub_table;

    for (i = 0; i < NUM_OF_EMT_SUB_TABLES; i++)
    {
        sub_table = CreateEmtSubTable(i);
        FreeListPush(&free_emt_sub_tables, sub_table);
    }
    return;
}
#endif /* AZ_MODULE */
#ifdef PPV_MULTIOFFER_SUPPORT
/*******************************************************************************
 *
 *  Function Name : CreateMoeSubTable
 *  Description   : Get MOE subtable from list of free subtables and initialise
 *                  the internal parameters.
 *
 *  Parameters    : int offset
 *  Changes       : sub_table_pool_moe
 *  Returns       : SUB_TABLE*
 *
 ******************************************************************************/
static SUB_TABLE_MOE* CreateMoeSubTable(int offset)
{
  SUB_TABLE_MOE *new_sub_table;

  new_sub_table = &sub_table_pool_moe[offset];

  /* method overriding. its own methods */
  new_sub_table->class = &sub_table_class_moe;

  new_sub_table->parent = (TABLE *)&table_moe;
  new_sub_table->xconnection = XCONNECTION_INVALID;
  return (new_sub_table);
}

/*******************************************************************************
 *
 *  Function Name : InitFreeMoeSubTables
 *  Description   : Initialises the free_moe_sub_tables free lists with all
 *                  the available moe-sub-tables objects.
 *  Parameters    : None.
 *  Changes       : The contents of the free_moe_sub_tables free lists.
 *  Returns       : None.
 *
 ******************************************************************************/
static void InitFreeMoeSubTables(void)
{
  int cnt;
  SUB_TABLE_MOE *sub_table;

  for (cnt = 0; cnt < NUM_OF_MOE_SUB_TABLES; cnt++)
  {
    sub_table = CreateMoeSubTable(cnt);
    (*free_moe_sub_tables.Push)(&free_moe_sub_tables, sub_table);
  }
  return;
}

/*******************************************************************************
 *
 *  Function Name : CreateMooSubTable
 *  Description   : Get MOO subtable from list of free subtables and initialise
 *                  the internal parameters.
 *
 *  Parameters    : int offset
 *  Changes       : sub_table_pool_moo
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
static SUB_TABLE_MOO* CreateMooSubTable(int offset)
{
  SUB_TABLE_MOO *new_sub_table;

  new_sub_table = &sub_table_pool_moo[offset];

  /* method overriding. its own methods */
  new_sub_table->class = &sub_table_class_moo;

  new_sub_table->parent = (TABLE *)&table_moo;
  new_sub_table->xconnection = XCONNECTION_INVALID;
  return (new_sub_table);
}

/*******************************************************************************
 *
 *  Function Name : InitFreeMooSubTables
 *  Description   : Initialises the free_moo_sub_tables free lists with all
 *                  the available moo-sub-tables objects.
 *  Parameters    : None.
 *  Changes       : The contents of the free_moo_sub_tables free lists.
 *  Returns       : None.
 *
 ******************************************************************************/
static void InitFreeMooSubTables(void)
{
  int cnt;
  SUB_TABLE_MOO *sub_table;

  for (cnt = 0; cnt < NUM_OF_MOO_SUB_TABLES; cnt++)
  {
    sub_table = CreateMooSubTable(cnt);
    (*free_moo_sub_tables.Push)(&free_moo_sub_tables, sub_table);
  }
  return;
}


/*******************************************************************************
 *
 *  Function Name : CreateMoxSubTable
 *  Description   : Get MOX subtable from list of free subtables and initialise
 *                  the internal parameters.
 *
 *  Parameters    : int offset
 *  Changes       : sub_table_pool_mox
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
static SUB_TABLE* CreateMoxSubTable(int offset)
{
  SUB_TABLE *new_sub_table;

  new_sub_table = &sub_table_pool_mox[offset];

  /* method overriding. its own methods */
  new_sub_table->class = &sub_table_class_mox;

  new_sub_table->parent = (TABLE *)&table_mox;
  new_sub_table->xconnection = XCONNECTION_INVALID;
  return (new_sub_table);
}

/*******************************************************************************
 *
 *  Function Name : InitFreeMoxSubTables
 *  Description   : Initialises the free_mox_sub_tables free lists with all
 *                  the available mox-sub-tables objects.
 *  Parameters    : None.
 *  Changes       : The contents of the free_mox_sub_tables free lists.
 *  Returns       : None.
 *
 ******************************************************************************/
static void InitFreeMoxSubTables(void)
{
  int cnt;
  SUB_TABLE *sub_table;

  for (cnt = 0; cnt < NUM_OF_MOX_SUB_TABLES; cnt++)
  {
    sub_table = CreateMoxSubTable(cnt);
    (*free_mox_sub_tables.Push)(&free_mox_sub_tables, sub_table);
  }
  return;
}

/*******************************************************************************
 *
 *  Function Name : CreateMocSubTable
 *  Description   : Get MOC subtable from list of free subtables and initialise
 *                  the internal parameters.
 *
 *  Parameters    : int offset
 *  Changes       : sub_table_pool_moc
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
static SUB_TABLE* CreateMocSubTable(int offset)
{
  SUB_TABLE *new_sub_table;

  new_sub_table = &sub_table_pool_moc[offset];

  /* method overriding. its own methods */
  new_sub_table->class = &sub_table_class_moc;

  new_sub_table->parent = (TABLE *)&table_moc;
  new_sub_table->xconnection = XCONNECTION_INVALID;
  return (new_sub_table);
}

/*******************************************************************************
 *
 *  Function Name : InitFreeMocSubTables
 *  Description   : Initialises the free_moc_sub_tables free lists with all
 *                  the available moc-sub-tables objects.
 *  Parameters    : None.
 *  Changes       : The contents of the free_moc_sub_tables free lists.
 *  Returns       : None.
 *
 ******************************************************************************/
static void InitFreeMocSubTables(void)
{
  int cnt;
  SUB_TABLE *sub_table;

  for (cnt = 0; cnt < NUM_OF_MOC_SUB_TABLES; cnt++)
  {
    sub_table = CreateMocSubTable(cnt);
    (*free_moc_sub_tables.Push)(&free_moc_sub_tables, sub_table);
  }
  return;
}

#endif /* PPV_MULTIOFFER_SUPPORT */

#ifdef ENABLE_EITPF_OTHERS_SUPPORT
/*******************************************************************************
 *
 *  Function Name : InitFreeEitPfoSubTables
 *  Description   : Initialises the free_eit_pfo_sub_tables free lists with all
 *                  the available eit-pfo-sub-table objects.
 *  Parameters    : None.
 *  Changes       : The contents of the free_eit_pfo_sub_tables free lists.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void InitFreeEitPfoSubTables(void)
{
  int cnt;
  SUB_TABLE_EIT_PFO *sub_table;

  for (cnt = 0; cnt < NUM_OF_EIT_PFO_SUB_TABLES; cnt++)
  {
    sub_table = CreateEitPfoSubTable(cnt);
    (*free_eit_pfo_sub_tables.Push)(&free_eit_pfo_sub_tables, sub_table);
  }
  return;
}

/*******************************************************************************
 *
 *  Function Name : CreateEitPfoSubTable
 *  Description   : Get EIT-PFO subtable from list of free subtables and initialise
 *                  the internal parameters.
 *
 *  Parameters    : int offset
 *  Changes       : sub_table_pool_eit_pfo
 *  Returns       : SUB_TABLE_EIT_PFO *
 *
 ******************************************************************************/
static SUB_TABLE_EIT_PFO * CreateEitPfoSubTable(int offset)
{
  SUB_TABLE_EIT_PFO *new_sub_table;

  new_sub_table = &sub_table_pool_eit_pfo[offset];

  /* method overriding. its own methods */
  new_sub_table->class = &sub_table_class_eit_pfo;

  new_sub_table->parent = (TABLE *)&table_eit_pfo;
  new_sub_table->xconnection = XCONNECTION_INVALID;
  return (new_sub_table);
}

#endif /*ENABLE_EITPF_OTHERS_SUPPORT */

#ifdef ENABLE_SECTION_FILTER_SUPPORT
/*******************************************************************************
 *
 *  Function Name : CreateApitSubTable
 *  Description   : Get APIT subtable from list of free subtables and initialise
 *                  the internal parameters.
 *
 *  Parameters    : int offset
 *  Changes       : sub_table_pool_apit
 *  Returns       : SUB_TABLE_APIT *
 *
 ******************************************************************************/
static SUB_TABLE_APIT *CreateApitSubTable(int offset)
{
    SUB_TABLE_APIT *new_sub_table;
    new_sub_table = &sub_table_pool_apit[offset];

    /* method overriding. its own methods */
    new_sub_table->class = &sub_table_class_apit;
    new_sub_table->status = ST_EMPTY;
    new_sub_table->section = NULL;
    new_sub_table->section_count = 0;
    new_sub_table->xconnection = XCONNECTION_INVALID;

    /* Added for more severe HDI checking */
    new_sub_table->version_number = 0;

    new_sub_table->parent = (TABLE *)&table_apit;
    new_sub_table->tag = NULL;
    memset(&(new_sub_table->acq_params), 0x00, sizeof(ACQUISITION_PARAMETERS));
    new_sub_table->notify = NULL;
    return (new_sub_table);
}

/*******************************************************************************
 *
 *  Function Name : InitFreeApitSubTables
 *  Description   : Initialises the free_apit_sub_tables free lists with all
 *                  the available apit-sub-table objects.
 *  Parameters    : None.
 *  Changes       : The contents of the free_apit_sub_tables free lists.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void InitFreeApitSubTables(void)
{
    int cnt;
    SUB_TABLE_APIT *sub_table;

    for(cnt = 0; cnt < NUM_OF_APIT_SUB_TABLES; cnt++)
    {
        sub_table = CreateApitSubTable(cnt);
        (*free_apit_sub_tables.Push)(&free_apit_sub_tables, sub_table);
    }
    return; 
}
#endif

