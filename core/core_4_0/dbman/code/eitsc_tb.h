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
*  Task/Module Name    :  DBManager: Event Information Schedule Table
*  File Name           :  eitsc_tb.h
*  Author              :  J L Cunningham
*  Originated          :  21/02/96
*
*  Description         :  EIT-SC table definition.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.9  $$Author:   vinitak  $$Date:   Feb 26 2007 18:40:24  $
*
******************************************************************************/

#ifndef EIT_SC_TB_INCLUDED
#define EIT_SC_TB_INCLUDED

/* eit schedule sub-table breakdown */
#define NUM_OF_4_DAYS           (2)   /* 8 days coverage */
#define MAX_NUM_OF_4_DAYS       (8)   /* 32 days coverage */
/* table class */


#define EITSC_TABLE_STATE_ACQUISITION   (0x0001)
#define EITSC_TABLE_STATE_MONITORING    (0x0002)
#define EITPF_TABLE_STATE_ACQUISITION   (0x0003)

extern const UBYTE eit_sc_actual_tids[];
extern const UBYTE eit_sc_other_tids[];

typedef struct table_eit_sc
{
    /* methods */
    const struct table_class_eit_sc *const class;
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
    SUB_TABLE *sub_table[MAX_NUM_OF_4_DAYS];  /* used by database */
    /* negative filtering */
    BOOLEAN use_negative_filter;
    EIT_SCHED_DAYS max_4_days;
    USHORT max_number_services;
    USHORT number_of_services;
    ULONG synopsis_cutoff; /* value in seconds from day 0 */
    ULONG shrink_events_cutoff;
    XCONNECTION eitsc_xconn; /*dbm common table xconnection*/
    SUB_TABLE *sub_table_global;  /* used by eitsc db */
    USHORT acquisition_state;
#ifdef EITSC_OPEN_FILTER_MONITORING
    USHORT num_subtables_attempted;  /* ST_COMPLETE or ST_UNAVAILABLE */
    SVC_DB *svc_db;
#endif /* EITSC_OPEN_FILTER_MONITORING */
    UBYTE service_max_segment_number_events;
} TABLE_EIT_SC;

typedef struct table_class_eit_sc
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
    /* eit specific */
    STATUS (*EnableService)(TABLE *self, SERVICE_REF *service_reference);
    STATUS (*DisableService)(TABLE *self, SERVICE_REF *service_reference);
    STATUS (*DisableAllServices)(TABLE *self);
    EIT_SCHED_DAYS (*GetMax4Days)(TABLE *self);
    void (*ReacquireAllEITSC)(TABLE *self);
    void (*BumpUp)(TABLE *self);
} TABLE_CLASS_EIT_SC;

/* event information schedule table */

extern TABLE_EIT_SC table_eit_sc;

/* Public because it is used also in eitsc_db.c */
extern SUB_TABLE * GetEitScSubTable(TABLE *self, TID_EXTENSIONS *tid_extensions, EIT_SCHED_DAYS days);

#ifdef TRUST_EITSC_FLAG_FROM_SDT
/*******************************************************************************
 *
 *  Function Name : UpdateEitSCFlagOnSDTComplete
 *  Description   : Update the Eitsc flag upon the SDT complete.
 *  Parameters    : TRANSPORT_REF *transport_ref, TABLE_TYPE table_type
 *  Changes       : None.
 *  Returns       : none
 *
 ******************************************************************************/
void UpdateEitSCFlagOnSDTComplete(TRANSPORT_REF *trans_ref, TABLE_TYPE table_type);
#endif /* TRUST_EITSC_FLAG_FROM_SDT */


SUB_TABLE* GetFirstEitScSubtable(TABLE *table, UBYTE table_id);

void ForceEITUpdate(void);

#ifdef EITSC_OPEN_FILTER_MONITORING
STATUS EitscEnableOpenFilterMonitoring(TABLE *self);
STATUS EitscDisableOpenFilterMonitoring(TABLE *self);
STATUS EitscScheduleOpenFilterMonitoring(TABLE *self);
STATUS EitscDescheduleOpenFilterMonitoring(TABLE *self, XCONNECTION xconnection);
#endif /* EITSC_OPEN_FILTER_MONITORING */

BOOLEAN EitscIsStateProperToScheduleSubTable(void);

#if defined (EITSC_FAST_LOAD) || defined (EITSC_OPEN_FILTER_MONITORING)
SUB_TABLE *EitscGetOpenFilterSubTable(TABLE *self, UBYTE table_id);
STATUS EitscDescheduleOpenFilterAcquisition(TABLE *self);
STATUS EitscEnableOpenFilterAcquisition(TABLE *self);
STATUS EitscDisableOpenFilterAcquisition(TABLE *self);
STATUS EitscScheduleOpenFilterAcquisition(TABLE *self);

#endif /* #if defined (EITSC_FAST_LOAD) || defined (EITSC_OPEN_FILTER_MONITORING) */

#ifdef ENABLE_EMD_SUPPORT
STATUS DistillSection (DB_ACCESS_CONTROL *access, UBYTE *section, USHORT acquisition_state);
#else /* !ENABLE_EMD_SUPPORT */
STATUS DistillSection (DB_ACCESS_CONTROL *access, UBYTE *section);
#endif /* ENABLE_EMD_SUPPORT */

#endif

