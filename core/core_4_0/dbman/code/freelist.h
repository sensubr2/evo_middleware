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
*  File Name           :  freelist.h
*  Author              :  J L Cunningham
*  Originated          :  25/01/96
*
*  Description         :  Definitions of lists of subtables.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.10  $$Author:   ramaraom  $$Date:   Aug 16 2006 12:10:42  $
*
******************************************************************************/

#ifndef FREE_LIST_INCLUDED
#define FREE_LIST_INCLUDED


/* linkable inherited from by each free list object */

typedef struct Linkable
{
    struct Linkable *next;
} LINKABLE;

/* free list class */

typedef struct FreeList
{
    void (* Push)(struct FreeList *self, void *linkable);
    void * (* Pop)(struct FreeList *self);
    LINKABLE *top;
    USHORT item_count;
} FREE_LIST;

/* define free lists */
extern FREE_LIST free_sub_table_assocs;
extern FREE_LIST free_pmt_sub_tables;
extern FREE_LIST free_sdt_sub_tables;
extern FREE_LIST free_sdta_sub_tables;
extern FREE_LIST free_eit_pf_sub_tables;
extern FREE_LIST free_eit_ref_sub_tables;
extern FREE_LIST free_eit_sc_sub_tables;
#ifdef SKEVT_B_SCHEDULE
extern FREE_LIST free_skevtb_sub_tables;
#endif /*SKEVT_B_SCHEDULE*/
#if defined (EITSC_FAST_LOAD) || defined (EITSC_OPEN_FILTER_MONITORING)
extern FREE_LIST free_eit_global_sub_tables;
#endif

#ifdef ENABLE_SCTE_SUBTITLES
extern FREE_LIST free_scte_sub_tables;
#endif

#ifdef HBBTV_AIT_SUPPORT
extern FREE_LIST free_ait_sub_tables;
#endif /* HBBTV_AIT_SUPPORT */

#ifdef DSMCC_USED
extern FREE_LIST free_dsmcc_sub_tables;

#ifdef CORE_DSMCC_OPEN_FILTER
extern FREE_LIST free_dsmcc_global_sub_tables;
#endif /* CORE_DSMCC_OPEN_FILTER */
#endif /* DSMCC_USED */

#ifdef ENABLE_MHC_SUPPORT
extern FREE_LIST free_mhc_sub_tables;
#endif /* ENABLE_MHC_SUPPORT */
extern FREE_LIST free_pat_sub_tables;
extern FREE_LIST free_cat_sub_tables;
extern FREE_LIST free_nit_sub_tables;
extern FREE_LIST free_bat_sub_tables;
extern FREE_LIST free_cdt_sub_tables;
extern FREE_LIST free_tdt_sub_tables;
extern FREE_LIST free_pdt_sub_tables;
extern FREE_LIST free_tot_sub_tables;

#ifdef OCT_USED
extern FREE_LIST free_oct_sub_tables;
#endif /* OCT_USED */

#ifdef NORTH_AMERICAN_CABLE
extern FREE_LIST free_dea_sub_tables;
#endif
#ifdef AZ_MODULE
extern FREE_LIST free_lmt_sub_tables;
extern FREE_LIST free_smt_sub_tables;
extern FREE_LIST free_emt_sub_tables;
#endif /* AZ_MODULE */

#ifdef PPV_MULTIOFFER_SUPPORT
extern FREE_LIST free_moe_sub_tables;
extern FREE_LIST free_moo_sub_tables;
extern FREE_LIST free_mox_sub_tables;
extern FREE_LIST free_moc_sub_tables;
#endif /* PPV_MULTIOFFER_SUPPORT */

#ifdef ENABLE_EITPF_OTHERS_SUPPORT
extern FREE_LIST free_eit_pfo_sub_tables;
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */

#ifdef ENABLE_ATSC_SUPPORT
extern FREE_LIST free_tvct_sub_tables;
#endif

#ifdef ENABLE_SECTION_FILTER_SUPPORT
extern FREE_LIST free_apit_sub_tables;
#endif

extern void InitialiseFreeLists(void);

SUB_TABLE *GetFreeSubTable(TABLE *table);

void ReturnFreeSubTable(SUB_TABLE *sub_table);

#endif

