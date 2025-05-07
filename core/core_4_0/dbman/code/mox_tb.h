/*****************************************************************************
*  Copyright (c) 2008  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 4.0
*  Task/Module Name    :  DBManager: Multioffer extended info table
*  File Name           :  mox_tb.h
*  Author              :  Saravanan V
*  Originated          :  19/02/08
*
*  Description         :  MOX (Multioffer extended info) table definition.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef MOX_TB_INCLUDED
#define MOX_TB_INCLUDED

/* table class */
typedef struct table_mox
{
    /* methods */
    const struct table_class_mox *const class;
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
    SUB_TABLE *sub_table;           /* used by database */
    /* negative filtering */
    BOOLEAN use_negative_filter;
} TABLE_MOX;

typedef struct table_class_mox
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
    TABLE *(*MatchTableId)(USHORT table_id);
    /* mox specific */
    STATUS (*EnableMOXAcquisition)(TABLE *self, USHORT offer_id);
    STATUS (*DisableMOXAcquisition)(TABLE *self, USHORT offer_id);
} TABLE_CLASS_MOX;

extern TABLE_MOX table_mox;

#endif /* MOX_TB_INCLUDED */




