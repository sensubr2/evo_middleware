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
*  File Name           :    dsmmcm.h
*  Author              :    Nick Howroyd
*
*  Description         :    DSMCC Message Cache Manager Header
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   PARSONSI  $$Date:   20 Mar 2002 12:42:02  $
*
******************************************************************************/

#ifndef DSMMCM_INCLUDED
#define DSMMCM_INCLUDED

/******* Defines *********/

/*Timeouts*/
#define DSM_OPEN_FILTER_SI_INFINITE_TIMEOUT        (0)              /*SI Enquiry timeout in ticks*/
#define DSM_SI_TIMEOUT                    (3)              /*SI Enquiry timeout in ticks*/
#define UNSPECIFIED_DVB_TIMEOUT           (0xFFFFFFFFUL)

/*ULive00859674*/
#define TICKS_PER_SEC                     (100)
#ifndef DSMCC_TIMEOUT
#define NDS_DEFAULT_ACQ_TIMEOUT           (600)             /*Msg acq timeout in ticks*/
#else
#define NDS_DEFAULT_ACQ_TIMEOUT           (DSMCC_TIMEOUT * TICKS_PER_SEC)   /*Msg acq timeout in ticks*/
#endif

/*MCM returns*/
#define MSG_ALREADY_IN_QUEUE                    (OK)       /*Return result indicating module in cache*/
#define MSG_ALREADY_IN_CACHE		          (OK)       /*Return result indicating module in cache*/
#define MSG_NOT_CACHED				            (NOT_OK)   /*Return result indicating module not placed in cache*/
#define MSG_LOCK_FAILURE			            (5)        /*Return result indicating module(s) were locked*/
#define ACQUIRING_MSG_NOW			            (6)        /*Return result indicating in process of acquiring from carousel*/

/******* Function Protoypes *********/

/*DsmTask Interface*/
extern void MCMInit(void);

extern STATUS MCMDsiAcquired(DSM_PL_NEW_DSMCC_MSG *payload);

extern STATUS MCMDiiAcquired(DSM_PL_NEW_DSMCC_MSG *payload);

extern STATUS MCMModAcquired(DSM_PL_NEW_DSMCC_MSG *payload);

extern void MCMDsiTimedOut(DSM_PL_DSMCC_TIMEOUT_MSG *payload);

extern void MCMDiiTimedOut(DSM_PL_DSMCC_TIMEOUT_MSG *payload);

extern void MCMModTimedOut(DSM_PL_DSMCC_TIMEOUT_MSG *payload);

/*DsmNav Interface*/
extern void MCMClearAllCache(UBYTE discard_module);

extern void MCMFlushAllCachedDii(ULONG carousel_id);

extern void MCMCancelAllPendingModAcqs(ULONG carousel_id);

extern STATUS MCMAcquireDsi(USHORT es_pid, 
                            USHORT dsi_tid_ext, 
                            ULONG timeout);
                                
extern STATUS MCMAcquireDii(USHORT es_pid, 
                            USHORT dii_tid_ext, 
                            ULONG timeout, 
                            ULONG carousel_id,
                            UBYTE appl_req_module);
                                
extern STATUS MCMAcquireModule(USHORT es_pid, 
                               USHORT mod_id, 
                               ULONG timeout, 
                               UBYTE version, 
                               USHORT dii_tid_ext, 
                               ULONG carousel_id, 
                               ULONG mod_size);
                                     
extern STATUS MCMObjectInModuleClosed(USHORT mod_id, 
                                      USHORT pid, 
                                      ULONG carousel_id);
                                             
extern STATUS MCMObjectInModuleOpened(USHORT mod_id, 
                                      USHORT pid, 
                                      ULONG carousel_id);
                                              
extern STATUS MCMUpdateModuleOnClosure(USHORT mod_id, 
                                       USHORT pid, 
                                       ULONG carousel_id, 
                                       UBYTE new_mod_version);
                                                
extern STATUS MCMAddSubtableForModule(USHORT es_pid, 
                                      USHORT mod_id, 
                                      ULONG timeout, 
                                      UBYTE version, 
                                      USHORT dii_tid_ext, 
                                      ULONG mod_size, 
                                      ULONG carousel_id, 
                                      USHORT block_size);
                                              
extern STATUS MCMFindCachedModuleByCarouselId(USHORT mod_id, 
                                              ULONG carousel_id, 
                                              USHORT *cache_index);
                                                      
extern void MCMSetTimeStampInModCache(USHORT mod_id, ULONG carousel_id);

extern void MCMSetTimeStampInModQueue(USHORT mod_id, ULONG carousel_id);

extern STATUS MCMDiscardOldModuleFromCache(ULONG mod_size, 
                                           ULONG avail_module_size, 
                                           BOOLEAN discard_any_module);
                                                     
extern STATUS MCMOpenFilterModAcquired(USHORT es_pid, USHORT mod_id);

extern void MCMDiscardOpenFilterControlMessage(USHORT dsmcc_pid);

extern void MCMDiscardOpenFilterDataMessage(USHORT dsmcc_pid);

extern void MCMDisableOpenFilterDataMessage(USHORT es_pid);

extern STATUS MCMAllocMemForModCache(ULONG no_of_mcm_cache);

extern STATUS MCMAllocMemForDiiCache(ULONG no_of_dii_cache);

extern STATUS MCMFillModuleInfoInWaitQueue(USHORT es_pid, 
                                           USHORT mod_id, 
                                           ULONG timeout, 
                                           UBYTE version, 
                                           USHORT dii_tid_ext, 
                                           ULONG mod_size, 
                                           ULONG carousel_id, 
                                           USHORT block_size,
                                           UBYTE appl_request_module);

extern STATUS MCMQueueModuleAcqRequest(USHORT mod_id, ULONG carousel_id, ULONG mod_size);

extern STATUS MCMDSMCCAcquireMsg(USHORT es_pid,
                                 UBYTE dsmcc_msg_type,
                                 USHORT identity,
                                 USHORT timeout,
                                 BOOLEAN update,
                                 ULONG mod_size,
                                 USHORT block_size,
                                 DSM_TABLE_REQ_TYPE dsmcc_req_type);

#ifdef CORE_DSMCC_OPEN_FILTER
extern STATUS MCMProcessRequestModule(DSMCC_OBJECT_REF *p_object_ref);

extern STATUS MCMFlushCMIMemory(UBYTE **buffer_tag, UBYTE **buffer);

extern STATUS NAVGetPidFromPmt(USHORT mod_assoc_tag, USHORT *p_mod_pid);

extern STATUS NAVScheduleOpenFilterModAcq(USHORT dii_assoc_tag, 
                                          USHORT dii_tid_ext, 
                                          ULONG dii_timeout, 
                                          USHORT module_id, 
                                          ULONG carousel_id);

extern void MCMObjectTimerExpired(ULONG timer_id);

extern void MCMSRGObjectAcqTimerExpired(ULONG timer_id);

extern ULONG OSTimeGet(void);

extern BOOLEAN MCMCheckOpenFilterToBeDone(void);

extern UBYTE GetDsmccObjectTimerCount(void);

extern void SetDsmccObjectTimerCount(UBYTE dsmcc_object_timer_count);

extern void MCMClearObjectTimer(ULONG *p_timer_id);
#endif /* CORE_DSMCC_OPEN_FILTER */

#endif /*DSMMCM_INCLUDED*/

