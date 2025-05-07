/*****************************************************************************
*  Copyright (c) 2019  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DBManager: SKEVTB Event Information Schedule Table
*  File Name           :  skevtb_tb.h
*  Author              :  Surya Bhagavan Surampudi
*  Originated          :  23/12/2019
*
*  Description         :  SKEVTB-SC table definition.
*                      :
******************************************************************************/

#ifndef SKEVT_B_TB_INCLUDED
#define SKEVT_B_TB_INCLUDED

typedef struct table_skevtb_sc
{
    const struct table_class_skevtb_sc *const class;
    TABLE_TYPE type;
    UBYTE locked;
    UBYTE task_id;
    OS_EVENT *semaphore;
    ACQUISITION_CONTROLLER *acquisition_control;
    SUB_TABLE *sub_table;
    XCONNECTION skevtbsc_xconn;
} TABLE_SKEVTB_SC;

typedef struct table_class_skevtb_sc
{
    void (*Initialise)(TABLE *self);
    void (*ScheduleTable)(TABLE *self, XCONNECTION xconnection);
    void (*DescheduleTable)(TABLE *self, XCONNECTION xconnection);
    void (*XconnectionCreated)(TABLE *self, XCONNECTION xconnection);
    void (*XconnectionDestroyed)(TABLE *self, XCONNECTION xconnection);
    void (*NewTransportStream)(TABLE *self, TRANSPORT_REF *transport_reference,
                                                       XCONNECTION xconnection);
    void (*SubTableComplete)(TABLE *self, SUB_TABLE *sub_table);
    SUB_TABLE * (*GetFirstSubTable)(TABLE *self, XCONNECTION xconnection);
    UBYTE (*GetTableId)(TABLE *self, SUB_TABLE *sub_table);
    USHORT (*GetTimeout)(TABLE *self, SUB_TABLE *sub_table);
    USHORT (*GetPid)(SUB_TABLE *sub_table);
    TABLE *(*MatchTableId)(USHORT table_id);
    STATUS (*EnableService)(TABLE *self);
    STATUS (*DisableService)(TABLE *self);
    void (*BumpUp)(TABLE *self);
}TABLE_CLASS_SKEVTB_SC;

extern TABLE_SKEVTB_SC table_skevtb_sc;

#endif /*SKEVT_B_TB_INCLUDED*/

