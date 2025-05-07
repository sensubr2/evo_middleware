/* ***************************************************************************
*  Copyright (c) 2013  : Cisco Video Technology India Private Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technology India Private Limited
* without whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Graphics
*  Task/Module Name    : Worker Thread Library API Header
*  File Name           : worker_thread_platform_ucos_plugin.c
*  Author              : Vasul Vatsyayan Priyadarshi
*  Originated          : Vasul Vatsyayan Priyadarshi
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   vvatsyay  $$Date:   Oct 09 2013 16:35:24  $
*
******************************************************************************/
#include "ucos.h"
#include <pthread.h>
#include "davinciapi.h"
#include "davinciheap.h"
#include "worker_thread_api.h"
#include "worker_thread.h"

static OS_EVENT *jobSemaphore = NULL;

int16_t WorkerThread_JobsLockInit(void)
{
    int16_t err = ERR_DAVINCI_OK;
    jobSemaphore =  OSSemCreate(1);
    if(jobSemaphore == NULL)
    {
        DBG((CVR_FTL, MOD_TRD,"FATAL : Semaphore creation FAILED"));
        err = ERR_DAVINCI_FAILED;
    }
    return err;
}

int16_t WorkerThread_JobsLock(void)
{
    UBYTE err = 0;
    OSSemPend(jobSemaphore, 0, &err); 
    return (int)err;
}

int16_t WorkerThread_JobsUnlock(void)
{
    OS_STATUS status = 0;
    status = OSSemPost(jobSemaphore);
    return (int16_t)status;
}

void *WorkerThread_JobMalloc(size_t size)
{
    return (daVinciHEAP_allocate(size, DAVINCI_HEAP_WORKER_THREAD));
}

void WorkerThread_JobFree(void *mem)
{
    daVinciHEAP_free(mem);
}
