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
*  Task/Module Name    :  DBManager: PMT
*  File Name           :  pmt_tb.h
*  Author              :  J L Cunningham
*  Originated          :  29/01/96
*
*  Description         :  PMT definitions.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.8  $$Author:   ramaraom  $$Date:   Nov 13 2006 17:13:14  $
*
******************************************************************************/

#ifndef PMT_TB_INCLUDED
#define PMT_TB_INCLUDED

#ifndef ENABLE_DATA_SERVICE
#define MAX_PMT_SUBTABLE_PER_XCONN  1
#else
#define MAX_PMT_SUBTABLE_PER_XCONN  2
#endif /* ENABLE_DATA_SERVICE */

/* table class */

typedef struct table_pmt
{
    /* methods */
    const struct table_class_pmt *const class;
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
    SUB_TABLE *scheduled_sub_table[MAX_OPEN_XCONNECTIONS][MAX_PMT_SUBTABLE_PER_XCONN]; /* used for allocation */
    BOOLEAN pat_acquired[MAX_OPEN_XCONNECTIONS];
    XCONNECTION xconnection[MAX_OPEN_XCONNECTIONS];
} TABLE_PMT;

typedef struct table_class_pmt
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
    void (*NewPat)(TABLE *self, XCONNECTION xconnection, BOOLEAN *pmt_pid_found);
    STATUS (*EnableService)(TABLE *self, USHORT service_id, SUB_TABLE_HANDLE *sub_table_handle, XCONNECTION xconnection);
    STATUS (*DisableService)(TABLE *self, SUB_TABLE_HANDLE *sub_table_handle);
    USHORT (*FindSlot)(TABLE *pmt, XCONNECTION xconnection);
    void (*PatInvalid)(TABLE *self, XCONNECTION xconnection);
} TABLE_CLASS_PMT;

#ifdef ENABLE_PMT_CACHING_SUPPORT
typedef struct
{
    SECTION *pmtsection;
    ULONG hash_key;
} PMT_CACHE_DATA;

/* BEGIN_IRIS_LIVE_PMT_CACHE */
/* PURPOSE: IRIS specific fixes to ENABLE_PMT_CACHING_SUPPORT feature */
typedef struct
{
    UBYTE    pmt_version;
    BOOLEAN  isNotified;
} CACHED_PMT_INFO;
/* END_IRIS_LIVE_PMT_CACHE */

#endif /* ENABLE_PMT_CACHING_SUPPORT */

/* program map table */

extern TABLE_PMT table_pmt;

#ifdef ENABLE_PMT_CACHING_SUPPORT
STATUS CheckPMTSectionAvailableInCache(PMT_CACHE_DATA* array, ULONG hash_key, USHORT *cache_index);
STATUS AllocateSlotToCachePMT(PMT_CACHE_DATA *array, ULONG hash_key, USHORT *cache_index);

/* BEGIN_IRIS_LIVE_PMT_CACHE */
/* PURPOSE: IRIS specific fixes to ENABLE_PMT_CACHING_SUPPORT feature */
void   ProcessSignalLockStatus(void *payload);
/* END_IRIS_LIVE_PMT_CACHE */

#endif /* ENABLE_PMT_CACHING_SUPPORT */

void SetPMTSIAvailableCallback(NotifySIAvailableCallback notifyNewPMTAvailableCallback);

#endif

