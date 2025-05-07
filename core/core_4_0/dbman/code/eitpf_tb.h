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
*  Task/Module Name    :  DBManager: Event Information Present/Following Table
*  File Name           :  eitpf_tb.h
*  Author              :  J L Cunningham
*  Originated          :  08/02/96
*
*  Description         :  EIT-PF table description.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.10  $$Author:   ramaraom  $$Date:   Nov 13 2006 17:13:16  $
*
******************************************************************************/

#ifndef EIT_PF_TB_INCLUDED
#define EIT_PF_TB_INCLUDED

/* table class */

typedef struct table_eit_pf
{
    /* methods */
    const struct table_class_eit_pf *const class;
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
    BOOLEAN prev_ts_ref_valid[MAX_OPEN_XCONNECTIONS];
    XCONNECTION xconnection[MAX_OPEN_XCONNECTIONS];
} TABLE_EIT_PF;

typedef struct table_class_eit_pf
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
    STATUS (*EnableService)(TABLE *self, SERVICE_REF *service_reference, XCONNECTION xconnection);
    STATUS (*DisableService)(TABLE *self, SERVICE_REF *service_reference, XCONNECTION xconnection);
    STATUS (*DisableAllServices)(TABLE *self, XCONNECTION xconnection);
    void (*SetPrevTsValidRef)(TABLE *self, XCONNECTION xconnection, BOOLEAN valid);
    BOOLEAN (*GetPrevTsValidRef)(TABLE *self, XCONNECTION xconnection);

} TABLE_CLASS_EIT_PF;

/* These functions are public because they are used also in eitrf_tb.c */
UBYTE GetEitTableId(TABLE *self, SUB_TABLE *sub_table);
USHORT GetEitTimeout(TABLE *self, SUB_TABLE *sub_table);

/* Interface to be used when EIT-PF requested by CASM */
STATUS EnableEitPfSubTable(TABLE *self, UBYTE table_id, TID_EXTENSIONS *st_extensions, SUB_TABLE_HANDLE *sub_table_handle, XCONNECTION xconnection);
STATUS DisableEitPf(TABLE *event_information_pf_table, SUB_TABLE_HANDLE *sub_table_handle);
SUB_TABLE *GetEitPfSubTable(TABLE *self, UBYTE table_id, TID_EXTENSIONS *st_extensions, XCONNECTION xconnection);

/* event information present/following table */
extern TABLE_EIT_PF table_eit_pf;

extern void CheckForAndInitPfSubTable(SUB_TABLE *sub_table, UBYTE table_id, USHORT pid);


#endif

