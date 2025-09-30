/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Webkit Browser
*  Task/Module Name    :  Webkit Browser Initialization
*  File Name           :  wkmutex.c
*  Author              :
*
*  Description         :
*
******************************************************************************/
#include <stdio.h>
#include <pthread.h>
#include <errno.h>
#include "type.h"
#include "hditype.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"
#include "apitype.h"
#include "wkmutex.h"
#include "wkdebug.h"

#define WK_DBG(x) WK_MUTEX_DBG(x)


static MutexData s_globalMutex;

static int mutexInit(MutexData* mutex);
static int mutexDeinit(MutexData* mutex);
static MutexData* getModuleMutex(ModuleId moduleId);

void WKMUTEX_MutexInit(void)
{
    WK_ENTRY_DBG();

    mutexInit(&s_globalMutex);

    WK_EXIT_DBG();
}

void WKMUTEX_MutexDeinit(void)
{
    WK_ENTRY_DBG();

    mutexDeinit(&s_globalMutex);

    WK_EXIT_DBG();
}


int WKMUTEX_MutexLock(ModuleId moduleId)
{
    int result = ERROR;
    MutexData* mutex = getModuleMutex(moduleId);

    WK_ENTRY_DBG();

    result = pthread_mutex_lock(&mutex->mutex);
    if (OK != result)
    {
        WK_ERROR_DBG(("Failed to Lock on Mutex[result:%d errno:%d - %s]",
            result, errno, strerror(errno)));
    }

    WK_EXIT_DBG();
    return result;
}

int WKMUTEX_MutexUnlock(ModuleId moduleId)
{
    int result = ERROR;
    MutexData* mutex = getModuleMutex(moduleId);

    WK_ENTRY_DBG();

    result = pthread_mutex_unlock(&mutex->mutex);
    if (OK != result)
    {
        WK_ERROR_DBG(("Failed to Unlock on Mutex[result:%d errno:%d - %s]",
            result, errno, strerror(errno)));
    }

    WK_EXIT_DBG();
    return result;
}


static int mutexInit(MutexData* mutex)
{
    int result = ERROR;

    result = pthread_mutexattr_init(&mutex->attr);
    if (OK == result)
    {
        result = pthread_mutexattr_settype(&mutex->attr, PTHREAD_MUTEX_RECURSIVE);
        if (OK == result)
        {
            result = pthread_mutex_init(&mutex->mutex, &mutex->attr);
            if (OK != result)
            {
                WK_ERROR_DBG(("Failed to init on Mutex[result:%d errno:%d - %s]",
                    result, errno, strerror(errno)));
            }
        }
        else
        {
            WK_ERROR_DBG(("Failed to settype on Mutexattr[result:%d errno:%d - %s]",
                result, errno, strerror(errno)));
        }
    }
    else
    {
        WK_ERROR_DBG(("Failed to init on Mutexattr[result:%d errno:%d - %s]",
            result, errno, strerror(errno)));
    }

    return result;
}

static int mutexDeinit(MutexData* mutex)
{
    int result = ERROR;

    result = pthread_mutexattr_destroy(&mutex->attr);
    if (OK == result)
    {
        result = pthread_mutex_destroy(&mutex->mutex);
        if (OK != result)
        {
            WK_ERROR_DBG(("Failed to destory on Mutex[result:%d errno:%d - %s]",
                result, errno, strerror(errno)));
        }
    }
    else
    {
        WK_ERROR_DBG(("Failed to destory on MutexAttr[result:%d errno:%d - %s]",
            result, errno, strerror(errno)));
    }

    return result;
}

static MutexData* getModuleMutex(ModuleId moduleId)
{
    return &s_globalMutex;
}

