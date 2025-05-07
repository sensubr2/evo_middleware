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
extern void MCMClearAllCache(void);
extern void MCMClearAllDsiAndDii(void);
extern void MCMFlushAllCachedDii(ULONG carousel_id);
extern void MCMCancelAllPendingModAcqs(ULONG carousel_id);
extern STATUS MCMAcquireDsi(USHORT es_pid, USHORT dsi_tid_ext, ULONG timeout);
extern STATUS MCMAcquireDii(USHORT es_pid, USHORT dii_tid_ext, ULONG timeout, ULONG carousel_id);
extern STATUS MCMAcquireModule(USHORT es_pid, USHORT mod_id, ULONG timeout, UBYTE version, USHORT dii_tid_ext, ULONG carousel_id, ULONG mod_size);
extern STATUS MCMObjectInModuleClosed(USHORT mod_id, USHORT pid, ULONG carousel_id);
extern STATUS MCMObjectInModuleOpened(USHORT mod_id, USHORT pid, ULONG carousel_id);
extern STATUS MCMUpdateModuleOnClosure(USHORT mod_id, USHORT pid, ULONG carousel_id, UBYTE new_mod_version);

#endif /*DSMMCM_INCLUDED*/







