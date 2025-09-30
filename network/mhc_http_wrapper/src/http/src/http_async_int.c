/*
 * Copyright (c) NDS Limited 2005-20010
 *
 * PROPRIETARY & CONFIDENTIAL
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

#include <string.h>

#include <http_dbg.h>
#include <http_async_int.h>
#include <http_async_ext.h>



/************************** public functions ***************************/

/* This function is NOT thread safe. Should be called with mutex locked. */
void HTTP_ASYNC_SetDownloadState(HTTP_ASYNC_Handle_t *queueHandle, HTTP_ASYNC_state_t state)
{
    uint32_t i = 0U;

    DBG_ENTER(("HTTP_ASYNC_SetDownloadState"));

    for (i = 0U; i < HTTP_ASYNC_MAX_DOWNLOAD_NB; i++)
    {
        if (((queueHandle->dlwTab)[i]).state != HTTP_ASYNC_STATE_IDLE)
        {
            ((queueHandle->dlwTab)[i]).state = state;
        }
    }

    DBG_VOID_RETURN(("HTTP_ASYNC_SetDownloadState"));
}

/* This function is NOT thread safe. Should be called with mutex locked. */
downloadElem_t *HTTP_ASYNC_FindElem(HTTP_ASYNC_Handle_t *queueHandle, const HTTP_API_Handle_t *sessionHandle)
{
    downloadElem_t *l_elem = NULL;
    uint32_t i = 0U;

    DBG_ENTER(("HTTP_ASYNC_FindElem"));

    for (i = 0U; i < HTTP_ASYNC_MAX_DOWNLOAD_NB; i++)
    {
        if (((queueHandle->dlwTab)[i]).sessionHandle == sessionHandle )
        {
            l_elem = &((queueHandle->dlwTab)[i]);
            break;
        }
    }

    DBG_RETURN(("HTTP_ASYNC_FindElem"), l_elem);
}

SYSTEM_STATUS HTTP_ASYNC_DestroyWorker(HTTP_ASYNC_Handle_t *queueHandle)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    HTTP_ASYNC_ITC_msg_t l_msg;
    uint32_t l_msg_size = sizeof(HTTP_ASYNC_ITC_msg_t);

    DBG_ENTER(("HTTP_ASYNC_DestroyWorker"));

    if (NULL == queueHandle)
    {
        DBG_PRINT_E(("Queue Handle is NULL."));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    queueHandle->valid = false;

    DBG_PRINT_I(("QH=%p queue no longer valid\n", queueHandle));

    (void)HTTP_ASYNC_DeleteAlarms(queueHandle);

    /* Send the stop command */
    (void)memset(&l_msg,0,sizeof(HTTP_ASYNC_ITC_msg_t));
    if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_PostEvent(&queueHandle->itc_worker,
                                                                (uint32_t)HTTP_ASYNC_ITC_EVENT_STOP,
                                                                &l_msg,
                                                                l_msg_size))))
    {
       DBG_PRINT_E(("SYSTEMITC_API_PostEvent failed (status : %#x)",l_status));
    }

    DBG_PRINT_EV(("Posted Event HTTP_ASYNC_ITC_EVENT_STOP in itc_worker"));

    /* Wait for scheduler to finish its tasks and terminate the encoding thread */
    (void)sem_wait(&queueHandle->http_sem);

error:
    DBG_RETURN(("HTTP_ASYNC_DestroyWorker"), l_status);
}


void HTTP_ASYNC_AddQueueHandleToThread(HTTP_ASYNC_MultiClientsThread_t *shared_thread, HTTP_ASYNC_Handle_t *queue_handle)
{
    int q;

    DBG_ENTER(("HTTP_ASYNC_AddQueueHandleToThread"));

    for(q = 0; q < gHTTP_ASYNC_MAX_CLIENTS_PER_THR; q++)
    {
        if(NULL == shared_thread->queueHandles[q])
        {
            shared_thread->queueHandles[q] = queue_handle;
            shared_thread->http_clients_number++;
            queue_handle->shared_thread = shared_thread;

            DBG_PRINT_I(("QH added to thread %#x at pos %i", shared_thread, q));
            break;
        }
    }
    DBG_VOID_RETURN(("HTTP_ASYNC_AddQueueHandleToThread"));
}

void HTTP_ASYNC_RemoveQueueHandleFromThread(HTTP_ASYNC_Handle_t *queue_handle)
{
    int q;
    HTTP_ASYNC_MultiClientsThread_t *shared_thread = queue_handle->shared_thread;

    DBG_ENTER(("HTTP_ASYNC_RemoveQueueHandleFromThread"));

    for(q = 0; q < gHTTP_ASYNC_MAX_CLIENTS_PER_THR; q++)
    {
        if(queue_handle == shared_thread->queueHandles[q])
        {
            queue_handle->shared_thread = NULL;
            shared_thread->queueHandles[q] = NULL;
            shared_thread->http_clients_number--;

            DBG_PRINT_I(("QH removed from thread %#x at pos %i", shared_thread, q));
            break;
        }
    }
    DBG_VOID_RETURN(("HTTP_ASYNC_RemoveQueueHandleFromThread"));
}

/* This function is not thread safe. Only used if Worker thread is not alive, so no need to lock before. */
void HTTP_ASYNC_FreeQueue(HTTP_ASYNC_Handle_t *queueHandle)
{
    DBG_ENTER(("HTTP_ASYNC_FreeQueue"));

    if (NULL != queueHandle)
    {
        SYSTEMUTIL_THR_Mutex_t l_zero_mutex;
        sem_t l_zero_sem;

        HTTP_ASYNC_RemoveQueueHandleFromThread(queueHandle);


        memset(&l_zero_mutex, 0, sizeof(l_zero_mutex));
        if (memcmp(&queueHandle->http_mutex, &l_zero_mutex, sizeof(l_zero_mutex)) != 0 )
        {
            (void)HTTP_ASYNC_MutexDestroy (queueHandle);
        }

        memset(&l_zero_sem, 0, sizeof(l_zero_sem));
        if (memcmp(&queueHandle->http_sem, &l_zero_sem, sizeof(l_zero_sem)) != 0 )
        {
            if(HTTP_API_E_INTERNAL_ERROR == HTTP_ASYNC_SemDestroy(queueHandle))
            {
                DBG_PRINT_W(("Failed to destroy http_sem\n"));
            }
        }

        memset(&l_zero_sem, 0, sizeof(l_zero_sem));
        if (memcmp(&queueHandle->http_reset_sem, &l_zero_sem, sizeof(l_zero_sem)) != 0 )
        {
            (void)sem_destroy(&queueHandle->http_reset_sem);
        }

        if (NULL != queueHandle->multiHandle)
        {
            CURLMcode l_curl_status = curl_multi_cleanup(queueHandle->multiHandle);

            queueHandle->multiHandle = NULL;

            if (CURLM_OK != l_curl_status)
            {
                DBG_PRINT_E(("curl_multi_cleanup failed, multi handle = %#x, status = %#x",
                      queueHandle->multiHandle, ConvErrorCodeLib2HTTP( (uint8_t)l_curl_status)));
            }
        }

        memset(queueHandle, 0, sizeof (*queueHandle));

        prvHTTP_ASYNC_MEMMAN_Free(queueHandle);
    }
    DBG_VOID_RETURN(("HTTP_ASYNC_FreeQueue"));
}

SYSTEM_STATUS HTTP_ASYNC_DeleteAlarms(HTTP_ASYNC_Handle_t *l_queueHandle)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    HTTP_ASYNC_MultiClientsThread_t *shared_thread = NULL;

    DBG_ENTER(("HTTP_ASYNC_DeleteAlarms"));

    shared_thread = (HTTP_ASYNC_MultiClientsThread_t*)(l_queueHandle->shared_thread);

    /* Remove inactivity alarm */
    if(l_queueHandle->inactivity_alarm_id != HTTP_SCHEDULER_INVALID_ALARM_ID)
    {
        if(!SYSTEM_STATUS_IS_OK((l_status=http_scheduler_del_alarm(shared_thread->sched_hdl, l_queueHandle->inactivity_alarm_id))))
        {
            DBG_PRINT_E(("Failed to delete inactivity alarm  (status : %#x)", l_status));
            ret_status = HTTP_API_E_INTERNAL_ERROR;
        }
    }

    /* Remove heartbeat alarm */
    if(HTTP_SCHEDULER_INVALID_ALARM_ID != l_queueHandle->heartbeat_alarm_id)
    {
        if(!SYSTEM_STATUS_IS_OK((l_status=http_scheduler_del_alarm(shared_thread->sched_hdl, l_queueHandle->heartbeat_alarm_id))))
        {
            DBG_PRINT_E(("Failed to delete inactivity alarm  (status : %#x)", l_status));
            ret_status = HTTP_API_E_INTERNAL_ERROR;
        }
    }

    return ret_status;
}

SYSTEM_STATUS HTTP_ASYNC_Scheduler_Term(HTTP_ASYNC_Handle_t *l_queueHandle, bool deleteWorkerReadFD)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    HTTP_ASYNC_MultiClientsThread_t *shared_thread = NULL;
    int l_read_fd = -1;

    DBG_ENTER(("HTTP_ASYNC_Scheduler_Term"));
   DBG_PRINT_PARAMS((" - queueHandle = 0x%#x , deleteWorkerReadFD = %d", l_queueHandle, deleteWorkerReadFD));

    (void)l_status;
    (void)l_queueHandle;

    shared_thread = (HTTP_ASYNC_MultiClientsThread_t*)(l_queueHandle->shared_thread);

   if(deleteWorkerReadFD)
   {
    /* Get itc read fd */
    if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_GetFileDescriptor(&l_queueHandle->itc_worker,
                                                                       &l_read_fd))))
    {
        DBG_PRINT_E(("SYSTEMITC_API_GetFileDescriptor failed (status : %#x)", l_status));
        ret_status = HTTP_API_E_INTERNAL_ERROR;
    }

    /* Remove monitoring on itc fd */
    if(!SYSTEM_STATUS_IS_OK((l_status = http_scheduler_del_fd_to_monitor(shared_thread->sched_hdl,
                           l_read_fd,
                           true))))
    {
        DBG_PRINT_E(("http_scheduler_del_fd_to_monitor failed (status : %#x)", l_status));
        ret_status = HTTP_API_E_INTERNAL_ERROR;
    }
   }

    /* If the current QH is the last one within the thread */
    if((shared_thread->http_clients_number == 1U) && (shared_thread->sched_hdl != NULL))
    {
        /* Destroy scheduler instance */
        if(!SYSTEM_STATUS_IS_OK((l_status = http_scheduler_destroy(shared_thread->sched_hdl))))
        {
            DBG_PRINT_E(("http_scheduler_destroy failed (status : %#x)", l_status));
            ret_status = HTTP_API_E_INTERNAL_ERROR;
        }
        else
        {
            shared_thread->sched_hdl = NULL;
        }
    }

    /* Destroy ITC queue */
    if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_DeleteEventQueue(&l_queueHandle->itc_worker))))
    {
        DBG_PRINT_E(("SYSTEMITC_API_DeleteEventQueue failed (status : %#x)", l_status));
        ret_status = HTTP_API_E_INTERNAL_ERROR;
    }

    /* Term SYSTEMITC */
    if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_Term())))
    {
        DBG_PRINT_E(("SYSTEMITC_API_Term failed (status : %#x)", l_status));
        ret_status = HTTP_API_E_INTERNAL_ERROR;
    }

    DBG_RETURN(("HTTP_ASYNC_Scheduler_Term"), ret_status);
}
