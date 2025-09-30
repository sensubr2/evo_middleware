/*****************************************************************************
*  Copyright (c) 2013  : Cisco
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems Inc. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <stdbool.h>

/* General includes */ 
#include "systemstring.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "systemutil_common.h"
#include "systemconfig.h"
#include "semaphore.h"

#include "hsa_api.h"
#include "hsa_int.h"
#include "hsa_os_util.h"
#include "hsa_mem_util.h"

/*******************************************************************************
 *
 *  Function Name : HSA_OS_UTIL_CreateMutex
 *  Description   : initializes a mutex with given mutex handle .
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_OS_UTIL_CreateMutex(HSA_MUTEX *p_mutex)
{
    HSA_INT_STATUS status = HSA_INT_STATUS_ERROR;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_THR_Mutex_t *p_sysutil_mutex = NULL;
    HSA_DECLARE_FUNCTION(("HSA_OS_UTIL_CreateMutex"));
    p_sysutil_mutex = HSA_MEM_UTIL_Malloc(sizeof(SYSTEMUTIL_THR_Mutex_t));
    if (p_sysutil_mutex != NULL)
    {
        sys_status = SYSTEMUTIL_THR_MutexInit((SYSTEMUTIL_THR_Mutex_t*)p_sysutil_mutex,NULL, NULL);
        if (sys_status == SYSTEMUTIL_STATUS_OK)
        {
            status = HSA_INT_STATUS_OK;
            (*p_mutex) = (HSA_MUTEX)p_sysutil_mutex;
        }
        else
        {
            status = HSA_INT_STATUS_ERROR;
            HSA_ERROR(("SYSTEMUTIL_THR_MutexInit failed with status: %u", sys_status));
        }
    status = (sys_status == SYSTEMUTIL_STATUS_OK) ? HSA_INT_STATUS_OK : HSA_INT_STATUS_ERROR;
    }
    else
    {
        status = HSA_INT_STATUS_OUT_OF_MEMORY;
        HSA_ERROR(("HSA_MEM_UTIL_Malloc failed for SYSTEMUTIL_THR_Mutex_t"));
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : HSA_OS_UTIL_DestroyMutex
 *  Description   : destroys a mutex .
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_OS_UTIL_DestroyMutex(HSA_MUTEX mutex)
{
    HSA_INT_STATUS status = HSA_INT_STATUS_ERROR;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;

    sys_status = SYSTEMUTIL_THR_MutexDestroy((SYSTEMUTIL_THR_Mutex_t*)mutex);

	HSA_MEM_UTIL_Free((void *)mutex);

    status = (sys_status == SYSTEMUTIL_STATUS_OK) ? HSA_INT_STATUS_OK : HSA_INT_STATUS_ERROR;

    return status;
}


/*******************************************************************************
 *
 *  Function Name : HSA_OS_UTIL_MutexLock
 *  Description   : calling thread  locks the mutex  .
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/ 
HSA_INT_STATUS HSA_OS_UTIL_MutexLock(HSA_MUTEX mutex)
{
    HSA_INT_STATUS status = HSA_INT_STATUS_ERROR;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;

    HSA_DECLARE_FUNCTION(("HSA_OS_UTIL_MutexLock"));
    HSA_ENTRY();

    sys_status = SYSTEMUTIL_THR_MutexLock((SYSTEMUTIL_THR_Mutex_t*)mutex);
    
    if(SYSTEMUTIL_STATUS_OK == sys_status)
    {
        status = HSA_INT_STATUS_OK;
    }
    else
    {
        HSA_ERROR(("SYSTEMUTIL_THR_MutexLock failed"));
    }

    HSA_EXIT(status);
    return status;
}


/*******************************************************************************
 *
 *  Function Name : HSA_OS_UTIL_MutexUnlock
 *  Description   : calling thread  unlocks the mutex  .
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/ 
HSA_INT_STATUS HSA_OS_UTIL_MutexUnlock(HSA_MUTEX mutex)
{
    HSA_INT_STATUS status = HSA_INT_STATUS_ERROR;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;

    HSA_DECLARE_FUNCTION(("HSA_OS_UTIL_MutexUnlock"));
    HSA_ENTRY();

    sys_status = SYSTEMUTIL_THR_MutexUnlock((SYSTEMUTIL_THR_Mutex_t*)mutex);
    
    if(SYSTEMUTIL_STATUS_OK == sys_status)
    {
       status = HSA_INT_STATUS_OK;
    }
    else
    {
        HSA_ERROR(("SYSTEMUTIL_THR_MutexUnlock failed"));
    }
    
    HSA_EXIT(status);
    return status;
}

