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
#include "semaphore.h"

#include "ma_db_diag.h"
#include "ma_db_api.h"
#include "ma_db_task.h"
#include "ma_db_internal.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/


#define MA_DB_TASK_PRIORITY        (231)
#define MA_DB_TASK_STACK_SIZE      (16*1024)

static void *MA_DB_Thread(void *args);

static MA_DB_THR_PARAMS f_ma_db_thread =
{
    "MA_DB_MANAGER"
};

static void *MA_DB_ctxAlloc(uint32_t size)
{
    return MA_DB_MALLOC((size_t) size);
}

static SYSTEM_STATUS MA_DB_ctxFree(void *ptr)
{
    MA_DB_FREE(ptr);
    return SYSTEM_STATUS_OK;
}

static int MA_DB_ctxInfo(char *msg)
{
    MA_DB_DECLARE_FN();
    MA_DB_LOG_INFO((msg));
    msg = msg;
    return 0;
}

static int MA_DB_ctxError(char *msg)
{
    MA_DB_DECLARE_FN();
    MA_DB_LOG_ERROR((msg));
    msg = msg;
    return 0;
}

static MA_DB_STATUS Ma_Db_Ctx_Create(SYSTEMUTIL_CTX_Context *context)
{
    SYSTEM_STATUS status;
    MA_DB_STATUS ret_status = MA_DB_STATUS_OK;

    MA_DB_DECLARE_FN();

    status = SYSTEMUTIL_CTX_ContextCreate(context,
                                         MA_DB_ctxAlloc,
                                         MA_DB_ctxFree,
                                         MA_DB_ctxInfo,
                                         MA_DB_ctxError);
    if(status != SYSTEMUTIL_STATUS_OK)
    {
        MA_DB_LOG_ERROR(("SYSTEMUTIL_CTX_ContextCreate failed status = 0x%X",status));
        ret_status = MA_DB_STATUS_FAILED;
    }
    return ret_status;
}

static MA_DB_STATUS Ma_Db_Ctx_Destroy(SYSTEMUTIL_CTX_Context context)
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;

    MA_DB_DECLARE_FN();

    if(SYSTEMUTIL_CTX_ContextDestroy(context) != SYSTEMUTIL_STATUS_OK)
    {
        MA_DB_LOG_ERROR(("SYSTEMUTIL_CTX_ContextCreate failed status = 0x%X",status));
        status = MA_DB_STATUS_FAILED;
    }
    return status;
}

static MA_DB_STATUS Ma_Db_Task_Create()
{
    MA_DB_STATUS status  = MA_DB_STATUS_OK;
    SYSTEMUTIL_THR_Thread_t *thr  = &f_ma_db_thread.thread;

    MA_DB_DECLARE_FN();

    thr->prio = MA_DB_TASK_PRIORITY;
    thr->stacksize = MA_DB_TASK_STACK_SIZE;
    thr->stackbase = NULL;

    if(Ma_Db_Ctx_Create(&f_ma_db_thread.ctx) == MA_DB_STATUS_OK)
    {
        if(SYSTEMUTIL_THR_Create(thr,
                                 f_ma_db_thread.name,
                                 MA_DB_Thread,
                                 (void *)&f_ma_db_thread,
                                 f_ma_db_thread.ctx)!= SYSTEMUTIL_STATUS_OK)
        {
            status = MA_DB_STATUS_FAILED;
            Ma_Db_Ctx_Destroy(f_ma_db_thread.ctx);
            MA_DB_LOG_ERROR(("SYSTEMUTIL_THR_Create failed !!!"));
        }
    }
    else
    {
        status = MA_DB_STATUS_FAILED;
        MA_DB_LOG_ERROR(("Ma_Db_Ctx_Create failed !!!"));
    }
    return status;
}

MA_DB_STATUS Ma_Db_Task_Init()
{
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;

    MA_DB_DECLARE_FN();

    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_CreateEventQueue(&f_ma_db_thread.queue_handle)))
    {
        MA_DB_LOG_FATAL(("Failed to create event queue"));
        (void)SYSTEMITC_API_Term();
    }
    else if (Ma_Db_Task_Create()!= MA_DB_STATUS_OK)
    {
        MA_DB_LOG_FATAL(("Failed to create thread"));
        (void)SYSTEMITC_API_DeleteEventQueue(&f_ma_db_thread.queue_handle);
        (void)SYSTEMITC_API_Term();
    }
    else
    {
        status = MA_DB_STATUS_OK;
    }

    return status;
}

MA_DB_STATUS Ma_Db_Task_Term()
{
    MA_DB_THR_PARAMS *thr = &f_ma_db_thread;
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;

    MA_DB_DECLARE_FN();

    if (!SYSTEM_STATUS_IS_OK(
            SYSTEMITC_API_PostEvent(
                &thr->queue_handle,
                MA_DB_EV_SHUTDOWN,
                NULL,
                0u)))
    {
        MA_DB_LOG_WARN(("Failed to post shutdown event to [%s]",
                         thr->name));
    }

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_Join(&thr->thread, NULL)))
    {
        MA_DB_LOG_WARN(("SYSTEMUTIL_THR_Join failed for [%s]",
                        thr->name));
    }
    else
    {
        status = MA_DB_STATUS_OK;
    }

    /* Delete the queue  */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_DeleteEventQueue(&thr->queue_handle)))
    {
        status = MA_DB_STATUS_FAILED;
        MA_DB_LOG_WARN(("Failed to delete server event queue"));
    }

    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_Term()))
    {
        status = MA_DB_STATUS_FAILED;
        MA_DB_LOG_WARN(("SYSTEMITC_API_Term failed"));
    }

    return status;

}

static void *MA_DB_Thread(void *args)
{
    MA_DB_MESSAGE     msg;
    SYSTEM_STATUS     ret_status = SYSTEM_STATUS_NOT_OK;
#ifdef ENABLE_LP64_SUPPORT	
    size_t  payload_size = sizeof(msg);
    uintptr_t event;
#else
    uint32_t  payload_size = sizeof(msg);
    uint32_t event;
#endif
    MA_DB_THR_PARAMS *thr = (MA_DB_THR_PARAMS*)args;
    bool is_running = true;

    MA_DB_DECLARE_FN();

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
                if(event == MA_DB_EV_SHUTDOWN)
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
                        MA_DB_LOG_ERROR(("CAUTION :: msg->handler is NULL"));
                    }
                }
                else
                {
                    MA_DB_LOG_ERROR(("Invalid payload_size %u ",payload_size));
                }
            }
            else
            {
                MA_DB_LOG_ERROR(("SYSTEMITC_API_ReadEvent() failed with status = 0x%X", ret_status));
                ret_status = SYSTEM_STATUS_NOT_OK;
            }
        }
        memset(&msg, 0 ,sizeof(msg));
    }

    SYSTEMUTIL_THR_Exit(NULL);

    return NULL;
}

MA_DB_STATUS Ma_Db_Execute_Async(MA_DB_MESSAGE *msg)
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;

    MA_DB_DECLARE_FN();

#ifdef ENABLE_LP64_SUPPORT
    if(SYSTEMITC_API_PostEvent(&f_ma_db_thread.queue_handle,
                               (uintptr_t)msg->event,
                               (void *)msg,
                               (size_t)msg->msg_size) != SYSTEMITC_OK)
#else
    if(SYSTEMITC_API_PostEvent(&f_ma_db_thread.queue_handle,
                               msg->event,
                               (void *)msg,
                               msg->msg_size) != SYSTEMITC_OK)
#endif

    {
        MA_DB_LOG_ERROR(("Error in Posting Event %u", msg->event));
        status  = MA_DB_STATUS_FAILED;
    }

    return status;
}

MA_DB_STATUS Ma_Db_Execute_Sync(MA_DB_MESSAGE *msg)
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;
    sem_t sync_sem;

    MA_DB_DECLARE_FN();

    msg->sync_sem = NULL;
    if (-1 != sem_init(&sync_sem, 0, 0U))
    {
        msg->sync_sem = &sync_sem;
    }

#ifdef ENABLE_LP64_SUPPORT
    if(SYSTEMITC_API_PostEvent(&f_ma_db_thread.queue_handle,
                               (uintptr_t)msg->event,
                               (void *)msg,
                               (size_t)msg->msg_size) != SYSTEMITC_OK)
#else
    if(SYSTEMITC_API_PostEvent(&f_ma_db_thread.queue_handle,
                               msg->event,
                               (void *)msg,
                               msg->msg_size) != SYSTEMITC_OK)
#endif

    {
        MA_DB_LOG_ERROR(("Error in Posting Event %u", msg->event));
        status  = MA_DB_STATUS_FAILED;
    }
    else
    {
        if (NULL != msg->sync_sem)
        {
            MA_DB_LOG_INFO(("Pending on response to event 0x%x",msg->event));
            (void) sem_wait(&sync_sem);
            /* Status will have now been updated by the ITC handler */
            (void) sem_destroy(&sync_sem);
        }
        else
        {
            MA_DB_LOG_ERROR(("Failed to create semaphore for request - may cause timing issue..."));
        }
    }

    return status;
}

