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

 *! \file appeng_mutex.c
 *  \brief The AppEngine needs for mutex creation will be handled.
 *
 *  This file is responsible for the mutex required for AppEngine
 *
 *  \author MuraliM
 ******************************************************************************/

/* System common headers */
#include "type.h"
#ifdef ENABLE_REENTRANT
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include <errno.h>

#include "apitype.h"
#include "applog.h"

#include "appeng_mutex.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_APPENGMUTEX_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

typedef struct _MUTEX_DATA
{
    pthread_mutex_t     mutex;
    pthread_mutexattr_t attr;
}MUTEX_DATA;

/* Mutex_data structure */
static MUTEX_DATA f_appengine_mutex;

STATUS APPENGMUTEX_Initialise(void)
{
    STATUS ret_val = ERROR;
    int    result  = -1;

    EPGE_ENTRY_DBG(("APPENGMUTEX_Initialise"));

    result = pthread_mutexattr_init(&f_appengine_mutex.attr);
    if (0 == result)
    {
        result = pthread_mutexattr_settype(&f_appengine_mutex.attr, PTHREAD_MUTEX_RECURSIVE);
        if (0 == result)
        {
            result = pthread_mutex_init(&f_appengine_mutex.mutex, &f_appengine_mutex.attr);
            if (0 == result)
            {
                ret_val = OK;
            }
            else
            {
                EPGE_ERROR_DBG(("Failed to init on Mutex[result:%d errno:%d - %s]",
                    result, errno, strerror(errno)));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("Failed to settype on Mutexattr[result:%d errno:%d - %s]",
                result, errno, strerror(errno)));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("Failed to init on Mutexattr[result:%d errno:%d - %s]",
            result, errno, strerror(errno)));
    }

    EPGE_APPENGMUTEX_DBG(("APPENGMUTEX_Initialise> status : %d", ret_val));
    EPGE_EXIT_DBG(("APPENGMUTEX_Initialise"));
    return ret_val;
}

STATUS APPENGMUTEX_Lock(void)
{
    STATUS ret_val = ERROR;
    int    result  = -1;

    EPGE_ENTRY_DBG(("APPENGMUTEX_Lock"));

    result = pthread_mutex_lock(&f_appengine_mutex.mutex);
    if (0 == result)
    {
        ret_val = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("Failed to Lock on Mutex[result:%d errno:%d - %s]",
            result, errno, strerror(errno)));
    }

    EPGE_APPENGMUTEX_DBG(("APPENGMUTEX_Lock> status : %d", ret_val));
    EPGE_EXIT_DBG(("APPENGMUTEX_Lock"));
    return ret_val;
}

STATUS APPENGMUTEX_UnLock(void)
{
    STATUS ret_val = ERROR;
    int    result  = -1;

    EPGE_ENTRY_DBG(("APPENGMUTEX_UnLock"));

    result = pthread_mutex_unlock(&f_appengine_mutex.mutex);
    if (0 == result)
    {
        ret_val = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("Failed to Unlock on Mutex[result:%d errno:%d - %s]",
            result, errno, strerror(errno)));
    }

    EPGE_APPENGMUTEX_DBG(("APPENGMUTEX_UnLock> status : %d", ret_val));
    EPGE_EXIT_DBG(("APPENGMUTEX_UnLock"));
    return ret_val;
}

STATUS APPENGMUTEX_DeInitialise(void)
{
    STATUS ret_val = ERROR;
    int    result  = -1;

    EPGE_ENTRY_DBG(("APPENGMUTEX_DeInitialise"));

    result = pthread_mutexattr_destroy(&f_appengine_mutex.attr);
    if (0 == result)
    {
        result = pthread_mutex_destroy(&f_appengine_mutex.mutex);
        if (0 == result)
        {
            ret_val = OK;
        }
        else
        {
            EPGE_ERROR_DBG(("Failed to destory on Mutex[result:%d errno:%d - %s]",
                result, errno, strerror(errno)));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("Failed to destory on MutexAttr[result:%d errno:%d - %s]",
            result, errno, strerror(errno)));
    }

    EPGE_APPENGMUTEX_DBG(("APPENGMUTEX_DeInitialise> status : %d", ret_val));
    EPGE_EXIT_DBG(("APPENGMUTEX_DeInitialise"));
    return ret_val;
}
#endif /* ENABLE_REENTRANT */

