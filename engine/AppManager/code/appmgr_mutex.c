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

 /* System common headers */
#include "type.h"
#include "ucos.h"
#include "apitype.h"

#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* XTV specific headers */
#include "xtv1_037.h"

#include "appmgr_mutex.h"

/* Timeout ticks value for mutex*/
#define MUTEX_LOCK_TIMEOUT   (0)

typedef struct appmgr_semaphore
{
    OS_EVENT *semaphore;
    UBYTE locked;            /* to know if semaphore is already locked */
    UBYTE task_id;            /* to allow the same task calling lock several times */
}APPMGR_SEMAPHORE;

#ifdef USE_OSAL_INTERFACE_API
static OSAL_MUTEX gs_pst_ppm_mutex = 0;
#else
/* semaphore structure */
static APPMGR_SEMAPHORE f_appmgr_mutex = {NULL,0,0};
#endif

#ifndef USE_OSAL_INTERFACE_API
static STATUS CreateSemaphore(void);
#endif

/* Module init: called on bootup */
void APPMGRMUTEX_Initalise(void)
{
#ifdef USE_OSAL_INTERFACE_API
    OSAL_CreateMutex(&gs_pst_ppm_mutex,NULL);
#else
    CreateSemaphore();
#endif
}

/* This function supports a Mutext lock recursively using
a semaphore of count 1 */
STATUS APPMGRMUTEX_Lock(void)
{
#ifdef USE_OSAL_INTERFACE_API
    STATUS status = NOT_OK;
    OSAL_STATUS osal_status = OSAL_STATUS_ERROR;
    osal_status = OSAL_LOCK_MUTEX(gs_pst_ppm_mutex);
    if (osal_status == OSAL_STATUS_OK)
    {
        status = OK;
    }
    return status;
#else
    UBYTE task_id;
    UBYTE err;

    task_id = OSGetTaskID();

    if(f_appmgr_mutex.locked)
    {
        if(task_id == f_appmgr_mutex.task_id)
        {
            f_appmgr_mutex.locked++;
            return(OK);    /* semaphore already locked by this task */
        }
    }

    /* semaphore locked by other task, we have to wait */
    OSSemPend(f_appmgr_mutex.semaphore, MUTEX_LOCK_TIMEOUT, &err);
    f_appmgr_mutex.locked++;
    f_appmgr_mutex.task_id = task_id;

    return OK;
#endif
}

STATUS APPMGRMUTEX_UnLock(void)
{
#ifdef USE_OSAL_INTERFACE_API
    STATUS status = NOT_OK;
    OSAL_STATUS osal_status = OSAL_STATUS_ERROR;
    osal_status = OSAL_UNLOCK_MUTEX(gs_pst_ppm_mutex);
    if (osal_status == OSAL_STATUS_OK)
    {
        status = OK;
    }
    return status;
#else
    UBYTE task_id;

    task_id = OSGetTaskID();

    if(f_appmgr_mutex.locked)
    {
        if(f_appmgr_mutex.task_id == task_id)
        {
            f_appmgr_mutex.locked--;
            if(f_appmgr_mutex.locked == 0)
            {
                f_appmgr_mutex.task_id = 0;				/* used as an invalid task_id */
                OSSemPost (f_appmgr_mutex.semaphore);
            }
        }
    }

    return(OK);
#endif
}

#ifndef USE_OSAL_INTERFACE_API
static STATUS CreateSemaphore(void)
{
    STATUS ret_status = OK;

    f_appmgr_mutex.semaphore = OSSemCreate(1);

    if (f_appmgr_mutex.semaphore == NULL)
    {
        ret_status = NOT_OK;
    }

    return ret_status;
 }
#endif
