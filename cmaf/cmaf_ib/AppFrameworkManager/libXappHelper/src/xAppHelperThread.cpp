/*
 * Copyright (c) Synamedia Limited 2021
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * XappHelperThread.cpp
 * ============================
 */
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <errno.h>
#include <time.h>
#include "xAppHelperDef.h"
#include "xAppHelperThread.h"
#include "xAppHelperDebug.h"

/**
 * @brief xapp_helperThreadCreate    creates thread.
 * @param threadPrio                 Priority of the Thread to be created.
 * @param threadName                 name of the Thread to be created.
 * @param startRoutine               start Routine of the Thread to be created.
 * @param threadArg                  Arguments passed to the Thread to be created.
 * @param threadId[out]              Output Param - Thread Id on Success.
 * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
 */
XAPP_HELPER_API_STATUS xapp_helperThreadCreate (int threadPrio,
                                                         const char *threadName,
                                                         void *(*startRoutine) (void *arg),
                                                         void *threadArg, pthread_t *threadId)
{
    XAPP_HELPER_API_STATUS  retStatus           = XAPPHELPER_STATUS_FAILED;
    bool                    isthreadAttrInit    = false;//Thread Attribute init Status
    int                     apiStatus           = 0;//Pthread API Status
    int                     prioMin             = 0;//Minimum Thread Priority
    int                     prioMax             = 0;//Maximum Thread Priority
    int                     schedPolicy         = SCHED_RR;// Sched Policy of threads Created

    pthread_attr_t          threadAttr;//Thread Attributes
    struct sched_param      schedParam;//Thread Schedule parameters
    char                    taskName[XAPPHELPER_MAX_TASK_NAME_SIZE];//Task Name

    do
    {
        // Validate Input Parameters
        if (NULL == threadName)
        {
            XAPPHELPER_LOG_ERROR("Invalid Thread Name");
            break;
        }
        XAPPHELPER_LOG_INFO("Thread Name for creation: :%s",threadName);
         if (NULL == startRoutine)
        {
            XAPPHELPER_LOG_ERROR("Invalid Startup Routine");
            break;
        }
        if (NULL == threadId)
        {
            XAPPHELPER_LOG_ERROR("Invalid Thread Id");
            break;
        }
        //Initialize Thread Attributes
        apiStatus = pthread_attr_init(&threadAttr);
        if (0 != apiStatus)
        {
            XAPPHELPER_LOG_ERROR( "Thread Attr Init FAILED!! error str: %s",strerror(errno));
            break;
        }

        XAPPHELPER_LOG_INFO("Thread Attribute Init Success for Thread :%s",threadName);
        //Update Thread Attribute Initialized Status
        isthreadAttrInit = true;

        //Set Sched Policy
        apiStatus = pthread_attr_setschedpolicy(&threadAttr, schedPolicy);
        if (0 != apiStatus)
        {
            XAPPHELPER_LOG_ERROR("Set Sched Policy got failed error str: %s",strerror(errno));
            break;
        }
        XAPPHELPER_LOG_INFO("Thread Set Sched Policy success for Thread name:%s ",threadName);

        //Get Current Sched Param
        apiStatus = pthread_attr_getschedparam(&threadAttr, &schedParam);
        if (0 != apiStatus)
        {
            XAPPHELPER_LOG_ERROR("Get Sched Parameters FAILED!! error str: %s",strerror(errno));
            break;
        }
        XAPPHELPER_LOG_INFO("Get Sched Params Success for Thread name:%s ",threadName);

        //Get Priority for Current Sched Policy
        if ((SCHED_RR == schedPolicy) || (SCHED_FIFO == schedPolicy))
        {
            prioMin = sched_get_priority_min(schedPolicy);
            if (-1 == prioMin)
            {
                XAPPHELPER_LOG_ERROR("Get Minimum Allowed Thread Priority FAILED!! error str: %s",strerror(errno));
                break;
            }
            XAPPHELPER_LOG_INFO("Get Min Allowed Thread Priority min: %d sucess for %s",prioMin,threadName);

            prioMax = sched_get_priority_max(schedPolicy);
            if (-1 == prioMax)
            {
                XAPPHELPER_LOG_ERROR("Get Maximum Allowed Thread Priority FAILED!! error str: %s",strerror(errno));
                break;
            }
            XAPPHELPER_LOG_INFO("Get Min Allowed Thread Priority max: %d sucess for %s",prioMax,threadName);

            if ((prioMin > threadPrio) || (prioMax < threadPrio))
            {
                XAPPHELPER_LOG_ERROR("Given Thread Priority: %d is out of valid Range. Min:%d & Max:%d",
                                            threadPrio,prioMin,prioMax);
                break;
            }

            schedParam.sched_priority = threadPrio;
            //Set Current Sched Priority
            apiStatus = pthread_attr_setschedparam(&threadAttr, &schedParam);
            if (0 != apiStatus)
            {
                XAPPHELPER_LOG_ERROR("Set Sched Priority FAILED!! error str: %s",strerror(errno));
                break;
            }
            XAPPHELPER_LOG_INFO("Set Thread Priority Success for %s",threadName);
        }

        //Set EXPLICIT Sched to Attributes
        apiStatus = pthread_attr_setinheritsched(&threadAttr, PTHREAD_EXPLICIT_SCHED);
        if (0 != apiStatus)
        {
            XAPPHELPER_LOG_ERROR("Set Sched Explicit Attributes FAILED!! error str: %s",strerror(errno));
            break;
        }
        XAPPHELPER_LOG_INFO("Thread Sched Params Successfully set for  %s",threadName);

        //Create Thread as requested.
        apiStatus = pthread_create(threadId, &threadAttr, startRoutine, threadArg);
        if (0 != apiStatus)
        {
            XAPPHELPER_LOG_ERROR("Thread Create FAILED!! error str: %s",strerror(errno));
            break;
        }
        XAPPHELPER_LOG_INFO("Thread Creation Success for  %s",threadName);

        /* pthread_setname_np API supports Thread Name of size 16 characters including (\0).
           So copying only 16 characters to another temporary buffer */
        strncpy(taskName, threadName, (XAPPHELPER_MAX_TASK_NAME_SIZE-1));
        taskName[XAPPHELPER_MAX_TASK_NAME_SIZE-1] = '\0';

        //Set Thread Name
        apiStatus = pthread_setname_np(*threadId, taskName);
        if (0 != apiStatus)
        {
            XAPPHELPER_LOG_ERROR("Failed to Set Thread Name!! error str: %s",strerror(errno));
        }
        XAPPHELPER_LOG_INFO("Thread Name Set Successfully for  %s",taskName);

        retStatus = XAPPHELPER_STATUS_SUCCESS;
    } while (false);

    //Destroy Thread Attributes on exit
    if (true == isthreadAttrInit)
    {
        apiStatus = pthread_attr_destroy(&threadAttr);
        if (0 != apiStatus)
        {
            XAPPHELPER_LOG_ERROR("Failed to Cleanup Thread Attributes!! error str: %s",strerror(errno));
        }
    }
    return retStatus;
}
/**
 * @brief threadDestroy, destroys the specified Thread.
 * @param threadId - Thread Id which needs to be destroyed.
 * @return Returns XAPPHELPER_STATUS_SUCCESS on Success & XAPPHELPER_STATUS_FAILED on failure.
 */
XAPP_HELPER_API_STATUS xapp_helperThreadDestroy (pthread_t *threadId,
                                                           const char *threadName)
{

    XAPP_HELPER_API_STATUS retStatus = XAPPHELPER_STATUS_FAILED;// Return Status of Thread Destroy
    int apiStatus = 0;  // Pthread API Status

    // Validate Input Parameters
    if (NULL == threadName)
    {
        XAPPHELPER_LOG_ERROR("Invalid Thread Name");
    }

    if (NULL == threadId)
    {
        XAPPHELPER_LOG_ERROR("Invalid Thread Id");
    }
    else
    {
        apiStatus = pthread_cancel(*threadId);
        if (0 == apiStatus)
        {
            retStatus = XAPPHELPER_STATUS_SUCCESS;
            XAPPHELPER_LOG_INFO ("Thread Cancel Success for %s",
                                    ((NULL != threadName) ? threadName : "UNKNOWN"));
        }
        else
        {
            XAPPHELPER_LOG_ERROR ("Thread Cancel Failed for %s",
                                    ((NULL != threadName) ? threadName : "UNKNOWN"));
        }
    }
    return retStatus;
}

/**
 * @brief getAbsTimeFromTimeout()   Convert ticks into absolute time.
 * @param timeoutTicks              Time out value in ticks.
 * @param pAbsTime[out]              return absolute time.
 * @return None.
 */
void getAbsTimeFromTimeout(int timeoutTicks, struct timespec *pAbsTime)
{
    clock_gettime(CLOCK_REALTIME, pAbsTime);

    XAPPHELPER_LOG_INFO("GetAbstimeFromTimeout ticks = %d",timeoutTicks);
    pAbsTime->tv_sec  += timeoutTicks / 100UL;
    pAbsTime->tv_nsec += (timeoutTicks % 100UL) * (1000000000UL / 100UL);
    if(pAbsTime->tv_nsec > (1000000000))
    {
        pAbsTime->tv_sec += 1;
        pAbsTime->tv_nsec -= (1000000000);
    }
    return;
}

