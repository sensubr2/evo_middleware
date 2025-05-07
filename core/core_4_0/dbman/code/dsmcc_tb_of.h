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
*  Task/Module Name    :  DBManager: DSM-CC Table
*  File Name           :  dsmcc_tb.h
*  Author              :  Chris Power
*  Originated          :  27/06/01
*
*  Description         :  DSMCC table definition.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   blands  $$Date:   Sep 08 2004 12:16:36  $
*
******************************************************************************/

#ifndef	DSMCC_TB_INCLUDED
#define	DSMCC_TB_INCLUDED

#define DSMCC_CONTROL_MSG_ACQUISITION   (0x0001)
#define DSMCC_DATA_MSG_ACQUISITION      (0x0002)
#define DSMCC_MOD_TOTAL_BLOCK_CNT       ((USHORT)(2))/*It indicates the total section count*/
#define DSMCC_MOD_ARRIVED_BLOCK_CNT     ((USHORT)(2))/*It indicates the arrived section count*/

#define MAX_SECTION_COUNT               (256)

typedef struct dsmcc_extensions
{
  USHORT pid;
  UBYTE table_id;
  USHORT table_id_extension_1;
  USHORT table_id_extension_2;
  USHORT table_id_extension_3;
  TABLE_ID_COMBINATIONS	sub_table_id_mask;
} DSMCC_EXTENSIONS;

/* table class */
typedef struct table_dsmcc
{
    /* methods */
    const struct table_class_dsmcc * const class;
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
    SUB_TABLE *sub_table_global;  /* used for DSMCC open filter */    
} TABLE_DSMCC;

typedef struct table_class_dsmcc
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
    TABLE *(*MatchTableId)(USHORT table_id);
#endif /* NORTH_AMERICAN_CABLE */
    STATUS (*EnableService)(TABLE *self, USHORT es_pid, UBYTE dsmcc_msg_type, USHORT identity, USHORT timeout, BOOLEAN update, ULONG mod_size, USHORT block_size, UBYTE dsmcc_req_type);
    STATUS (*DisableService)(TABLE *self, USHORT es_pid, UBYTE dsmcc_msg_type, USHORT identity, UBYTE dsmcc_req_type);
} TABLE_CLASS_DSMCC;


/* Dsmcc table */

extern TABLE_DSMCC table_dsmcc;

SUB_TABLE * GetDsmccSubTable(TABLE *self, TID_EXTENSIONS *tid_extensions, USHORT es_pid, UBYTE dsmcc_msg_type);

#endif

