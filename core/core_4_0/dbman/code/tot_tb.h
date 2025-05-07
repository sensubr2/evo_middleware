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
*  Task/Module Name    :  DB Manager: Time Offset Table
*  File Name           :  tot_tb.h
*  Author              :  Ian Parsons
*  Originated          :  13/11/96 20:27
*
*  Description         :  Time Offset Table definition
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   ramaraom  $$Date:   Nov 13 2006 17:13:12  $
*
******************************************************************************/

#ifndef TOT_TB_INCLUDED
#define TOT_TB_INCLUDED

/* table class */

typedef struct table_tot
{
    /* methods */
    const struct table_class_tot *const class;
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
    /* for extratcting correct data added for speed & performance */
    COUNTRY_CODE country;
    UBYTE region;
} TABLE_TOT;

typedef struct table_class_tot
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
    void (*EnableTimeOffsetTable)(TABLE *self, COUNTRY_CODE country, UBYTE region);
    void (*BumpUp)(TABLE *self);

} TABLE_CLASS_TOT;

/* Time Offset table */

extern TABLE_TOT table_tot;

#endif


