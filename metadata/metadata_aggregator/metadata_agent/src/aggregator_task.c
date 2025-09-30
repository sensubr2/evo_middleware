/*
   Copyright (c) NDS Limited Now part of Cisco: 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726*/

#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "memman.h"
#include "diag_log.h"
#include "semaphore.h"

#include "mag_common.h"
#include "magtype.h"
#include "aggregator_task.h"
#include "aggregator_debug.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

#define MAG_TASK_PRIORITY        (231)
#define MAG_TASK_STACK_SIZE      (16*1024)

static void *MAG_Thread(void *args);

static MAG_THR_PARAMS f_mag_thread =
{
    "MAG"
};

static MAG_STATUS Mag_Task_Create()
{
    MAG_STATUS status  = MAG_STATUS_OK;
    SYSTEMUTIL_THR_Thread_t *thr  = &f_mag_thread.thread;

    MAG_DECLARE_FN();

    thr->prio = MAG_TASK_PRIORITY;
    thr->stacksize = MAG_TASK_STACK_SIZE;
    thr->stackbase = NULL;

    if(SYSTEMUTIL_THR_Create(thr,
                                 f_mag_thread.name,
                                 MAG_Thread,
                                 (void *)&f_mag_thread,
                                 f_mag_thread.ctx)!= SYSTEMUTIL_STATUS_OK)
    {
        status = MAG_STATUS_ERR;
        MAG_LOG_ERROR(("SYSTEMUTIL_THR_Create failed !!!"));
    }

    return status;
}

MAG_STATUS Mag_Task_Init(void)
{
    MAG_STATUS status = MAG_STATUS_ERR;

    if(SYSTEM_STATUS_IS_OK(SYSTEMITC_API_Init()))
    {
        if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_CreateEventQueue(&f_mag_thread.queue_handle)))
        {
            (void)SYSTEMITC_API_Term();
        }
        else if (Mag_Task_Create()!= MAG_STATUS_OK)
        {
            (void)SYSTEMITC_API_DeleteEventQueue(&f_mag_thread.queue_handle);
            (void)SYSTEMITC_API_Term();
        }
        else
        {
            status = MAG_STATUS_OK;
        }
    }

    return status;
}

MAG_STATUS Mag_Task_Term()
{
    MAG_THR_PARAMS *thr = &f_mag_thread;
    MAG_STATUS status = MAG_STATUS_ERR;

    MAG_DECLARE_FN();

    if (!SYSTEM_STATUS_IS_OK(
            SYSTEMITC_API_PostEvent(
                &thr->queue_handle,
                MAG_EV_SHUTDOWN,
                NULL,
                0u)))
    {
        MAG_LOG_ERROR(("Failed to post shutdown event to [%s]",
                         thr->name));
    }

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_Join(&thr->thread, NULL)))
    {
        MAG_LOG_ERROR(("SYSTEMUTIL_THR_Join failed for [%s]",
                        thr->name));
    }
    else
    {
        status = MAG_STATUS_OK;
    }

    /* Delete the queue  */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_DeleteEventQueue(&thr->queue_handle)))
    {
        status = MAG_STATUS_ERR;
        MAG_LOG_ERROR(("Failed to delete server event queue"));
    }

    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_Term()))
    {
        status = MAG_STATUS_ERR;
        MAG_LOG_ERROR(("SYSTEMITC_API_Term failed"));
    }

    return status;

}

static void *MAG_Thread(void *args)
{
    MAG_MESSAGE     msg;
    SYSTEM_STATUS     ret_status = SYSTEM_STATUS_NOT_OK;
#ifdef ENABLE_LP64_SUPPORT	
    size_t  payload_size = sizeof(msg);
    uintptr_t event;
#else
    uint32_t  payload_size = sizeof(msg);
    uint32_t event;
#endif
    MAG_THR_PARAMS *thr = (MAG_THR_PARAMS*)args;
    bool is_running = true;

    MAG_DECLARE_FN();

    memset(&msg, 0 ,sizeof(msg));

    while(is_running)
    {
        if (SYSTEM_STATUS_IS_OK(
                SYSTEMITC_API_PendEvent(&thr->queue_handle,
                                        SYSTEMITC_API_PEND_FOREVER)))
        {
            if (SYSTEM_STATUS_IS_OK(SYSTEMITC_API_ReadEvent(&thr->queue_handle,
                                                            &event,
                                                            (void *)&msg,
                                                            &payload_size)))
            {
                if(event == MAG_EV_SHUTDOWN)
                {
                    is_running = false;
                }
                else if(payload_size > 0)
                {
                    if(NULL != msg.handler)
                    {
                        msg.handler(event, (msg.payload));

                        /* If its a synchronous message post the semaphore here */
                        if(msg.sync_sem != NULL)
                        {
                            sem_post(msg.sync_sem);
                        }
                    }
                    else
                    {
                        ret_status = SYSTEM_STATUS_NOT_OK;
                        MAG_LOG_ERROR(("CAUTION :: msg->handler is NULL"));
                    }
                }
                else
                {
                    MAG_LOG_ERROR(("Invalid payload_size %u ",payload_size));
                }
            }
            else
            {
                MAG_LOG_ERROR(("SYSTEMITC_API_ReadEvent() failed with status = 0x%X", ret_status));
                ret_status = SYSTEM_STATUS_NOT_OK;
            }
        }
        memset(&msg, 0 ,sizeof(msg));
    }

    SYSTEMUTIL_THR_Exit(NULL);

    return NULL;
}

MAG_STATUS Mag_Execute_Async(MAG_MESSAGE *msg)
{
    MAG_STATUS status = MAG_STATUS_OK;

    MAG_DECLARE_FN();

#ifdef ENABLE_LP64_SUPPORT
    if(SYSTEMITC_API_PostEvent(&f_mag_thread.queue_handle,
                               (uintptr_t)msg->event,
                               (void *)msg,
                               (size_t)msg->msg_size) != SYSTEMITC_OK)
#else
    if(SYSTEMITC_API_PostEvent(&f_mag_thread.queue_handle,
                               msg->event,
                               (void *)msg,
                               msg->msg_size) != SYSTEMITC_OK)
#endif

    {
        MAG_LOG_ERROR(("Error in Posting Event %u", msg->event));
        status  = MAG_STATUS_ERR;
    }

    return status;
}

MAG_STATUS Mag_Execute_Sync(MAG_MESSAGE *msg)
{
    MAG_STATUS status = MAG_STATUS_OK;
    sem_t sync_sem;

    MAG_DECLARE_FN();

    msg->sync_sem = NULL;
    if (-1 != sem_init(&sync_sem, 0, 0U))
    {
        msg->sync_sem = &sync_sem;
    }

#ifdef ENABLE_LP64_SUPPORT
    if(SYSTEMITC_API_PostEvent(&f_mag_thread.queue_handle,
                               (uintptr_t)msg->event,
                               (void *)msg,
                               (size_t)msg->msg_size) != SYSTEMITC_OK)
#else
    if(SYSTEMITC_API_PostEvent(&f_mag_thread.queue_handle,
                               msg->event,
                               (void *)msg,
                               msg->msg_size) != SYSTEMITC_OK)
#endif

    {
        MAG_LOG_ERROR(("Error in Posting Event %u", msg->event));
        status  = MAG_STATUS_ERR;
    }
    else
    {
        if (NULL != msg->sync_sem)
        {
            MAG_LOG_ERROR(("Pending on response to event 0x%x",msg->event));
            (void) sem_wait(&sync_sem);
            /* Status will have now been updated by the ITC handler */
            (void) sem_destroy(&sync_sem);
        }
    }

    return status;
}

