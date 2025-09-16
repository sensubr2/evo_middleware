/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
#ifndef MSM_CONTROL_COMMON_INT_H_
#define MSM_CONTROL_COMMON_INT_H_

#include "msm.h"

/******************************************************************************
 *
 * MSMCOMMON_UTL_acquireSemaphore -- Acquires the semaphore that is correlated with the given
 *					   source
 *
 * INPUTS
 *		sem			pointer to the semaphore
 *
 * OUTPUTS
 *		returns		MSM_STATUS_OK if the semaphore was aqcuired,
 *					MSM_STATUS_NOT_OK otherwise.
 *
 ******************************************************************************/
#define MSM_SEM_DBG	
#ifdef MSM_SEM_DBG
#define MSMCOMMON_UTL_acquireSemaphore(sem) MSMCOMMON_UTL_acquireSemaphore_t((sem),__FILE__, __LINE__)
SYSTEM_STATUS MSMCOMMON_UTL_acquireSemaphore_t(void* sem, char *file, int line);
	
#else
SYSTEM_STATUS MSMCOMMON_UTL_acquireSemaphore(void* sem);
#endif /* MSM_SEM_DBG */

/******************************************************************************
 *
 * MSMCOMMON_UTL_releaseSemaphore -- Releases the semaphore that is correlated with the given
 *					   source
 *
 * INPUTS
 *		sem			pointer to the semaphore
 *
 * OUTPUTS
 *		returns		MSM_STATUS_OK if the semaphore was released,
 *					MSM_STATUS_NOT_OK otherwise.
 *
 ******************************************************************************/
#ifdef MSM_SEM_DBG
#define MSMCOMMON_UTL_releaseSemaphore(sem) MSMCOMMON_UTL_releaseSemaphore_t((sem),__FILE__, __LINE__)
SYSTEM_STATUS MSMCOMMON_UTL_releaseSemaphore_t(void* sem,char *file, int line);
#else
SYSTEM_STATUS MSMCOMMON_UTL_releaseSemaphore(void* sem);
#endif /* MSM_SEM_DBG */


#endif /* MSM_CONTROL_COMMON_INT_H_ */


