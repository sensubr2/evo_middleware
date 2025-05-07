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
*  Task/Module Name    :  DBManager: AIT
*  File Name           :  ait_tb.h
*  Author              :  Tuttu Sunny
*  Originated          :  02/03/11
*
*  Description         :  AIT definitions.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   0.1  $$Author:   tuttus  $$Date:   Mar 02 2011 17:13:14  $
*
******************************************************************************/
#ifndef AIT_TB_INCLUDED
#define AIT_TB_INCLUDED

/* table class */

typedef struct table_ait
{
    /* methods */
    const struct table_class_ait *const class;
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
    BOOLEAN pmt_acquired;
    USHORT  service_id;
    XCONNECTION xconnection;
} TABLE_AIT;

typedef struct table_class_ait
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
    void (*NewPmt)(TABLE *self, USHORT service_id, BOOLEAN pmt_pid_found, XCONNECTION xconnection);
    STATUS (*EnableService)(TABLE *self, AIT_APPLICATION_TYPE application_type, XCONNECTION xconnection);
    STATUS (*DisableService)(TABLE *self, AIT_APPLICATION_TYPE application_type, XCONNECTION xconnection);
    XCONNECTION (*GetXconnection)(TABLE *self);
    void (*SetXconnection)(TABLE *self, XCONNECTION xconnection);
    USHORT (*GetServiceId)(TABLE *self, XCONNECTION xconnection);
    STATUS (*SetServiceId)(TABLE *self, USHORT service_id, XCONNECTION xconnection);
} TABLE_CLASS_AIT;

/* application information table */

extern TABLE_AIT table_ait;

#endif

