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
*  Project Name        :  XTV - API 4
*  Task/Module Name    :  API DB MANAGER
*  File Name           :  apidbm.h
*  Author              :  J L Cunningham
*  Originated          :  25/01/96 09:22:05
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.10  $$Author:   rameshbabup  $$Date:   Jun 22 2007 17:24:32  $
*
******************************************************************************/

#ifndef API_DBM_INCLUDED
#define API_DBM_INCLUDED


/* EIT SC number of days */
typedef enum {DAYS_0_3, DAYS_4_7} EIT_SCHED_DAYS;

/* external event payloads */

typedef struct pl_new_eit_pf_sub_table_
{
    SERVICE_REF service;
} PL_NEW_EIT_PF_SUB_TABLE;

typedef struct pl_new_eit_ref_sub_table_
{
    SERVICE_REF service;
} PL_NEW_EIT_REF_SUB_TABLE;

typedef struct pl_new_eit_sch_sub_table_
{
    SERVICE_REF service;
    EIT_SCHED_DAYS days;
} PL_NEW_EIT_SCH_SUB_TABLE;

typedef struct pl_new_bat_sub_table_
{
    USHORT bouquet_id;
} PL_NEW_BAT_SUB_TABLE;

typedef struct pl_new_nit_sub_table_
{
    USHORT network_id;
} PL_NEW_NIT_SUB_TABLE;

typedef struct new_sdt_sub_table_
{
    USHORT transport_stream_id;
    USHORT original_network_id;
} PL_NEW_SDT_SUB_TABLE;

typedef struct new_pdt_sub_table_
{
    UBYTE table_id;
    TABLE_ID_COMBINATIONS sub_table_id_mask;
    USHORT table_id_extension_1;
    USHORT table_id_extension_2;
    USHORT table_id_extension_3;
} PL_NEW_PDT_SUB_TABLE;

typedef struct pl_az_data_available_
{
	USHORT no_of_events;
}PL_AZ_DATA_AVAILABLE;

typedef struct PL_NEW_PUSH_CRID_
{
	DVB_EVENT_REF event_ref;
    ULONG     push_id;
	ULONG exp_date;
}PL_NEW_PUSH_CRID;
/* external functional interface */

#define BAT_BOUQUET_ENABLED         OK   /* status return */
#define BAT_MAX_BOUQUETS_ENABLED    0xDB00

#define BAT_BOUQUET_DISABLED        OK   /* status return */
#define BAT_BOUQUET_NOT_ENABLED     0xDB01

#define EIT_SERVICE_ENABLED         OK   /* status returns */
#define EIT_MAX_SERVICES_ENABLED    0xDB02

#define EIT_SERVICE_DISABLED        OK   /* status returns */
#define EIT_SERVICE_NOT_ENABLED     0xDB03

#define PDT_SUB_TABLE_ENABLED       OK   /* status return */
#define PDT_MAX_SUB_TABLES_ENABLED  0xDB04

#define PDT_SUB_TABLE_DISABLED      OK   /* status return */
#define PDT_SUB_TABLE_NOT_ENABLED   0xDB05

#define LMT_SUB_TABLE_ENABLED      	OK   /* status return */
#define LMT_MAX_SUB_TABLES_ENABLED  0xDB06

#define LMT_SUB_TABLE_DISABLED      OK   /* status return */
#define LMT_SUB_TABLE_NOT_ENABLED   0xDB07

#define SMT_SUB_TABLE_ENABLED      	OK   /* status return */
#define SMT_MAX_SUB_TABLES_ENABLED  0xDB08

#define SMT_SUB_TABLE_DISABLED      OK   /* status return */
#define SMT_SUB_TABLE_NOT_ENABLED   0xDB09

#define EMT_SUB_TABLE_ENABLED      	OK   /* status return */
#define EMT_MAX_SUB_TABLES_ENABLED  0xDB0A

#define EMT_SUB_TABLE_DISABLED      OK   /* status return */
#define EMT_SUB_TABLE_NOT_ENABLED   0xDB0B

STATUS APIEnableBouquet(USHORT bouquet_id);
STATUS APIDisableBouquet(void);

STATUS APIEnableEitService(const SERVICE_REF *service_ref /* \XRPC IN */, TABLE_TYPE table);
STATUS APIDisableEitService(const SERVICE_REF *service_ref/* \XRPC IN */, TABLE_TYPE table);
STATUS APIDisableAllEitServices(TABLE_TYPE table);

STATUS APICommenceScheduleOrder(void);
STATUS APIFinishScheduleOrder(void);

STATUS APISetNetworkId(USHORT network_id);
STATUS APISetTablePID(TABLE_TYPE table_type, USHORT pid);
#endif

