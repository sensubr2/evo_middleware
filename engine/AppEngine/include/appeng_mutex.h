/******************************************************************************
 *
 *  Copyright (c) 2012  : NDS
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.

******************************************************************************

 *! \file appeng_mutex.h
 *  \brief The AppEngine needs for mutex creation will be handled.
 *
 *  This file is responsible for the mutex required for AppEngine
 *
 *  \author MuraliM
 ******************************************************************************/

#ifndef _APPENG_MUTEX_H_
#define _APPENG_MUTEX_H_

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/
#ifndef ENABLE_REENTRANT
#define STREAM_MODULE_LOCK
#define STREAM_MODULE_UNLOCK
#define RB_MODULE_LOCK
#define RB_MODULE_UNLOCK
#define BOOKING_MODULE_LOCK
#define BOOKING_MODULE_UNLOCK
#define MEDIAPLAYER_MODULE_LOCK
#define MEDIAPLAYER_MODULE_UNLOCK
#define FM_MODULE_LOCK
#define FM_MODULE_UNLOCK
#define DVBEIM_MODULE_LOCK 
#define DVBEIM_MODULE_UNLOCK
#define WIFI_MODULE_LOCK
#define WIFI_MODULE_UNLOCK

#else
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
#define BOOKING_MODULE_LOCK
#define BOOKING_MODULE_UNLOCK
#else
#define BOOKING_MODULE_LOCK     APPENGMUTEX_Lock()
#define BOOKING_MODULE_UNLOCK   APPENGMUTEX_UnLock()
#endif

#define STREAM_MODULE_LOCK          APPENGMUTEX_Lock()
#define STREAM_MODULE_UNLOCK        APPENGMUTEX_UnLock()
#define RB_MODULE_LOCK              APPENGMUTEX_Lock()
#define RB_MODULE_UNLOCK            APPENGMUTEX_UnLock()
#define MEDIAPLAYER_MODULE_LOCK     APPENGMUTEX_Lock()
#define MEDIAPLAYER_MODULE_UNLOCK   APPENGMUTEX_UnLock()
#define FM_MODULE_LOCK      		APPENGMUTEX_Lock()
#define FM_MODULE_UNLOCK    		APPENGMUTEX_UnLock()
#define DVBEIM_MODULE_LOCK      	APPENGMUTEX_Lock()
#define DVBEIM_MODULE_UNLOCK     	APPENGMUTEX_UnLock()
#define WIFI_MODULE_LOCK            APPENGMUTEX_Lock()
#define WIFI_MODULE_UNLOCK          APPENGMUTEX_UnLock()

/******************************************************************************
Function    :   APPENGMUTEX_Initialise

Description :   Create/Initialise a Mutex for synchronizing purpose.

Parameters  :   void

Returns     :   OK on success, Other STATUS value if an error occurred .
******************************************************************************/
STATUS APPENGMUTEX_Initialise(void);

/******************************************************************************
Function    :   APPENGMUTEX_DeInitialise

Description :   delete/DeInitialise a Mutex which is create through APPENGMUTEX_Initialise() api.

Parameters  :   void

Returns     :   OK on success, Other STATUS value if an error occurred .
******************************************************************************/
STATUS APPENGMUTEX_DeInitialise(void);

/******************************************************************************
Function    :   APPENGMUTEX_Lock

Description :   Lock the calling task until resource in use.

Parameters  :   void

Returns     :   OK on success, Other STATUS value if an error occurred .
******************************************************************************/
STATUS APPENGMUTEX_Lock(void);

/******************************************************************************
Function    :   APPENGMUTEX_UnLock

Description :   UnLock the calling task once resource is free.

Parameters  :   void

Returns     :   OK on success, Other STATUS value if an error occurred .
******************************************************************************/
STATUS APPENGMUTEX_UnLock(void);
#endif /* ENABLE_REENTRANT */

#endif /* _APPENG_MUTEX_H_ */

