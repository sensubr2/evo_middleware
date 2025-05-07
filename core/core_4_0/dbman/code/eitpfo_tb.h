/*****************************************************************************
*  Copyright (c) 2009  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 4.5
*  Task/Module Name    :  DBManager: Event Information Present/Following Others Table
*  File Name           :  eitpfo_tb.h
*  Author              :  Goutham J
*  Originated          :  10/02/2009
*
*  Description         :  EITPF Others table description.
*                      :
*
******************************************************************************/

#ifndef EIT_PFO_TB_INCLUDED
#define EIT_PFO_TB_INCLUDED

#define GLOBAL_EITPF_COMPLETE_MASK (0x01)
#define GLOBAL_EITPFO_COMPLETE_MASK (0x02)
#define MAX_EITPFO_GLOBAL_SUBTABLES (0x02)

#ifdef CORE_CONFIG_EITPFO_IN_ACTUAL_TID
#define MAX_EITPFO_GLOBAL_SUBTABLES (0x01)
#endif
/* table class */
typedef struct table_eit_pfo
{
    /* methods */
    const struct table_class_eit_pfo *const class;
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
    SUB_TABLE *sub_table;/* used by database */
    /* negative filtering */
    BOOLEAN use_negative_filter;
#ifdef EITPFO_OPEN_FILTER_MONITORING
    UBYTE monitor_mask[MAX_EITPFO_GLOBAL_SUBTABLES];/*mask used during open filter monitoring*/
#endif /* EITPFO_OPEN_FILTER_MONITORING */
    XCONNECTION eitpfo_xconn; /*dbm common table xconnection*/
    SVC_DB *svc_db;
} TABLE_EIT_PFO;

typedef struct table_class_eit_pfo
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
    STATUS (*EnableService)(TABLE *self, SERVICE_REF *service_reference);
    STATUS (*DisableService)(TABLE *self, SERVICE_REF *service_reference);
    STATUS (*DisableAllServices)(TABLE *self);
} TABLE_CLASS_EIT_PFO;

typedef enum _EITPF_GLOBAL_SUBTABLE_STATE_
{
    EITPF_GLOBAL_SUBTABLE_STATE_NONE                = 0X00,
    EITPF_GLOBAL_SUBTABLE_STATE_NOT_RUNNING         = 0X01,
    EITPF_GLOBAL_SUBTABLE_STATE_INITIAL_ACQUISITION = 0X02,
    EITPF_GLOBAL_SUBTABLE_STATE_VERSION_MONITORING  = 0X03,
    EITPF_GLOBAL_ST_STATE_INVALID                   = 0XFF
} EITPF_GLOBAL_SUBTABLE_STATE;

/* event information present/following others table */
extern TABLE_EIT_PFO table_eit_pfo;

SUB_TABLE * GetEitPfoSubTable(TABLE *self, UBYTE table_id, TID_EXTENSIONS *tid_extensions);
STATUS DisableEitPfoAcquisition(const SERVICE_REF* eitpfo_service_ref);
STATUS EnableEitPfoAcquisition(const SERVICE_REF* eitpfo_service_ref);
void FreeSectionsEITPFO(SUB_TABLE *self);
STATUS EITPFOEnableOpenFilter(TABLE *self);
EITPF_GLOBAL_SUBTABLE_STATE EITPFOGetGlobalSubtableState(void);
void CopyAndNotifyEitpfSubtable(SUB_TABLE *sub_table_eipf, SUB_TABLE *sub_table_eipfo);
BOOLEAN IsEITPFOOpenFilterMonitoringEnabled(void);
BOOLEAN IsEITPFOConfiguredInActualTID(void);
void InsertSubTableEITPFO(TABLE *self, SUB_TABLE *sub_table);

#endif
