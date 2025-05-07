/*****************************************************************************
*  Copyright (c) 2004  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core
*  Task/Module Name    : Database Manager
*  File Name           : Nit_tb.h
*  Author              : Stephen Bland
*  Creation Date       : 07/05/04
*
*  Description         : Defines the structure of the NIT class table
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.2  $$Author:   ramaraom  $$Date:   Nov 13 2006 17:13:16  $
*
******************************************************************************/

#ifndef NIT_TB_H_INCLUDED
#define NIT_TB_H_INCLUDED

/* table class */
typedef struct table_nit
{
    /* methods */
    const struct table_class_nit *const class;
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
    USHORT actual_network_id;
} TABLE_NIT;


typedef struct table_class_nit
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
    STATUS (*SetNetworkId)(TABLE *self, USHORT network_id);
    STATUS (*IsNetworkIdSet)(TABLE *self);
    void (*BumpUp)(TABLE *self);
} TABLE_CLASS_NIT;


extern TABLE_NIT table_nit;

/*Function Prototype*/
void RemoveNit(USHORT network_id);
SUB_TABLE* BringNITActualSubtableToHead(TABLE* self);

#endif



