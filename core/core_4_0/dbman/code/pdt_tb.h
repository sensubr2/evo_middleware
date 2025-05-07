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
*  Task/Module Name    :  DBManager: Private Data Table
*  File Name           :  pdt_tb.h
*  Author              :  J L Cunningham
*  Originated          :  29/02/96
*
*  Description         :  Definition of PDT.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.7  $$Author:   ramaraom  $$Date:   Nov 13 2006 17:13:14  $
*
******************************************************************************/

#ifndef PDT_TB_INCLUDED
#define PDT_TB_INCLUDED

#include "ca_core.h"

/* table class */

typedef struct table_pdt
{
    /* methods */
    const struct table_class_pdt *const class;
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
    /* private */
    UBYTE table_id;
} TABLE_PDT;

typedef struct table_class_pdt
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
	STATUS (*EnableSubTable)(TABLE *self, USHORT section_PID, const SUB_TABLE_ID *sub_table_id, SUB_TABLE_HANDLE *sub_table_handle, XCONNECTION xconnection, BOOLEAN ComnXConBased);
	STATUS (*DisableSubTable)(TABLE *self, SUB_TABLE_HANDLE *sub_table_handle);
} TABLE_CLASS_PDT;

/* private data table */

extern TABLE_PDT table_pdt;

extern void CheckForAndInitPdtSubTable(SUB_TABLE *sub_table, UBYTE table_id, USHORT pid);
STATUS FreePDTSubtableSections(SUB_TABLE_HANDLE *sub_handle);

#endif  /*PDT_TB_INCLUDED*/

