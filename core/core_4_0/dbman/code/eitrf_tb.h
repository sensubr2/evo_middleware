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
*  Task/Module Name    :  DBManager: Event Information Reference Table
*  File Name           :  eitrf_tb.h
*  Author              :  Ian Parsons
*  Originated          :  31 Oct 96
*
*  Description         :  EIT-REF table description.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.8  $$Author:   ramaraom  $$Date:   Nov 13 2006 17:13:16  $
*
******************************************************************************/

#ifndef EIT_REF_TB_INCLUDED
#define EIT_REF_TB_INCLUDED

/* table class */

typedef struct table_eit_ref
{
    /* methods */
    const struct table_class_eit_ref *const class;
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
    BOOLEAN prev_ts_ref_valid;
} TABLE_EIT_REF;

typedef struct table_class_eit_ref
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
    void (*SetPrevTsValidRef)(TABLE *self, BOOLEAN valid);
    BOOLEAN (*GetPrevTsValidRef)(TABLE *self);
} TABLE_CLASS_EIT_REF;

/* event information present/following table */

extern TABLE_EIT_REF table_eit_ref;

#endif

