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
*  Project Name        :  Core 4.5
*  Task/Module Name    :  DBManager: MHC Table
*  File Name           :  mhc_tb.h
*  Author              :  Ramesh babu P
*  Originated          :  17/16/08
*
*  Description         :  MHC table definition.
*
******************************************************************************/

#ifndef	MHC_TB_INCLUDED
#define	MHC_TB_INCLUDED


typedef struct mhc_extensions
{
  USHORT pid;
  UBYTE table_id;
  USHORT table_id_extension_1;
  USHORT table_id_extension_2;
  USHORT table_id_extension_3;
  TABLE_ID_COMBINATIONS	sub_table_id_mask;
} MHC_EXTENSIONS;

/* table class */
typedef struct table_mhc
{
    /* methods */
    const struct table_class_mhc * const class;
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
    SUB_TABLE *sub_table; /* used by database */
    /* negative filtering */
    BOOLEAN use_negative_filter;
} TABLE_MHC;

typedef struct table_class_mhc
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
    STATUS (*EnableService)(TABLE *self, XCONNECTION xconnection, USHORT es_pid, UBYTE table_id, UBYTE app_id, USHORT module_id, UBYTE version_number,ULONG user_tag,ULONG *request_handle,MHC_SECTION_LISTENER mhc_section_listener, ULONG open_filter_mode);
    STATUS (*DisableService)(TABLE *self, XCONNECTION xconnection, ULONG request_handle);
} TABLE_CLASS_MHC;


/* MHC table */

extern TABLE_MHC table_mhc;

#endif /* MHC_TB_INCLUDED */


