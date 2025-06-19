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

 *! \file appmgr_mutex.h
 *  \brief This file is responsible for the semaphores required for AppManager.
 *
 *  This file is responsible for the semaphores required for AppManager
 *
 *  \author MazahirA
 ******************************************************************************/


#ifndef _APPMGR_MUTEX_H_
#define _APPMGR_MUTEX_H_

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

/** Macro used for locking/unlocking APPMGR mutex **/
#ifdef FEATURE_MULTI_PROC_SYSTEM
#define LOCK_APPMGR_MUTEX		APPMGRMUTEX_Lock()
#define UNLOCK_APPMGR_MUTEX		APPMGRMUTEX_UnLock()
#else
#define LOCK_APPMGR_MUTEX
#define UNLOCK_APPMGR_MUTEX
#endif


#ifdef FEATURE_MULTI_PROC_SYSTEM
void APPMGRMUTEX_Initalise(void);

STATUS APPMGRMUTEX_Lock(void);

STATUS APPMGRMUTEX_UnLock(void);
#endif

#endif /* _APPMGR_MUTEX_H_ */

