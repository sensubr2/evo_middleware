/*****************************************************************************
*  Copyright (c) 2005  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  SERVICE MODULE SECTION TABLE
*  File Name           :  smt_tb.h
*  Author              :
*  Originated          :  20/09/05
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifdef AZ_MODULE
#ifndef SMT_TB_INCLUDED
#define SMT_TB_INCLUDED

/* table class */

typedef struct service_table
{
    /* methods */
    const struct service_module_table_class *const class;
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
} SERVICE_MODULE_TABLE;

typedef struct service_module_table_class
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
	/* service module specific */
	STATUS (*EnableServiceSubTable)(TABLE *self, USHORT identity);
    STATUS (*DisableServiceSubTable)(TABLE *self, USHORT identity);
} SERVICE_TABLE_CLASS;

/* service module table */

extern SERVICE_MODULE_TABLE service_module_table;

#endif
#endif /* AZ_MODULE */




