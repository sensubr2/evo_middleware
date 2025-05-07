/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DB Manager: BA Table acquisition control.
*  File Name           :  bat_tb.h
*  Author              :  J L Cunningham
*  Originated          :  19/02/96
*
*  Description         :  Header file with the definition of BAT table
*                         structure and methods.
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   ramaraom  $$Date:   Nov 13 2006 17:13:18  $
*
******************************************************************************/

#ifndef BAT_TB_INCLUDED
#define BAT_TB_INCLUDED



#ifdef ENABLE_BAT_OPEN_FILTER_COLLECTION
/* bat collection state */
typedef enum table_collection_state_
{
    SUBTABLE_IN_ACQUISITION,
    SUBTABLE_IN_MONITORING
} TABLE_COLLECTION_STATE;
#endif


/* table class */
typedef struct bat_table
{
    /* methods */
    const struct bat_table_class *const class;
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
#ifdef TATASKY_DISASTER_RECOVERY_HANDLING
    BOOLEAN do_bat_monitoring;
    BOOLEAN bat_notified;
#endif
#ifdef ENABLE_NIT_BAT_CACHING
    UBYTE   ffs_cache_bat_version;
    USHORT  ffs_cache_bouquet_id;
#endif
#ifdef ENABLE_BAT_OPEN_FILTER_COLLECTION
    UBYTE no_of_subtables_requested;
    UBYTE no_of_bat_acquired;
    TABLE_COLLECTION_STATE state;
#endif
} TABLE_BAT;

typedef struct bat_table_class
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
    STATUS (*EnableService)(TABLE *self, USHORT bouquet_id, FRONTEND_TYPE source);
    STATUS (*DisableService)(TABLE *self, USHORT bouquet_id);
#ifdef TATASKY_DISASTER_RECOVERY_HANDLING
    void (*StopBATMonitoring)(TABLE *self);
#endif
    void (*BumpUp)(TABLE *self);
} BAT_TABLE_CLASS;

/* bouquet association table */

extern TABLE_BAT table_bat;

/* Function Prototypes */

/*******************************************************************************
 *
 *  Function Name : SetBouquetInfo
 *  Description   : Sets bouquet information in bouquet information table
 *                  for the requested bouquet id
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : status OK: success
 *                         Error: Unsuccess
 *
 ******************************************************************************/
STATUS SetBouquetInfo(const ADDITIONAL_BOUQUET_INFO* bouquet_info);
STATUS ResetBouquetInfo(const ADDITIONAL_BOUQUET_INFO* bouquet_info);
STATUS CheckModeByFEType(FRONTEND_TYPE frontend);


/*******************************************************************************
 *
 *  Function Name : InitBouquetInfo
 *  Description   : Init function to be called during box boot up
 *                  which initializes bouquet information table
 *
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void InitBouquetInfo(void);


#endif


