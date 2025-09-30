/*****************************************************************************
*  Copyright (c) 2014  : Cisco
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems Inc. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*
******************************************************************************
*
*  Task/Module Name    : http server agent
*  File Name		   : hsa_os_util.h
*  Description		   : Generic Platform interfaces
*
******************************************************************************/

#ifndef _INCLUDE_HSA_OS_UTIL_H_
#define _INCLUDE_HSA_OS_UTIL_H_

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

#define HSA_INVALID_MUTEX          (0)
typedef uint32_t HSA_MUTEX;

/*******************************************************************************
 *
 *  Function Name : HSA_OS_UTIL_CreateMutex
 *  Description   : initializes a mutex with given mutex handle .
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_OS_UTIL_CreateMutex(HSA_MUTEX *p_mutex);


/*******************************************************************************
 *
 *  Function Name : HSA_OS_UTIL_DestroyMutex
 *  Description   : destroys a mutex .
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_OS_UTIL_DestroyMutex(HSA_MUTEX mutex);


/*******************************************************************************
 *
 *  Function Name : HSA_OS_UTIL_MutexLock
 *  Description   : calling thread  locks the mutex  .
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/ 
HSA_INT_STATUS HSA_OS_UTIL_MutexLock(HSA_MUTEX mutex);


/*******************************************************************************
 *
 *  Function Name : HSA_OS_UTIL_MutexUnlock
 *  Description   : calling thread  unlocks the mutex  .
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_OS_UTIL_MutexUnlock(HSA_MUTEX mutex);

#ifdef __cplusplus
}
#endif

#endif /* _HSA_OS_UTIL_H_ */

