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
*  Task/Module Name    :  DB Manager: Service Description Table
*  File Name           :  sdt_tb.h
*  Author              :  J L Cunningham
*  Originated          :  06/02/96
*
*  Description         :  Service Description Table definitions.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.11  $$Author:   ramaraom  $$Date:   Nov 13 2006 17:13:14  $
*
******************************************************************************/

#ifndef SDT_TB_INCLUDED
#define SDT_TB_INCLUDED

#ifdef SDT_OPEN_FILTER_MONITORING
#define INVALID_SDT_VERSION (0xFF)
#endif

/* table class */

typedef struct table_sdt
{
    /* methods */
    const struct table_class_sdt *const class;
    /* attributes */
    TABLE_TYPE type;
    UBYTE locked;
    UBYTE task_id;
#ifdef USE_OSAL_INTERFACE_API
    OSAL_MUTEX mutex;
#else
    OS_EVENT *semaphore;
#endif
	ACQUISITION_CONTROLLER *acquisition_control;
    /* sub table list */
    SUB_TABLE *sub_table;                   /* used by database */
    /* negative filtering */
    BOOLEAN use_negative_filter;
    /* sub table mode */
    TABLE_TYPE mode;                        /* nit or bat only */
    BOOLEAN current_ts_ref_valid;

#ifdef SDT_OPEN_FILTER_MONITORING
    TS_CLNT_DB *sdt_ts_clnt_db;
#endif

} TABLE_SDT;

typedef struct table_class_sdt
{
    void (*Initialise)(TABLE *self);
    void (*ScheduleTable)(TABLE *self, XCONNECTION xconnection);
    void (*DescheduleTable)(TABLE *self, XCONNECTION xconnection);
    void (*XconnectionCreated)(TABLE *self, XCONNECTION xconnection);
    void (*XconnectionDestroyed)(TABLE *self, XCONNECTION xconnection);
    void (*NewTransportStream)(TABLE *self, TRANSPORT_REF *transport_reference, XCONNECTION xconnection);
    void (*SubTableComplete)(TABLE *self, SUB_TABLE *sub_table);
    SUB_TABLE * (*GetFirstSubTable)(TABLE *self, XCONNECTION xconnection);
    UBYTE (*GetTableId)(TABLE *self, SUB_TABLE *sub_table);
    USHORT (*GetTimeout)(TABLE *self, SUB_TABLE *sub_table);
    USHORT (*GetPid)(SUB_TABLE *sub_table);
#ifdef NORTH_AMERICAN_CABLE
    SUB_TABLE *(*SearchForSubTable)(TABLE *self, TID_EXTENSIONS *tid_ext, SUB_TABLE *offset, XCONNECTION xconnection);
    void (*SetAcqController)(TABLE *self, ACQUISITION_CONTROLLER *new_acq_ctrl);
    ACQUISITION_CONTROLLER *(*GetAcqController)(TABLE *self);
#endif /* NORTH_AMERICAN_CABLE */
	TABLE *(*MatchTableId)(USHORT table_id);
	void (*PassSDTSections)(TABLE *self, SUB_TABLE *sdta_sub_table);
    void (*NewNit)(TABLE *self);
    void (*NewBat)(TABLE *self);
    void (*EnableSdtOthers)(TABLE *self);
    void (*SetTsRefStatus)(TABLE *self, BOOLEAN new_ts_status);
    BOOLEAN (*GetTsRefStatus)(TABLE *self);
    void (*BumpUp)(TABLE *self);
} TABLE_CLASS_SDT;

/* service description table */

extern TABLE_SDT table_sdt;

/* CQ:868826 */
#ifdef EITSC_FAST_LOAD
extern USHORT g_svc_count;
extern STATUS RemoveFromSvcListHead(const SERVICE_REF * service_ref);
STATUS UpdateSvcListOnSDTComplete( SUB_TABLE *sub_table);
#endif /* EITSC_FAST_LOAD */

#ifdef TRUST_EITSC_FLAG_FROM_SDT
void UpdateSvcListAndEitscFlag(SUB_TABLE *sub_table, TABLE_TYPE table_type);
#endif

#endif

