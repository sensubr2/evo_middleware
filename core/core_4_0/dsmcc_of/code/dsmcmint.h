/*****************************************************************************
*  Copyright (c) 1995 - 1999  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core 3
*  Task/Module Name    :    DSMCC
*  File Name           :    DsmCmInt.h
*  Author              :    Nick Howroyd
*
*  Description         :    DSMCC Message Cache Manager Header (internal)
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   PARSONSI  $$Date:   20 Mar 2002 12:39:08  $
*
******************************************************************************/

#ifndef DSMMCMIN_INCLUDED
#define DSMMCMIN_INCLUDED

/******* Defines *********/

#define MCM_MAX_INITIAL_CACHE_MODULES     (75)
#define MCM_MAX_RUNTIME_CACHE_MODULES     (25)

#define MCM_MAX_INITIAL_CACHE_DII         (20)
#define MCM_MAX_RUNTIME_CACHE_DII         (10)

#define MCM_MAX_CACHE_MODULES             (20)
#define MCM_MAX_MOD_ACQ_QUEUE             (20)

#define MCM_CACHE_MEMORY_LIMIT            (70)
#define MCM_CACHE_MEMORY                  (DBM_STORAGE_DSMCC_SECTIONS * 1024)
#define MCM_MAX_CACHE_DII                 (6)
#define MCM_MAX_CACHE_DSI                 (6)
#define DONT_CARE_TABLE_ID                (0xFFFF)
#define MOD_FLUSH_PERIOD                  (10)

/*Arrival states*/
#define MCM_UNUSED_CACHE_ELEMENT          (0x00)     /*State indicating unused cache entry*/
#define MCM_AWAITING_MESSAGE_ARRIVAL      (0x01)     /*State indicating awaiting msg arrival*/
#define MCM_MESSAGE_IN_CACHE              (0x02)     /*State indicating msg in cache*/
#define MCM_AWAITING_DII_ARRIVAL          (0x03)     /*State indicating awaiting DII arrival*/

/*Version/update states*/
#define MCM_MSG_UP_TO_DATE                (0xF0)     /*State indicating msg upto date */
#define MCM_DISCARD_PENDING               (0xF1)     /*State indicating msg out of date and awaiting safe discard*/
#define MCM_UPDATE_PENDING                (0xF2)     /*State indicating msg out of date and awaiting safe update*/

/*Queued module acquisition states*/
#define MCM_QUEUE_ENTRY_USED              (0x01)
#define MCM_QUEUE_ENTRY_UNUSED            (0x00)

/*Message cache priorty defines*/
#define MCM_PRIORITY_NUMBER_WINDOWS       (4)         /*Number of 'time windows' in each modules 'priority number'*/
#define MCM_PRIORITY_NUMBER_BITS          (8)         /*Number of bits in each modules 'priority number'*/
#define MCM_BITS_PER_WINDOW               (2)         /*PRIORITY_NUMBER_BITS/PRIORITY_NUMBER_WINDOWS*/
#define MCM_BITS_TO_PRESENT_WINDOW        (6)         /*MCM_BITS_PER_WINDOW*3*/
#define MCM_PRESENT_WINDOW_MASK           (0xC0)
#define MCM_WINDOW_OVERFLOW_THRESHOLD     (3)

/******* Data structure definitions *********/

typedef struct mod_msg_cache      /*Module cache element struct*/
{
    ULONG size;
    ULONG priority;
    ULONG carousel_id;
    ULONG time_stamp;
    ULONG timer_id;
    ULONG srg_timer_id;
    ULONG timeout;
    USHORT tid_ext;
    USHORT pid;
    USHORT open_count;
    USHORT dii_tid_ext;          /*Table Id of DII decribing this table id extension*/
    USHORT block_size;
    UBYTE version;
    UBYTE arrival_state;
    UBYTE update_state;
}MOD_MESSAGE_CACHE;


typedef struct dii_msg_cache      /*DII cache element struct*/
{  
    ULONG carousel_id;
    ULONG priority;
    ULONG time_stamp;    
    ULONG timer_id;
    USHORT tid_ext;
    USHORT pid;
    UBYTE arrival_state;
}DII_MESSAGE_CACHE;


typedef struct dsi_msg_cache      /*DSI cache element struct*/
{
    ULONG carousel_id;
    USHORT pid;
    USHORT tid_ext;
    UBYTE arrival_state;
}DSI_MESSAGE_CACHE;


typedef struct mod_acq_queue     /*Module acq queue*/
{
    ULONG size;
    ULONG timeout;
    ULONG carousel_id;
    USHORT tid_ext;
    USHORT pid;
    USHORT dii_tid_ext;          /*Table Id of DII decribing this module*/
    USHORT block_size;
    ULONG time_stamp;
    UBYTE version;
    UBYTE state;
    UBYTE wait_for_size;
}MOD_ACQ_QUEUE;


typedef struct mcm_data
{

#ifdef CORE_DSMCC_OPEN_FILTER
    MOD_MESSAGE_CACHE *mod_cache;
    DII_MESSAGE_CACHE *dii_cache;
#else
    MOD_MESSAGE_CACHE mod_cache[MCM_MAX_CACHE_MODULES];
    DII_MESSAGE_CACHE dii_cache[MCM_MAX_CACHE_DII];
#endif /* CORE_DSMCC_OPEN_FILTER */

    DSI_MESSAGE_CACHE dsi_desc[MCM_MAX_CACHE_DSI];
    MOD_ACQ_QUEUE mod_acq_queue[MCM_MAX_MOD_ACQ_QUEUE];
    USHORT head_queued_module_index;
    USHORT mcm_cache_count;
    USHORT dii_cache_count;
}MCM_DATA;


/*MCM Internal Function Prototypes*/
extern MCM_DATA *MCMGetPointerToInternalData(void);

extern STATUS    MCMFindCachedModuleByEsPid(USHORT module_id, 
                                            USHORT pid, 
                                            USHORT *cache_index);
                                                
extern STATUS MCMFindCachedModuleByTimerId(ULONG timer_id, USHORT *cache_index);
                                                
extern STATUS MCMFindCachedModuleBySRGTimerId(ULONG timer_id, USHORT *cache_index);
                                                
extern BOOLEAN   MCMFindModuleCacheVacancy(USHORT *cache_index);

extern STATUS    MCMExtractModule(USHORT es_pid, 
                                  USHORT mod_id, 
                                  ULONG timeout, 
                                  BOOLEAN update, 
                                  ULONG mod_size, 
                                  USHORT block_size, 
                                  USHORT cache_index, 
                                  DSM_TABLE_REQ_TYPE dsmcc_req_type);
                                       
extern STATUS    MCMFindCachedDii(USHORT module_id, 
                                  USHORT pid, 
                                  USHORT *cache_index);
                                        
extern STATUS MCMFindCachedDiiByTimerId(ULONG timer_id, USHORT *cache_index);
                                        
extern BOOLEAN MCMFindDiiCacheVacancy(USHORT *cache_index);

extern STATUS    MCMExtractDii(USHORT es_pid, 
                               USHORT mod_id, 
                               ULONG timeout, 
                               BOOLEAN update, 
                               ULONG carousel_id, 
                               USHORT cache_index, 
                               DSM_TABLE_REQ_TYPE dsmcc_req_type);
                                  
extern void MCMDiscardDii(USHORT dii_cache_index);

extern STATUS MCMDiscardOldModule(USHORT mod_cache_index);

extern STATUS MCMUpdateCachedModules(USHORT dii_cache_index);

extern void MCMCreateNewTimeWindows(void);

extern void MCMIncAccessCount(ULONG *p_priority);

extern STATUS MCMFindLowestPriorityModule(USHORT *cache_index);

extern STATUS MCMFindLowestPriorityDii(USHORT *cache_index);

extern void MCMServiceRequestQueue(void);

extern STATUS    MCMFindCachedDsi(USHORT dsi_tid_ext, 
                                  USHORT pid, 
                                  USHORT *cache_index);
                                        
extern BOOLEAN MCMFindDsiCacheVacancy(USHORT *cache_index);

extern void MCMDiscardDsi(USHORT dsi_cache_index);

extern void MCMDiscardModule(USHORT mod_cache_index);

extern void MCMDiscardAllModule(UBYTE module_removal_from_cache);

extern void MCMDiscardAllModuleTimers(void);

extern void MCMDiscardAllDii(UBYTE dii_removal_from_cache);

extern void MCMDiscardAllDsi(UBYTE dsi_removal_from_cache);

void MCMDiscardAcqQueue(void);

void MCMDiscardInAcqModules(void);

extern STATUS    MCMFindCachedModInQueue(USHORT mod_id, 
                                         ULONG carousel_id, 
                                         USHORT *cached_indx);

extern BOOLEAN MCMFindModuleMemoryFree(ULONG mod_size, ULONG *p_free_module_size);

extern STATUS NAVFindSrgModule(USHORT es_pid, USHORT mod_id);

#ifdef CORE_DSMCC_OPEN_FILTER
extern STATUS    MCMFindModuleAwaitingSizeInCache(ULONG carousel_id, 
                                                  USHORT *mod_id, 
                                                  USHORT *cache_index);

extern STATUS    MCMFindModuleAwaitingSizeInWaitQueue(ULONG carousel_id, 
                                                      USHORT *mod_id, 
                                                      USHORT *cache_index);

extern STATUS MCMProcessOpenFilterModuleAcquired(USHORT es_pid, USHORT mod_id);
#endif /* CORE_DSMCC_OPEN_FILTER */

#endif /*DSMMCMIN_INCLUDED*/



