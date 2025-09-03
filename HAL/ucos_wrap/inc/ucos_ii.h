/*****************************************************************************
 *  Copyright (c) 2009  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name               :  MOR
 *  Task/Module Name           :  UCOS_WRAPPER
 *  File Name                  :  ucos_ii.h
 *  Author                     :  Abhriam
 *  Originated                 :  06/Jan/2012
 *
 *  Description      :  UCOS Extensions for Companion Devices project  
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:   Abhiram Narayana  $$Date:   Jan 06 2012 12:50:00  $
 *******************************************************************************/

/*CQ=>ULive01129035 - New header file and prototype changes to support the requirements of Companion devices - v1.51 */
/*CQ=>ULive01110941 - Extension of ucos wrap API's to support the requirements of Companion devices -v1.52*/
/*CQ=>ULive01505486- Removal of unused UCOS_WRAP resources for multi process evo stack CI_0020 */
/*CQ=>ULive01711169-stack size need morethan 64k for webkit thread CI_0020 */
#ifndef _UCOS_EX_INCLUDED_
#define _UCOS_EX_INCLUDED_

#include "type.h"

OS_STATUS OSTaskCreate( void (*task)(void *pd), pthread_t *ThreadId, UBYTE priority, void *arg, ULONG *stack_start, ULONG stack_size);
pthread_t OSThreadSelf(void);
OS_STATUS OSThreadJoin(pthread_t thread, void **value_ptr);
OS_STATUS OSThreadExit( pthread_t thread_id,void*  value_ptr);
OS_STATUS OSMutexInit(pthread_mutex_t * pmutex, const pthread_mutexattr_t *pmutex_attr);
OS_STATUS OSMutexDestroy(pthread_mutex_t * pmutex);
OS_STATUS OSMutexLock(pthread_mutex_t * pmutex);
OS_STATUS OSMutexUnlock(pthread_mutex_t * pmutex);
OS_STATUS OSMutexTryLock(pthread_mutex_t * pmutex); 
OS_STATUS OSCondInit(pthread_cond_t * cond, const pthread_condattr_t * attr);
OS_STATUS OSCondSignal(pthread_cond_t *cond);
OS_STATUS OSCondBroadcast(pthread_cond_t *cond);
OS_STATUS OSCondWait(pthread_cond_t * cond, pthread_mutex_t * mutex);
OS_STATUS OSCondTimedWait(pthread_cond_t * cond, pthread_mutex_t * mutex, const struct timespec *abstime);
OS_STATUS OSCondDestroy(pthread_cond_t *cond);
OS_STATUS OSMutexAttrInit( pthread_mutexattr_t * attr);
OS_STATUS OSMutexAttrDestroy( pthread_mutexattr_t * attr);
OS_STATUS OSMutexAttrSetPShared(pthread_mutexattr_t *attr,int pshared);
OS_STATUS OSMutexAttrGetPShared(pthread_mutexattr_t *attr,int *pshared);
OS_STATUS OSCondAttrInit( pthread_condattr_t * attr);
OS_STATUS OSCondAttrDestroy( pthread_condattr_t * attr);
OS_STATUS OSCondAttrSetPShared(pthread_condattr_t *attr,int pshared);
OS_STATUS OSCondAttrGetPShared(pthread_condattr_t *attr,int *pshared);


#endif /* _UCOS_EX_INCLUDED_ */
