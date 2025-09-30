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
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <semaphore.h>
#include <time.h>


#include <http_dbg.h>
#include <http_async_int.h>
#include <http_async_ext.h>
#include <http_async_thr.h>
#ifdef USE_HTTP_SAC
#include <http_sac.h>
#endif
#include <http_scheduler.h>

#define HTTP_DELAY_IN_TICKS (3)

/* Number of system ticks per second assuming clock tick time is 10 MS. */
#define CLOCK_TICKS_PER_SEC             (100UL)

/* clock tick conversion values */
#define CLOCK_TICK_IN_NS                (1000000000UL / CLOCK_TICKS_PER_SEC)

/* The maximum nano-second value that can used in a timespec structure */
#define POSIX_NSEC_MAX                  (1000000000)

/* Default encoding thread priority */
#define DEFAULT_ENCODING_THR_PRIO       (171U)

/************************* Static functions ****************************/

void HTTP_ASYNC_fds_Handler(http_scheduler_handle_t *sched_hdl,
                            void *user_ctx,
                            int fd,
                            unsigned short event);

void HTTP_ASYNC_heartbeat_Alarm(http_scheduler_handle_t *sched_hdl,
                                void *user_ctx,
                                http_scheduler_alarm_id intern_id);

void HTTP_ASYNC_Update_Fds_Inactivity_Alarm(HTTP_ASYNC_Handle_t * queueHandle);

void HTTP_ASYNC_Update_heartbeat_Alarm(HTTP_ASYNC_Handle_t * queueHandle);

void HTTP_ASYNC_Update_Fds_To_Monitor(HTTP_ASYNC_Handle_t * queueHandle);

static SYSTEM_STATUS HTTP_ASYNC_TransferPreProcessing (HTTP_ASYNC_Handle_t *queueHandle);

static SYSTEM_STATUS HTTP_ASYNC_TransferPostProcessing(HTTP_ASYNC_Handle_t *queueHandle);

static void HTTP_ASYNC_Terminate_All_Dls(HTTP_ASYNC_Handle_t *queueHandle);

static void HTTP_ASYNC_Reset_Multi(HTTP_ASYNC_Handle_t *queueHandle);

static void HTTP_ASYNC_Worker_ITC_Event_Perform(HTTP_ASYNC_Handle_t *queueHandle);

static void HTTP_ASYNC_Worker_ITC_Event_Reset(HTTP_ASYNC_Handle_t *queueHandle);

static void HTTP_ASYNC_Worker_ITC_Event_Reset_And_Close(HTTP_ASYNC_Handle_t *queueHandle, bool internal_event);

static void HTTP_ASYNC_Worker_ITC_Event_Stop(HTTP_ASYNC_Handle_t *queueHandle);

static void HTTP_ASYNC_TransferProcessingTerminatedDls(HTTP_ASYNC_Handle_t *queueHandle,
                                                       downloadElem_t *l_elem,
                                                       CURLMcode * curl_status,
                                                       HTTP_API_ASYNC_Event_t * event,
                                                       SYSTEM_STATUS * ret,
                                                       SYSTEM_STATUS * ret_status);

static void HTTP_ASYNC_TransferProcessingCancelState(HTTP_ASYNC_Handle_t *queueHandle,
                                                     CURLMcode * curl_status,
                                                     downloadElem_t *l_elem,
                                                     uint32_t i,
                                                     SYSTEM_STATUS * ret,
                                                     bool * notify,
                                                     HTTP_API_ASYNC_Event_t * event);

static void HTTP_ASYNC_TransferProcessingPendingState(HTTP_ASYNC_Handle_t *queueHandle,
                                                      downloadElem_t *l_elem,
                                                      int idx,
                                                      bool * notify,
                                                      HTTP_API_ASYNC_Event_t * event,
                                                      SYSTEM_STATUS * ret,
                                                      CURLMcode * curl_status,
                                                      SYSTEM_STATUS * ret_status);

static void HTTP_ASYNC_TransferProcessingActiveState(HTTP_ASYNC_Handle_t *queueHandle,
                                                     downloadElem_t *l_elem,
                                                     bool * notify,
                                                     HTTP_API_ASYNC_Event_t * event,
                                                     SYSTEM_STATUS * ret);

static void GetAbstimeFromTimeoutInSec(USHORT ticks, struct timespec *abstime);
static void AddDelayBeforeProcessing (HTTP_ASYNC_Handle_t * queueHandle);


#ifdef USE_HTTP_SAC
static void HTTP_ASYNC_Worker_ITC_Event_Encrypted(HTTP_ASYNC_Handle_t *queueHandle,
                                                  HTTP_API_Handle_t *sessionHandle,
                                                  SYSTEM_STATUS status);

static void HTTP_ASYNC_Worker_ITC_Event_Decrypted(HTTP_ASYNC_Handle_t *queueHandle,
                                                  HTTP_API_Handle_t *sessionHandle,
                                                  SYSTEM_STATUS status,
                                                  HTTP_SAC_Multipart_Data_t * multipart_data);


static void HTTP_ASYNC_Encoding_ITC_Encrypting(HTTP_ASYNC_Handle_t *queueHandle,
                                               HTTP_API_Handle_t *sessionHandle,
                                               HTTP_SAC_Handle_t * sac_handle);

static void HTTP_ASYNC_Encoding_ITC_Decrypting(HTTP_ASYNC_Handle_t *queueHandle,
                                               HTTP_API_Handle_t *sessionHandle,
                                               HTTP_SAC_Multipart_Data_t * multipart_data);

static void HTTP_ASYNC_Encoding_ITC_Reset(HTTP_ASYNC_Handle_t *queueHandle);

static void HTTP_ASYNC_Encoding_ITC_Stop(HTTP_ASYNC_Handle_t *queueHandle);

static void HTTP_ASYNC_TransferProcessingEncryptingState(HTTP_ASYNC_Handle_t *queueHandle,
                                                         downloadElem_t *l_elem,
                                                         int idx,
                                                         bool * notify,
                                                         HTTP_API_ASYNC_Event_t * event,
                                                         SYSTEM_STATUS * ret,
                                                         CURLMcode * curl_status,
                                                         SYSTEM_STATUS * ret_status);

static void HTTP_ASYNC_TransferProcessingDecryptingState(downloadElem_t *l_elem,
                                                         bool * notify,
                                                         HTTP_API_ASYNC_Event_t * event,
                                                         SYSTEM_STATUS * ret);
#endif


static SYSTEM_STATUS HTTP_ASYNC_TransferPreProcessing (HTTP_ASYNC_Handle_t *queueHandle)
{
    SYSTEM_STATUS   ret_status = HTTP_API_E_OK; /* return status */
    SYSTEM_STATUS   l_ret = HTTP_API_E_OK;  /* client callback status */
    CURLMcode       l_curl_status = CURLM_INTERNAL_ERROR;  /* curl status */
    downloadElem_t *l_elem = NULL;
    HTTP_API_ASYNC_Event_t l_event = HTTP_API_ASYNC_EVENT_UNDEF;
    uint32_t i = 0U;
    bool notify = false;

    DBG_ENTER(("HTTP_ASYNC_TransferPreProcessing"));

    HTTP_ASYNC_MutexLock(queueHandle);

    if(!(queueHandle->valid))
    {
       DBG_PRINT_I(("Queue not valid !! (crash avoided)\n"));
       DBG_RETURN(("HTTP_ASYNC_TransferPreProcessing"), ret_status);
    }

    for (i = 0U; i < HTTP_ASYNC_MAX_DOWNLOAD_NB; i++)
    {
        l_elem = &(queueHandle->dlwTab)[i];

#if 0
#if defined(DEBUG) || defined(RELEASE_DBG)
        HTTP_ASYNC_DisplayDownloadElement(l_elem);
#endif
#endif

        switch(l_elem->state)
        {
            case HTTP_ASYNC_STATE_PENDING:

                HTTP_ASYNC_TransferProcessingPendingState(queueHandle,
                                                          l_elem,
                                                          (int)i,
                                                          &notify,
                                                          &l_event,
                                                          &l_ret,
                                                          &l_curl_status,
                                                          &ret_status);

                break;

#ifdef USE_HTTP_SAC
            case HTTP_ASYNC_STATE_ENCRYPTED:

                HTTP_ASYNC_TransferProcessingEncryptingState(queueHandle,
                                                             l_elem,
                                                             (int)i,
                                                             &notify,
                                                             &l_event,
                                                             &l_ret,
                                                             &l_curl_status,
                                                             &ret_status);

                break;
#endif

            case HTTP_ASYNC_STATE_CANCELED:

                HTTP_ASYNC_TransferProcessingCancelState(queueHandle,
                                                         &l_curl_status,
                                                         l_elem,
                                                         i,
                                                         &l_ret,
                                                         &notify,
                                                         &l_event);

                break;

            default:
                break;
        }

        if(true == notify)
        {
            if(!SYSTEM_STATUS_IS_OK(l_elem->original_status))
            {
                l_ret = l_elem->original_status;
            }

            /* Notify */
            (l_elem->httpAsyncCB)((HTTP_API_Handle_t *) l_elem->sessionHandle,
                    l_event,
                    l_ret,
                    l_elem->userData);

            notify = false;

            memset(l_elem, 0, sizeof (*l_elem));
            l_elem->state = HTTP_ASYNC_STATE_IDLE;
            l_elem->original_status = HTTP_API_E_OK;
        }
    }
    HTTP_ASYNC_MutexUnlock(queueHandle);

    DBG_RETURN(("HTTP_ASYNC_TransferPreProcessing"), ret_status);
}

static SYSTEM_STATUS HTTP_ASYNC_TransferPostProcessing(HTTP_ASYNC_Handle_t *queueHandle)
{
    SYSTEM_STATUS   ret_status = HTTP_API_E_OK;  /* return status */
    SYSTEM_STATUS   l_ret = HTTP_API_E_OK;  /* client callback status */
    HTTP_API_ASYNC_Event_t l_event = HTTP_API_ASYNC_EVENT_UNDEF;
    downloadElem_t *l_elem = NULL;
    CURLMcode l_curl_status = CURLM_OK;  /* libcurl status */
    bool notify = false;
    uint32_t i = 0U;

    DBG_ENTER(("HTTP_ASYNC_TransferPostProcessing"));

    if(!(queueHandle->valid))
    {
       DBG_PRINT_I(("Queue not valid !! (crash avoided)\n"));
       ret_status = HTTP_API_E_INTERNAL_ERROR;
       DBG_RETURN(("HTTP_ASYNC_TransferPostProcessing"), ret_status);
    }

    HTTP_ASYNC_TransferProcessingTerminatedDls(queueHandle,
                                               l_elem,
                                               &l_curl_status,
                                               &l_event,
                                               &l_ret,
                                               &ret_status);

    /* Postprocessing may not be terminated for some handles */
    for (i = 0U; i < HTTP_ASYNC_MAX_DOWNLOAD_NB; i++)
    {
        HTTP_ASYNC_MutexLock(queueHandle);

        l_elem = &(queueHandle->dlwTab)[i];

#if 0
#if defined(DEBUG) || defined(RELEASE_DBG)
        HTTP_ASYNC_DisplayDownloadElement(l_elem);
#endif
#endif

        l_event = l_elem->post_process_event;
        l_ret = l_elem->post_process_status;

        switch(l_elem->state)
        {
            case HTTP_ASYNC_STATE_ACTIVE:

                if((HTTP_API_ASYNC_EVENT_UNDEF != l_event) &&
                        (HTTP_API_ASYNC_EVENT_LAST_VALUE != l_event))
                {
                    HTTP_ASYNC_TransferProcessingActiveState(queueHandle,
                                                             l_elem,
                                                             &notify,
                                                             &l_event,
                                                             &l_ret);
                }

                break;

#ifdef USE_HTTP_SAC
            case HTTP_ASYNC_STATE_DECRYPTED:

                if((HTTP_API_ASYNC_EVENT_UNDEF != l_event) &&
                        (HTTP_API_ASYNC_EVENT_LAST_VALUE != l_event))
                {
                    HTTP_ASYNC_TransferProcessingDecryptingState(l_elem,
                                                                 &notify,
                                                                 &l_event,
                                                                 &l_ret);
                }

                break;
#endif
            case HTTP_ASYNC_STATE_CANCELED:

                HTTP_ASYNC_TransferProcessingCancelState(queueHandle,
                                                         &l_curl_status,
                                                         l_elem,
                                                         i,
                                                         &l_ret,
                                                         &notify,
                                                         &l_event);

                break;

            default:
                break;
        }

#if 0
#if defined(DEBUG) || defined(RELEASE_DBG)
        HTTP_ASYNC_DisplayDownloadElement(l_elem);
#endif
#endif

        /* notify */
        if(true == notify)
        {
            if(!SYSTEM_STATUS_IS_OK(l_elem->original_status))
            {
                l_ret = l_elem->original_status;
            }

            (l_elem->httpAsyncCB)((HTTP_API_Handle_t *) l_elem->sessionHandle,
                    l_event,
                    l_ret,
                    l_elem->userData);

            notify = false;

            memset(l_elem, 0, sizeof (*l_elem));
            l_elem->state = HTTP_ASYNC_STATE_IDLE;
            l_elem->original_status = HTTP_API_E_OK;
        }

        HTTP_ASYNC_MutexUnlock(queueHandle);
    }

    DBG_RETURN(("HTTP_ASYNC_TransferPostProcessing"), ret_status);
}

static void HTTP_ASYNC_Terminate_All_Dls(HTTP_ASYNC_Handle_t *queueHandle)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    SYSTEM_STATUS   l_ret = HTTP_API_E_OK;
    downloadElem_t *l_elem = NULL;
    uint32_t i = 0U;
    CURLMcode l_curl_status = CURLM_OK;  /* libcurl status */

    DBG_ENTER(("HTTP_ASYNC_Terminate_All_Dls"));

    (void)l_status;
    (void)l_ret;

    /* Terminate all downloads */
    for (i = 0U; i < HTTP_ASYNC_MAX_DOWNLOAD_NB; i++)
    {
        l_elem = &(queueHandle->dlwTab)[i];
        if(NULL != l_elem->sessionHandle)
        {
            /* Remove easy handle from multi */
            l_curl_status = curl_multi_remove_handle(queueHandle->multiHandle,
                                                     l_elem->sessionHandle);
            if(CURLM_OK != l_curl_status)
            {
                l_ret = ConvErrorCodeLib2HTTP( (uint8_t)l_curl_status);

                DBG_PRINT_F(("Cannot remove easy handle %#x from multi handle %#x: status %#x",
                        l_elem->sessionHandle, queueHandle->multiHandle, l_ret));
            }

#ifdef USE_HTTP_SAC
            /* Destroy SAC Handle if download is SAC */
            if(true == l_elem->isSAC)
            {
                /* Destroy SAC */
                if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Clean_Destroy(l_elem->sac_handle))))
                {
                    DBG_PRINT_E(("HTTP_SAC_Clean_Destroy failed (status : %#x)",l_status));
                }
            }
#endif

            /* Reset */
            (l_elem->httpAsyncCB)((HTTP_API_Handle_t *) l_elem->sessionHandle,
            		HTTP_API_ASYNC_EVENT_ERROR,
            		HTTP_API_E_INTERNAL_ERROR,
            		l_elem->userData);

            memset(l_elem, 0, sizeof (*l_elem));
            l_elem->state = HTTP_ASYNC_STATE_IDLE;
        }
    }
}

static void HTTP_ASYNC_Reset_Multi(HTTP_ASYNC_Handle_t *queueHandle)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    SYSTEM_STATUS   l_ret = HTTP_API_E_OK;
    downloadElem_t *l_elem = NULL;
    uint32_t i = 0U;
    CURLMcode l_curl_status = CURLM_OK;  /* libcurl status */

    DBG_ENTER(("HTTP_ASYNC_Reset_Multi"));

    (void)l_status;
    (void)l_ret;

    /* Terminate all downloads that would unlikely remain*/
    for (i = 0U; i < HTTP_ASYNC_MAX_DOWNLOAD_NB; i++)
    {
        l_elem = &(queueHandle->dlwTab)[i];
        if(NULL != l_elem->sessionHandle)
        {
            /* Remove easy handle from multi */
            l_curl_status = curl_multi_remove_handle(queueHandle->multiHandle,
                                                     l_elem->sessionHandle);
            if(CURLM_OK != l_curl_status)
            {
                l_ret = ConvErrorCodeLib2HTTP( (uint8_t)l_curl_status);

                DBG_PRINT_F(("Cannot remove easy handle %#x from multi handle %#x: status %#x",
                        l_elem->sessionHandle, queueHandle->multiHandle, l_ret));
            }

#ifdef USE_HTTP_SAC
            /* Destroy SAC Handle if download is SAC */
            if(true == l_elem->isSAC)
            {
                /* Destroy SAC */
                if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Clean_Destroy(l_elem->sac_handle))))
                {
                    DBG_PRINT_E(("HTTP_SAC_Clean_Destroy failed (status : %#x)",l_status));
                }
            }
#endif

            /* Reset */
            (l_elem->httpAsyncCB)((HTTP_API_Handle_t *) l_elem->sessionHandle,
            		HTTP_API_ASYNC_EVENT_RESET_BY_CLIENT,
            		HTTP_API_E_INTERNAL_ERROR,
            		l_elem->userData);

            memset(l_elem, 0, sizeof (*l_elem));
            l_elem->state = HTTP_ASYNC_STATE_IDLE;
        }
    }

    /* Cleanup the multi handle */

    l_curl_status = curl_multi_cleanup(queueHandle->multiHandle);

    queueHandle->multiHandle = NULL;

    if(CURLM_OK != l_curl_status)
    {
        l_ret = ConvErrorCodeLib2HTTP( (uint8_t)l_curl_status);

        DBG_PRINT_F(("Cannot cleanup multi handle %#x: status %#x",
                queueHandle->multiHandle, l_ret));
    }
    else if(NULL == (queueHandle->multiHandle = curl_multi_init()))
    {
        DBG_PRINT_F(("Cannot create a multi handle."));
    }
    else
    {
        /* Misra */
#ifdef SET_CURL_MULTI_OPTIONS   /* Only supported by latest libcurl. */
        l_curl_status = curl_multi_setopt(queueHandle->multiHandle,
                                          CURLMOPT_MAXCONNECTS,
                                          HTTP_ASYNC_MAX_DOWNLOAD_NB);
        if (CURLM_BAD_HANDLE == l_curl_status)
        {
            DBG_PRINT_F(("Cannot set CURLMOPT_MAXCONNECTS option in curl multi handle."));
        }
#endif /* SET_CURL_MULTI_OPTIONS */
    }
}

static void GetAbstimeFromTimeoutInSec(USHORT ticks, struct timespec *abstime)
{
    int32_t time_nsec = 0;

    clock_gettime(CLOCK_REALTIME, abstime);

    abstime->tv_sec  += ticks/CLOCK_TICKS_PER_SEC;

    time_nsec = abstime->tv_nsec;

    abstime->tv_nsec += (ticks % CLOCK_TICKS_PER_SEC) * CLOCK_TICK_IN_NS;

    if (time_nsec > abstime->tv_nsec)
    {
        abstime->tv_sec += 1;
        abstime->tv_nsec = (ticks % CLOCK_TICKS_PER_SEC) * CLOCK_TICK_IN_NS;

    }
     else if(abstime->tv_nsec >= POSIX_NSEC_MAX) /* abstime->tv_nsec can be exactly equal to POSIX_NSEC_MAX (i.e 1sec) */
    {
        abstime->tv_sec += 1;
        abstime->tv_nsec -= POSIX_NSEC_MAX;
    }
}

static void AddDelayBeforeProcessing (HTTP_ASYNC_Handle_t * queueHandle)
{
    int s = 0;
    struct timespec timeout_value = {0, 0};

    GetAbstimeFromTimeoutInSec(HTTP_DELAY_IN_TICKS, &timeout_value);

    do
    {
        s = sem_timedwait (&queueHandle->async_handle_sem, &timeout_value);

        /* FIXME: This is a temporary fix for a bug in the uclibc version of sem_timedwait */
        if(s == ETIMEDOUT)
        {
            errno = ETIMEDOUT;
            s = -1;
        }
    } while((s != 0) && (errno == EINTR));

}

static void HTTP_ASYNC_Worker_ITC_Event_Perform(HTTP_ASYNC_Handle_t * queueHandle)
{
    HTTP_ASYNC_ITC_msg_t    l_msg2;
    uint32_t                l_msg2_size = sizeof(HTTP_ASYNC_ITC_msg_t);
    CURLMcode               l_curl_status = CURLM_OK;  /* Libcurl status */
    bool                    call_itc = FALSE;
    HTTP_ASYNC_ITC_event_t  new_itc_event = HTTP_ASYNC_ITC_EVENT_UNDEF;
    SYSTEM_STATUS           l_status = HTTP_API_E_OK; /* Internal status */

    DBG_ENTER(("HTTP_ASYNC_Worker_ITC_Event_Perform"));

    if(queueHandle == NULL)
    {
        l_status = HTTP_API_E_INTERNAL_ERROR;
        return;
    }

    if(!(queueHandle->valid))
    {
       DBG_PRINT_I(("Queue not valid (crash avoided)\n"));
       return;
    }

   if(SYSTEM_STATUS_IS_OK((queueHandle->queue_handle_status)))
   {
        /***************************************************************************/
        /* 1/3 Pre-process transfers */
        /***************************************************************************/
        /* Check if there are requests to perform/cancel and add/remove them to/from the multi handle. */
        queueHandle->queue_handle_status = HTTP_ASYNC_TransferPreProcessing(queueHandle);
        if (!SYSTEM_STATUS_IS_OK(queueHandle->queue_handle_status))
        {
            DBG_PRINT_F(("Error while processing requests before transfer"));
            /* queueHandle->runningHandles = 0; */
        }
        else
        {
            /***************************************************************************/
            /* 2/3 Transfers */
            /***************************************************************************/
            /* Multi Handle doesn't need to be protected, as it is not accessed concurrently while download thread exists.*/
            /* HTTP_ASYNC_MutexLock(queueHandle); */
            if(NULL == queueHandle->multiHandle)
            {
                l_status = HTTP_API_E_INTERNAL_ERROR;
                return;
            }

            if(!(queueHandle->valid))
            {
                DBG_PRINT_I(("Queue not valid (crash avoided)\n"));
                return;
            }

             l_curl_status = curl_multi_perform(queueHandle->multiHandle, &queueHandle->runningHandles);
             /* HTTP_ASYNC_MutexUnlock(queueHandle); */

            if ((CURLM_CALL_MULTI_PERFORM != l_curl_status) && (CURLM_OK != l_curl_status))
            {
                DBG_PRINT_F(("Unexpected error of curl_multi_perform() : %d", l_curl_status));
                call_itc = true;
                new_itc_event = HTTP_ASYNC_ITC_EVENT_RESET;
            }
            else
            {
                /***************************************************************************/
                /* 3/3 Process completed transfers */
                /***************************************************************************/
                queueHandle->queue_handle_status = HTTP_ASYNC_TransferPostProcessing(queueHandle);
                if (!SYSTEM_STATUS_IS_OK(queueHandle->queue_handle_status))
                {
                    DBG_PRINT_F(("Postprocessing error"));
                }

                if(0 < queueHandle->runningHandles)
                {
                   HTTP_ASYNC_Update_Fds_Inactivity_Alarm(queueHandle);
                }

                HTTP_ASYNC_Update_heartbeat_Alarm(queueHandle);
            }
        }

        DBG_PRINT_I(("queueHandle->runningHandles : %d",queueHandle->runningHandles));

        /* First, perform transfers until libcurl says it's enough.
                   Between two calls, check if there is not a transfer to add/remove, and process completed requests */
        /* while((CURLM_CALL_MULTI_PERFORM == l_curl_status) && SYSTEM_STATUS_IS_OK(l_status)) */

#if 0
        /*CQ1272062 - add the delay before performing , without any delay CPU utilization is more */
        if (queueHandle->runningHandles > 0)
        {
            AddDelayBeforeProcessing (queueHandle);
        }
#endif 

        if((CURLM_CALL_MULTI_PERFORM == l_curl_status)
            && SYSTEM_STATUS_IS_OK(queueHandle->queue_handle_status))
        {
            call_itc = true;
            new_itc_event = HTTP_ASYNC_ITC_EVENT_PERFORM;
        }
        /* Then, wait for events on fd or heartbeat alarm to be triggered */
        else if ((queueHandle->runningHandles > 0) && SYSTEM_STATUS_IS_OK(queueHandle->queue_handle_status))
        {
            HTTP_ASYNC_Update_Fds_To_Monitor(queueHandle);
        } /* if (queueHandle->runningHandles > 0 && SYSTEM_STATUS_IS_OK(status)) */
        else
        {
            /* Misra */
        }

        /* If a serious error occurs, interrupt all transfers and notify the error to the user */
        if (!SYSTEM_STATUS_IS_OK(queueHandle->queue_handle_status))
        {
            call_itc = true;
            new_itc_event = HTTP_ASYNC_ITC_EVENT_RESET;
        }
    }

    /* Send the latest itc (if any) to worker */
    if(true == call_itc)
    {
        (void)memset(&l_msg2,0,sizeof(HTTP_ASYNC_ITC_msg_t));
        l_status = SYSTEMITC_API_PostEvent(&queueHandle->itc_worker,
                                         (uint32_t)new_itc_event,
                                         &l_msg2,
                                         l_msg2_size);

        DBG_PRINT_EV(("Posted Event %#x in itc_worker (status : %#x)",new_itc_event,l_status));
    }
}

#ifdef USE_HTTP_SAC
static void HTTP_ASYNC_Worker_ITC_Event_Encrypted(HTTP_ASYNC_Handle_t *queueHandle,
                                                  HTTP_API_Handle_t *sessionHandle,
                                                  SYSTEM_STATUS status)
{
    downloadElem_t *l_elem = NULL;
    HTTP_ASYNC_ITC_msg_t l_msg2;
    uint32_t l_msg2_size = sizeof(HTTP_ASYNC_ITC_msg_t);
    SYSTEM_STATUS   l_status = HTTP_API_E_OK; /* Internal status */

    DBG_ENTER(("HTTP_ASYNC_Worker_ITC_Event_Encrypted"));

    (void)l_status;
    (void)sessionHandle;

    HTTP_ASYNC_MutexLock(queueHandle);

    l_elem = HTTP_ASYNC_FindElem(queueHandle, sessionHandle);
    if (NULL != l_elem)
    {
        l_elem->isEncryptingDecrypting = false;

        if(!SYSTEM_STATUS_IS_OK(status))
        {
            l_elem->state = HTTP_ASYNC_STATE_CANCELED;
            l_elem->isCanceledInternal = true;
            l_elem->original_status = status;
        }

        if(HTTP_ASYNC_STATE_CANCELED != l_elem->state)
        {
            l_elem->state = HTTP_ASYNC_STATE_ENCRYPTED;
        }

        /* Post itc */
        (void)memset(&l_msg2,0,sizeof(HTTP_ASYNC_ITC_msg_t));
        l_status = SYSTEMITC_API_PostEvent(&queueHandle->itc_worker,
                                           (uint32_t)HTTP_ASYNC_ITC_EVENT_PERFORM,
                                           &l_msg2,
                                           l_msg2_size);

        DBG_PRINT_EV(("Posted Event HTTP_ASYNC_ITC_EVENT_PERFORM in itc_worker (status : %#x)",l_status));
    }

    HTTP_ASYNC_MutexUnlock(queueHandle);
}

static void HTTP_ASYNC_Worker_ITC_Event_Decrypted(HTTP_ASYNC_Handle_t *queueHandle,
                                                  HTTP_API_Handle_t *sessionHandle,
                                                  SYSTEM_STATUS status,
                                                  HTTP_SAC_Multipart_Data_t * multipart_data)
{
    downloadElem_t *l_elem = NULL;
    HTTP_ASYNC_ITC_msg_t l_msg2;
    uint32_t l_msg2_size = sizeof(HTTP_ASYNC_ITC_msg_t);
    SYSTEM_STATUS   l_status = HTTP_API_E_OK; /* Internal status */
    CURLcode       l_curl_status = CURLE_OK;  /* Libcurl status */

    DBG_ENTER(("HTTP_ASYNC_Worker_ITC_Event_Decrypted"));

    (void)l_status;
    (void)l_curl_status;

    HTTP_ASYNC_MutexLock(queueHandle);

    l_elem = HTTP_ASYNC_FindElem(queueHandle, sessionHandle);
    if (NULL != l_elem)
    {
        l_elem->isEncryptingDecrypting = false;

        if(!SYSTEM_STATUS_IS_OK(status))
        {
            l_elem->state = HTTP_ASYNC_STATE_CANCELED;
            l_elem->isCanceledInternal = true;
            l_elem->original_status = status;
        }

        if(false == l_elem->isMultipart)
        {
            if(HTTP_ASYNC_STATE_CANCELED != l_elem->state)
            {
                l_elem->state = HTTP_ASYNC_STATE_DECRYPTED;
            }
        }
        else
        {
            /* Call the client callback */
            if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_HandleAsyncPartProcessing(l_elem->sac_handle,
                                                                                   multipart_data))))
            {
                DBG_PRINT_E(("HTTP_SAC_HandleAsyncPartProcessing failed (status : %#x)",l_status));
            }

            /* Destroy the data node */
            if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_DestroyPart(l_elem->sac_handle,
                                                                     multipart_data))))
            {
                DBG_PRINT_E(("HTTP_SAC_DestroyPart failed (status : %#x)",l_status));
            }

            if(CURLE_OK != (l_curl_status = curl_easy_pause((CURL *)sessionHandle,
                                                            (int)CURLPAUSE_RECV_CONT)))

            {
                DBG_PRINT_F(("curl_easy_pause(CURLPAUSE_RECV_CONT) failed (status : %d)",l_curl_status));
                l_elem->state = HTTP_ASYNC_STATE_CANCELED;
                l_elem->isCanceledInternal = true;
            }
        }

        /* Post itc */
        (void)memset(&l_msg2,0,sizeof(HTTP_ASYNC_ITC_msg_t));
        l_status = SYSTEMITC_API_PostEvent(&queueHandle->itc_worker,
                                           (uint32_t)HTTP_ASYNC_ITC_EVENT_PERFORM,
                                           &l_msg2,
                                           l_msg2_size);

        DBG_PRINT_EV(("Posted Event HTTP_ASYNC_ITC_EVENT_PERFORM in itc_worker (status : %#x)",l_status));
    }

    HTTP_ASYNC_MutexUnlock(queueHandle);
}
#endif

static void HTTP_ASYNC_Worker_ITC_Event_Reset(HTTP_ASYNC_Handle_t *queueHandle)
{
#ifdef USE_HTTP_SAC
    HTTP_ASYNC_ITC_msg_t l_msg2;
    uint32_t l_msg2_size = sizeof(HTTP_ASYNC_ITC_msg_t);
    SYSTEM_STATUS   l_status = HTTP_API_E_OK; /* Internal status */
#endif

    DBG_ENTER(("HTTP_ASYNC_Worker_ITC_Event_Reset"));

#ifdef USE_HTTP_SAC
    (void)l_status;

    if(true == queueHandle->encodingThreadStarted)
    {
        (void)memset(&l_msg2,0,sizeof(HTTP_ASYNC_ITC_msg_t));
        if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_PostEvent(&queueHandle->itc_encoding,
                                                                    (uint32_t)HTTP_ASYNC_ITC_EVENT_RESET,
                                                                    &l_msg2,
                                                                    l_msg2_size))))
        {
            DBG_PRINT_E(("SYSTEMITC_API_PostEvent failed (status : %#x)",l_status));
        }
        else
        {
            /* Wait for encoding thread to reset */
            (void)sem_wait(&queueHandle->http_reset_sem);
        }
    }
#endif

    /* Reset all downloads */
    (void)HTTP_ASYNC_Terminate_All_Dls(queueHandle);

    /* Reset some queue handle values */
    queueHandle->runningHandles = 0;
    queueHandle->queue_handle_status = HTTP_API_E_OK;
}

static void HTTP_ASYNC_Worker_ITC_Event_Reset_And_Close(HTTP_ASYNC_Handle_t *queueHandle, bool internal_event)
{
#ifdef USE_HTTP_SAC
    HTTP_ASYNC_ITC_msg_t l_msg2;
    uint32_t l_msg2_size = sizeof(HTTP_ASYNC_ITC_msg_t);
    SYSTEM_STATUS   l_status = HTTP_API_E_OK; /* Internal status */
#endif

    DBG_ENTER(("HTTP_ASYNC_Worker_ITC_Event_Reset_And_Close"));

#ifdef USE_HTTP_SAC
    (void)l_status;

    if(true == queueHandle->encodingThreadStarted)
    {
        (void)memset(&l_msg2,0,sizeof(HTTP_ASYNC_ITC_msg_t));
        if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_PostEvent(&queueHandle->itc_encoding,
                                                                    (uint32_t)HTTP_ASYNC_ITC_EVENT_RESET,
                                                                    &l_msg2,
                                                                    l_msg2_size))))
        {
            DBG_PRINT_E(("SYSTEMITC_API_PostEvent failed (status : %#x)",l_status));
        }
        else
        {
            /* Wait for encoding thread to reset */
            (void)sem_wait(&queueHandle->http_reset_sem);
        }
    }
#endif

    /* Reset all downloads at tcp level*/
    (void)HTTP_ASYNC_Reset_Multi(queueHandle);

    /* Reset some queue handle values */
    queueHandle->runningHandles = 0;
    queueHandle->queue_handle_status = HTTP_API_E_OK;

    if(!internal_event)
    {
    	/* Post the queue semaphore */
        DBG_PRINT_W(("Posting queueHandle->http_sem from HTTP_ASYNC_Worker_ITC_Event_Reset_And_Close"));
    	(void)sem_post(&queueHandle->http_sem);
    }
}

static void HTTP_ASYNC_Worker_ITC_Event_Stop(HTTP_ASYNC_Handle_t *queueHandle)
{
#ifdef USE_HTTP_SAC
    HTTP_ASYNC_ITC_msg_t l_msg2;
    char * encoding_thread_return = NULL;
    uint32_t l_msg2_size = sizeof(HTTP_ASYNC_ITC_msg_t);
#endif
    SYSTEM_STATUS   l_status = HTTP_API_E_OK; /* Internal status */
    HTTP_ASYNC_MultiClientsThread_t *shared_thread = NULL;
    int l_read_fd = -1;

    DBG_ENTER(("HTTP_ASYNC_Worker_ITC_Event_Stop"));

    (void)l_status;

#ifdef USE_HTTP_SAC
    if(true == queueHandle->encodingThreadStarted)
    {
        /* End encoding thread */
        (void)memset(&l_msg2,0,sizeof(HTTP_ASYNC_ITC_msg_t));
        DBG_PRINT_EV(("Post Event HTTP_ASYNC_ITC_EVENT_STOP in itc_encoding"));
        if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_PostEvent(&queueHandle->itc_encoding,
                                                                    (uint32_t)HTTP_ASYNC_ITC_EVENT_STOP,
                                                                    &l_msg2,
                                                                    l_msg2_size))))
        {
            DBG_PRINT_E(("SYSTEMITC_API_PostEvent failed (status : %#x)",l_status));
        }
        else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_THR_Join(&queueHandle->encoding_thread,
                                                                     (void **)&encoding_thread_return))))
        {
            DBG_PRINT_F(("SYSTEMUTIL_THR_Join failed (status : %#x)",l_status));
        }
        else
        {
           /* Destroy ITC queue */
           if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_DeleteEventQueue(&queueHandle->itc_encoding))))
           {
              DBG_PRINT_E(("SYSTEMITC_API_DeleteEventQueue failed (status : %#x)", l_status));
           }
           queueHandle->encodingThreadStarted = false;
        }
    }
#endif

    /* Destroy the remaining downloads elements and SAC*/
    (void)HTTP_ASYNC_Terminate_All_Dls(queueHandle);

    /* Do not process new itc event from now */
    queueHandle->queue_stopped = true;

    shared_thread = (HTTP_ASYNC_MultiClientsThread_t*)(queueHandle->shared_thread);
    /* Get itc read fd */
    if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_GetFileDescriptor(&queueHandle->itc_worker,&l_read_fd))))
    {
        DBG_PRINT_E(("SYSTEMITC_API_GetFileDescriptor failed for queueHandle->itc_worker (status : %#x)", l_status));
    }

    /* Remove monitoring on itc fd */
    if(!SYSTEM_STATUS_IS_OK((l_status = http_scheduler_del_fd_to_monitor(shared_thread->sched_hdl,l_read_fd,false))))
    {
        DBG_PRINT_E(("http_scheduler_del_fd_to_monitor failed (status : %#x)", l_status));
    }

    /* Initiate the termination of scheduler and worker thread */
    DBG_PRINT_I(("Posting queueHandle->http_sem from HTTP_ASYNC_Worker_ITC_Event_Stop"));
    (void)sem_post(&queueHandle->http_sem);
}

static void HTTP_ASYNC_TransferProcessingTerminatedDls(HTTP_ASYNC_Handle_t *queueHandle,
                                                       downloadElem_t *l_elem,
                                                       CURLMcode * curl_status,
                                                       HTTP_API_ASYNC_Event_t * event,
                                                       SYSTEM_STATUS * ret,
                                                       SYSTEM_STATUS * ret_status)
{
    CURLMsg *l_msg;
    int l_msgs_in_queue = 0;
    CURLcode l_dl_status = CURLE_OK;
    CURLMcode l_curl_status = *curl_status;  /* libcurl status */
    HTTP_API_ASYNC_Event_t l_event = *event;
    SYSTEM_STATUS   l_ret = *ret;  /* client callback status */
    SYSTEM_STATUS   l_ret_status = *ret_status;  /* return status */

    DBG_ENTER(("HTTP_ASYNC_TransferProcessingTerminatedDls"));

    do
    {
        /* Loop to process all messages */
        l_msg = curl_multi_info_read(queueHandle->multiHandle, &l_msgs_in_queue);

        if (l_msg != NULL)
        {
            HTTP_ASYNC_MutexLock(queueHandle);

            l_elem = HTTP_ASYNC_FindElem(queueHandle, l_msg->easy_handle);

            if (NULL != l_elem)
            {
                l_dl_status = l_msg->data.result;
                l_curl_status = curl_multi_remove_handle(queueHandle->multiHandle, l_msg->easy_handle);
                if (CURLM_OK != l_curl_status)
                {
                    l_event = HTTP_API_ASYNC_EVENT_ERROR;
                    l_ret = ConvErrorCodeLib2HTTP( (uint8_t)l_curl_status);

                    DBG_PRINT_F(("Cannot remove easy handle %#x from multi handle %#x: status %#x",
                            l_msg->easy_handle, queueHandle->multiHandle, l_ret));

                    l_ret_status = HTTP_API_E_INTERNAL_ERROR; /* Exit */
                }
                else
                {
                    if (l_elem->state == HTTP_ASYNC_STATE_ACTIVE)
                    {
                        DBG_PRINT_I(("Download finished in easy handle %#x with status %d", l_msg->easy_handle, l_dl_status));
                        if (CURLE_OK != l_dl_status)
                        {
                            l_event = HTTP_API_ASYNC_EVENT_ERROR;
                            l_ret = ConvErrorCodeLib2HTTP( (uint8_t)l_dl_status);
                        }
                        else
                        {
                            l_event = HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED;
                            l_ret = HTTP_API_E_OK;
                        }
                    }
                    else if (l_elem->state == HTTP_ASYNC_STATE_CANCELED)
                    {
                        DBG_PRINT_I(("Download CANCELLED in easy handle %#x", l_msg->easy_handle));
                        l_ret = HTTP_API_E_OK;
                        if(true == l_elem->isCanceledInternal)
                        {
                            l_event = HTTP_API_ASYNC_EVENT_ERROR;
                        }
                        else
                        {
                            l_event = HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED;
                        }
                    }
                    else
                    {
                        DBG_PRINT_F(("Download element is not in ACTIVE or CANCELED state for easy handle %#x! (%d)",
                                l_msg->easy_handle, l_elem->state));

                        l_event = HTTP_API_ASYNC_EVENT_ERROR;
                        l_ret = HTTP_API_E_INTERNAL_ERROR;
                        l_ret_status = HTTP_API_E_INTERNAL_ERROR; /* Exit */
                    }
                }

                l_elem->post_process_event = l_event;
                l_elem->post_process_status = l_ret;
            }
            else
            {
                DBG_PRINT_F(("Cannot get download information for handle %#x.", l_msg->easy_handle));

                l_ret_status = HTTP_API_E_INTERNAL_ERROR; /* Exit */
            }
            HTTP_ASYNC_MutexUnlock(queueHandle);
        }
        else
        {
            HTTP_ASSERT((l_msgs_in_queue == 0));  /* DEBUG and !TEST only*/
            l_msgs_in_queue = 0;                  /* Exit */
        }
    }
    while ((HTTP_API_E_OK == l_ret_status) && (l_msgs_in_queue != 0));

    if (!SYSTEM_STATUS_IS_OK(l_ret_status))
    {
        DBG_PRINT_E(("There are still %d messages that won't be treated...", l_msgs_in_queue));
    }

    *ret = l_ret;
    *event = l_event;
    *ret_status = l_ret_status;
    *curl_status = l_curl_status;
}

static void HTTP_ASYNC_TransferProcessingCancelState(HTTP_ASYNC_Handle_t *queueHandle,
                                                     CURLMcode * curl_status,
                                                     downloadElem_t *l_elem,
                                                     uint32_t i,
                                                     SYSTEM_STATUS * ret,
                                                     bool * notify,
                                                     HTTP_API_ASYNC_Event_t * event)
{
    SYSTEM_STATUS   l_ret = *ret;  /* client callback status */
    SYSTEM_STATUS   l_status = HTTP_API_E_OK;   /* internal status */
    CURLMcode  l_curl_status = *curl_status;  /* curl status */
    bool l_notify = *notify;
    HTTP_API_ASYNC_Event_t l_event = *event;
#ifdef USE_HTTP_SAC
    bool isDecrypting = false;
#endif

    DBG_ENTER(("HTTP_ASYNC_TransferProcessingCancelState"));

    (void)queueHandle;

    l_curl_status = curl_multi_remove_handle(queueHandle->multiHandle, l_elem->sessionHandle);
    if ((CURLM_OK == l_curl_status) || (l_curl_status == CURLM_BAD_EASY_HANDLE))
    {
        if (l_curl_status == CURLM_BAD_EASY_HANDLE)
        {
            /* CURLM_BAD_EASY_HANDLE is not and error here. (We're removing an easy Handle not yet inserted in the multi handle) */
            DBG_PRINT_I(("Session handle %#x not inserted into multi handle. Download on position %d cancelled before.",
                    l_elem->sessionHandle, i));
        }
    }
    else
    {
        l_status = ConvErrorCodeLib2HTTP( (uint8_t)l_curl_status);
        DBG_PRINT_F(("Cannot remove easy handle %#x from multi handle %#x: status %#x",
                l_elem->sessionHandle, queueHandle->multiHandle, l_status));
    }

#ifdef USE_HTTP_SAC
    /* Is SAC */
    if(true == l_elem->isSAC)
    {
        if(false == l_elem->isMultipart)
        {
            /* Is encrypting/decrypting */
            if(false == l_elem->isEncryptingDecrypting)
            {
                /* Reset client params and destroy SAC */
                if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Clean_Destroy(l_elem->sac_handle))))
                {
                    DBG_PRINT_E(("HTTP_SAC_Clean_Destroy failed (status : %#x)",l_status));
                }
                else
                {
                    l_elem->sac_handle = NULL;
                }

                /* Notify canceled */
                l_notify = true;
                l_ret = l_status;
                if(true == l_elem->isCanceledInternal)
                {
                    l_event = HTTP_API_ASYNC_EVENT_ERROR;
                    l_ret = HTTP_API_E_INTERNAL_ERROR;
                }
                else
                {
                    l_event = HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED;
                }
            }
        }
        else
        {
            /* If no multipart data is decrypting at this step, cleanup and notify.*/
            (void)HTTP_SAC_Is_Decrypting(l_elem->sac_handle,
                                         &isDecrypting);
            if(false == isDecrypting)
            {
                /* Cleanup */
                if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Clean_Destroy(l_elem->sac_handle))))
                {
                    DBG_PRINT_E(("HTTP_SAC_Clean_Destroy failed (status : %#x)",l_status));
                }
                else
                {
                    l_elem->sac_handle = NULL;
                }

                /* Notify canceled */
                l_notify = true;
                l_ret = l_status;
                if(true == l_elem->isCanceledInternal)
                {
                    l_event = HTTP_API_ASYNC_EVENT_ERROR;
                    l_ret = HTTP_API_E_INTERNAL_ERROR;
                }
                else
                {
                    l_event = HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED;
                }
            }
        }
    }
    else
    {
#endif
        /* Notify canceled */
        l_notify = true;
        l_ret = l_status;
        if(true == l_elem->isCanceledInternal)
        {
            l_event = HTTP_API_ASYNC_EVENT_ERROR;
            l_ret = HTTP_API_E_INTERNAL_ERROR;
        }
        else
        {
            l_event = HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED;
        }
#ifdef USE_HTTP_SAC
    }
#endif

    *curl_status = l_curl_status;
    *ret = l_ret;
    *notify = l_notify;
    *event = l_event;
}

static void HTTP_ASYNC_TransferProcessingPendingState(HTTP_ASYNC_Handle_t *queueHandle,
                                                      downloadElem_t *l_elem,
                                                      int idx,
                                                      bool * notify,
                                                      HTTP_API_ASYNC_Event_t * event,
                                                      SYSTEM_STATUS * ret,
                                                      CURLMcode * curl_status,
                                                      SYSTEM_STATUS * ret_status)
{
    SYSTEM_STATUS   l_status = HTTP_API_E_OK;           /* internal status */
#ifdef USE_HTTP_SAC
    bool isSessionValid = FALSE;
#endif
    bool l_notify = *notify;
    HTTP_API_ASYNC_Event_t l_event = *event;
    SYSTEM_STATUS   l_ret = *ret;                       /* client callback status */
    CURLMcode  l_curl_status = *curl_status;            /* curl status */
    SYSTEM_STATUS l_ret_status = *ret_status;           /* return status */
    HTTP_ASYNC_ITC_msg_t l_msg;                         /* Post message */
    uint32_t l_msg_size = sizeof(HTTP_ASYNC_ITC_msg_t); /* Message size */

    DBG_ENTER(("HTTP_ASYNC_TransferProcessingPendingState"));

    (void)l_status;

#ifdef USE_HTTP_SAC
    /* Is session valid */
    if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_CheckSessionValidity(l_elem->sessionHandle,
                                                                      l_elem->isSAC,
                                                                      &isSessionValid))))
    {
        DBG_PRINT_E(("Cannot know if session is valid : by default it is not"));

        /* Notify event error */
        l_notify = true;
        l_event  = HTTP_API_ASYNC_EVENT_ERROR;
        l_ret    = HTTP_API_E_INTERNAL_ERROR;
    }
    else if(false == isSessionValid)
    {
        /* Notify event error */
        l_notify = true;
        l_event  = HTTP_API_ASYNC_EVENT_ERROR;
        l_ret    = HTTP_API_E_INTERNAL_ERROR;
    }
    /* Is security mode coherent */
    else if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Prepare_SAC_Handle(queueHandle,
                                                                         l_elem->sessionHandle,
                                                                         &l_elem->isSAC,
                                                                         (HTTP_SAC_Handle_t **)&l_elem->sac_handle))))
    {
        DBG_PRINT_E(("HTTP_SAC_Prepare_SAC_Handle failed (status : %#x)",l_status));

        /* Notify event error */
        l_notify = true;
        l_event  = HTTP_API_ASYNC_EVENT_ERROR;
        l_ret    = HTTP_API_E_INTERNAL_ERROR;
    }
    else if(false == l_elem->isSAC)
    {
#endif
        /* Add easy handle to multi */
        /* Now add the easy handle to the multi queue handle */
        l_curl_status = curl_multi_add_handle(queueHandle->multiHandle, l_elem->sessionHandle);

        if(CURLM_OK != l_curl_status)
        {
            DBG_PRINT_E(("Cannot add session handle %#x to multi handle %#x, error = %d",
                    l_elem->sessionHandle, queueHandle->multiHandle, l_curl_status));
            l_status = ConvErrorCodeLib2HTTP((uint8_t)l_curl_status);

            l_ret_status = HTTP_API_E_INTERNAL_ERROR;

            /* Notify event error */
            l_notify = true;
            l_event = HTTP_API_ASYNC_EVENT_ERROR;
            l_ret = HTTP_API_E_INTERNAL_ERROR;
        }
        else
        {
            DBG_PRINT_I(("Session handle %#x added to multi handle %#x. Position in download table = %d",
                    l_elem->sessionHandle, queueHandle->multiHandle, idx));
            l_elem->state = HTTP_ASYNC_STATE_ACTIVE;
            /* nothing to notify */
        }
#ifdef USE_HTTP_SAC
    }
    else
    {
        /* Check if the encoding thread must be started */
        if(false == queueHandle->encodingThreadStarted)
        {
            /* Launch the encoding thread */
            if (!SYSTEM_STATUS_IS_OK((l_status = HTTP_ASYNC_CreateEncodingThread (queueHandle,
                                                                                  DEFAULT_ENCODING_THR_PRIO))))
            {
                DBG_PRINT_F(("Cannot init Encoding thread: status = %#x",l_status));
                /* Notify event error */
                l_notify = true;
                l_event  = HTTP_API_ASYNC_EVENT_ERROR;
                l_ret    = HTTP_API_E_INTERNAL_ERROR;
            }
            else
            {
                /* Encoding Thread Started */
                queueHandle->encodingThreadStarted = true;
            }
        }
        if (l_ret == HTTP_API_E_OK)
        {
            l_elem->state = HTTP_ASYNC_STATE_ENCRYPTING;
            (void)memset(&l_msg,0,sizeof(HTTP_ASYNC_ITC_msg_t));
            l_msg.sessionHandle = l_elem->sessionHandle;
            l_msg.sac_handle   = l_elem->sac_handle;
            if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_PostEvent(&(queueHandle->itc_encoding),
                                                                        (uint32_t)HTTP_ASYNC_ITC_EVENT_ENCRYPTING,
                                                                        &l_msg,
                                                                        l_msg_size))))
            {
                l_notify = true;
                l_event  = HTTP_API_ASYNC_EVENT_ERROR;
                l_ret    = HTTP_API_E_INTERNAL_ERROR;
                DBG_PRINT_E(("SYSTEMITC_API_PostEvent failed (status : %#x)",l_status));
            }
            else
            {
                l_elem->isEncryptingDecrypting = true;
                DBG_PRINT_EV(("Posted Event HTTP_ASYNC_ITC_EVENT_ENCRYPTING in itc_worker"));
            }
        }
    }
#endif

   *notify = l_notify;
   *event = l_event;
   *ret = l_ret;
   *curl_status = l_curl_status;
   *ret_status = l_ret_status;
}

static void HTTP_ASYNC_TransferProcessingActiveState(HTTP_ASYNC_Handle_t *queueHandle,
                                                     downloadElem_t *l_elem,
                                                     bool * notify,
                                                     HTTP_API_ASYNC_Event_t * event,
                                                     SYSTEM_STATUS * ret)
{
    SYSTEM_STATUS   l_status = HTTP_API_E_OK;   /* internal status */
    bool l_notify = *notify;
    HTTP_API_ASYNC_Event_t l_event = *event;
    SYSTEM_STATUS   l_ret = *ret;  /* client callback status */
#ifdef USE_HTTP_SAC
    bool isSessionValid = false;
    HTTP_ASYNC_ITC_msg_t l_msg2;
    uint32_t l_msg2_size = sizeof(HTTP_ASYNC_ITC_msg_t);
    bool isDecrypting = false;
#endif

    DBG_ENTER(("HTTP_ASYNC_TransferProcessingActiveState"));

    (void)queueHandle;
    (void)l_status;

#ifdef USE_HTTP_SAC
    /* Is session valid */
    if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_CheckSessionValidity(l_elem->sessionHandle,
                                                                      l_elem->isSAC,
                                                                      &isSessionValid))))
    {
        DBG_PRINT_E(("HTTP_SAC_CheckSessionValidity (status : %#x)",l_status));

        /* Notify event error */
        l_notify = true;
        l_event = HTTP_API_ASYNC_EVENT_ERROR;
        l_ret = HTTP_API_E_INTERNAL_ERROR;
    }
    /* Is SAC */
    else if((true == l_elem->isSAC) && (HTTP_API_ASYNC_EVENT_ERROR != l_elem->post_process_event))
    {
        if(false == l_elem->isMultipart)
        {
            if(false == isSessionValid)
            {
                /* Cannot be encrypting or decrypting here */
                /* Reset client params and destroy SAC */
                if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Clean_Destroy(l_elem->sac_handle))))
                {
                    DBG_PRINT_E(("HTTP_SAC_Clean_Destroy failed (status : %#x)",l_status));
                }
                else
                {
                    l_elem->sac_handle = NULL;
                }

                /* Notify event error */
                l_notify = true;
                l_event = HTTP_API_ASYNC_EVENT_ERROR;
                l_ret = HTTP_API_E_INTERNAL_ERROR;
            }
            else
            {
                /* Send itc DECRYPTING to encoding thread and change state to DECRYPTING */
                (void)memset(&l_msg2,0,sizeof(HTTP_ASYNC_ITC_msg_t));
                l_msg2.sessionHandle = l_elem->sessionHandle;
                if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_PostEvent(&queueHandle->itc_encoding,
                                                                            (uint32_t)HTTP_ASYNC_ITC_EVENT_DECRYPTING,
                                                                            &l_msg2,
                                                                            l_msg2_size))))
                {
                    DBG_PRINT_E(("SYSTEMITC_API_PostEvent failed (status : %#x)",l_status));

                    /* Notify event error */
                    l_notify = true;
                    l_event = HTTP_API_ASYNC_EVENT_ERROR;
                    l_ret = HTTP_API_E_INTERNAL_ERROR;
                }
                else
                {
                    DBG_PRINT_EV(("Posted Event HTTP_ASYNC_ITC_EVENT_DECRYPTING in itc_encoding"));

                    l_elem->isEncryptingDecrypting = true;

                    /* Change state to DECRYPTING */
                    l_elem->state = HTTP_ASYNC_STATE_DECRYPTING;
                }
            }
        }
        /* Multipart processing */
        else
        {
            /* Decrypt all remaining buffers */
            (void)HTTP_SAC_TriggerDecrypt(l_elem->sac_handle);

            /* If no multipart data is decrypting at this step, cleanup and notify.*/
            (void)HTTP_SAC_Is_Decrypting(l_elem->sac_handle,
                                         &isDecrypting);
            if(false == isDecrypting)
            {
                /* Cleanup */
                if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Clean_Destroy(l_elem->sac_handle))))
                {
                    DBG_PRINT_E(("HTTP_SAC_Clean_Destroy failed (status : %#x)",l_status));
                }
                else
                {
                    l_elem->sac_handle = NULL;
                }

                /* Notify */
                l_notify = true;
                if(false == isSessionValid)
                {
                    l_event = HTTP_API_ASYNC_EVENT_ERROR;
                    l_ret = HTTP_API_E_INTERNAL_ERROR;
                }
            }
        }
    }
    else
    {
#endif
        l_notify = true;
#ifdef USE_HTTP_SAC
        if(false == isSessionValid)
        {
            l_event = HTTP_API_ASYNC_EVENT_ERROR;
            l_ret = HTTP_API_E_INTERNAL_ERROR;
        }
    }
#endif

    *notify = l_notify;
    *event = l_event;
    *ret = l_ret;
}

#ifdef USE_HTTP_SAC
static void HTTP_ASYNC_Encoding_ITC_Encrypting(HTTP_ASYNC_Handle_t *queueHandle,
                                                           HTTP_API_Handle_t *sessionHandle,
                                                           HTTP_SAC_Handle_t * sac_handle)
{
    HTTP_ASYNC_ITC_msg_t l_msg2;
    uint32_t l_msg2_size = sizeof(HTTP_ASYNC_ITC_msg_t);
    SYSTEM_STATUS   l_status = HTTP_API_E_OK; /* Internal status */

    DBG_ENTER(("HTTP_ASYNC_Encoding_ITC_Encrypting"));

    (void)l_status;
    (void)queueHandle;

    /* If there are data to upload, do it here */
    if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Prepare_Upload_Data(sac_handle))))
    {
        DBG_PRINT_E(("HTTP_SAC_Prepare_Upload_Data failed, status = %#x", l_status));
    }
    else if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_ProcessEncryption(sessionHandle))))
    {
        DBG_PRINT_E(("HTTP_SAC_ProcessEncryption failed (status : %#x)",l_status));
    }
    else
    {

    }
    (void)memset(&l_msg2,0,sizeof(HTTP_ASYNC_ITC_msg_t));
    l_msg2.sessionHandle = sessionHandle;
    l_msg2.status = l_status;
    l_status = SYSTEMITC_API_PostEvent(&queueHandle->itc_worker,
                                       (uint32_t)HTTP_ASYNC_ITC_EVENT_ENCRYPTED,
                                       &l_msg2,
                                       l_msg2_size);

    DBG_PRINT_EV(("Posted Event HTTP_ASYNC_ITC_EVENT_ENCRYPTED in itc_worker (status : %#x)",l_status));
}

static void HTTP_ASYNC_Encoding_ITC_Decrypting(HTTP_ASYNC_Handle_t *queueHandle,
                                               HTTP_API_Handle_t *sessionHandle,
                                               HTTP_SAC_Multipart_Data_t * multipart_data)

{
    HTTP_ASYNC_ITC_msg_t l_msg2;
    uint32_t l_msg2_size = sizeof(HTTP_ASYNC_ITC_msg_t);
    SYSTEM_STATUS   l_status = HTTP_API_E_OK; /* Internal status */

    DBG_ENTER(("HTTP_ASYNC_Encoding_ITC_Decrypting"));

    (void)l_status;
    (void)queueHandle;

    if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_ProcessDecryption(sessionHandle,
                                                                   multipart_data))))
    {
        DBG_PRINT_E(("HTTP_SAC_ProcessDecryption failed (status : %#x)",l_status));
    }

    (void)memset(&l_msg2,0,sizeof(HTTP_ASYNC_ITC_msg_t));
    l_msg2.sessionHandle = sessionHandle;
    l_msg2.status = l_status;
    l_msg2.multipart_data = multipart_data;

    l_status = SYSTEMITC_API_PostEvent(&queueHandle->itc_worker,
                                       (uint32_t)HTTP_ASYNC_ITC_EVENT_DECRYPTED,
                                       &l_msg2,
                                       l_msg2_size);

    DBG_PRINT_EV(("Posted Event HTTP_ASYNC_ITC_EVENT_DECRYPTED in itc_worker (status : %#x)",l_status));
}

static void HTTP_ASYNC_Encoding_ITC_Reset(HTTP_ASYNC_Handle_t *queueHandle)
{
    HTTP_ASYNC_ITC_msg_t l_msg2;
    uint32_t l_msg2_size = sizeof(HTTP_ASYNC_ITC_msg_t);
    HTTP_ASYNC_ITC_event_t event = HTTP_ASYNC_ITC_EVENT_UNDEF;

    DBG_ENTER(("HTTP_ASYNC_Encoding_ITC_Reset"));

    /* Read all remaining ITC */
    while(SYSTEM_STATUS_IS_OK((SYSTEMITC_API_PendEvent(&queueHandle->itc_encoding,
                                                       5))))
    {
        (void)SYSTEMITC_API_ReadEvent(&queueHandle->itc_encoding,
                                      (uint32_t *)&event,
                                      &l_msg2,
                                      &l_msg2_size);
    }

    /* Tell the worker thread that it can go on */
    (void)sem_post(&queueHandle->http_reset_sem);
}

static void HTTP_ASYNC_Encoding_ITC_Stop(HTTP_ASYNC_Handle_t *queueHandle)
{
    HTTP_ASYNC_ITC_msg_t l_msg2;
#ifdef ENABLE_LP64_SUPPORT
    size_t l_msg2_size = sizeof(HTTP_ASYNC_ITC_msg_t);
    uintptr_t event = HTTP_ASYNC_ITC_EVENT_UNDEF;
#else
    uint32_t l_msg2_size = sizeof(HTTP_ASYNC_ITC_msg_t);
    HTTP_ASYNC_ITC_event_t event = HTTP_ASYNC_ITC_EVENT_UNDEF;
#endif /*ENABLE_LP64_SUPPORT*/

    DBG_ENTER(("HTTP_ASYNC_Encoding_ITC_Stop"));

    /* Read all remaining ITC */
    while(SYSTEM_STATUS_IS_OK((SYSTEMITC_API_PendEvent(&queueHandle->itc_encoding,
                                                       5))))
    {
        (void)SYSTEMITC_API_ReadEvent(&queueHandle->itc_encoding,
#ifdef ENABLE_LP64_SUPPORT
                                      &event,
#else
                                      (uint32_t *)&event,
#endif /*ENABLE_LP64_SUPPORT*/

                                      &l_msg2,
                                      &l_msg2_size);
    }
}

static void HTTP_ASYNC_TransferProcessingEncryptingState(HTTP_ASYNC_Handle_t *queueHandle,
                                                         downloadElem_t *l_elem,
                                                         int idx,
                                                         bool * notify,
                                                         HTTP_API_ASYNC_Event_t * event,
                                                         SYSTEM_STATUS * ret,
                                                         CURLMcode * curl_status,
                                                         SYSTEM_STATUS * ret_status)
{
    SYSTEM_STATUS   l_status = HTTP_API_E_OK;   /* internal status */
    bool isSessionValid = false;
    bool l_notify = *notify;
    HTTP_API_ASYNC_Event_t l_event = *event;
    SYSTEM_STATUS   l_ret = *ret;  /* client callback status */
    CURLMcode  l_curl_status = *curl_status;  /* curl status */
    SYSTEM_STATUS l_ret_status = *ret_status; /* return status */

    DBG_ENTER(("HTTP_ASYNC_TransferProcessingEncryptingState"));

    (void)queueHandle;

    /* Is session valid */
    if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_CheckSessionValidity(l_elem->sessionHandle,
                                                                      l_elem->isSAC,
                                                                      &isSessionValid))))
    {
        DBG_PRINT_E(("Cannot know if session is valid : by default it is not"));

        /* Notify event error */
        l_notify = true;
        l_event = HTTP_API_ASYNC_EVENT_ERROR;
        l_ret = HTTP_API_E_INTERNAL_ERROR;

        l_elem->state = HTTP_ASYNC_STATE_CANCELED;
        l_elem->isCanceledInternal = true;
    }
    else if(false == isSessionValid)
    {
        DBG_PRINT_E(("Session is no longer valid, will be aborted"));

        /* Notify event error */
        l_notify = true;
        l_status = HTTP_API_E_INTERNAL_ERROR;
        l_event = HTTP_API_ASYNC_EVENT_ERROR;
        l_ret = HTTP_API_E_INTERNAL_ERROR;

        l_elem->state = HTTP_ASYNC_STATE_CANCELED;
        l_elem->isCanceledInternal = true;
    }
    else
    {
        /* Prepare SAC request */
        if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Prepare_SAC_Request(l_elem->sac_handle))))
        {
            DBG_PRINT_E(("HTTP_Prepare_SAC_Request failed (status : %#x)",l_status));

            /* Notify event error */
            l_notify = true;
            l_event = HTTP_API_ASYNC_EVENT_ERROR;
            l_ret = HTTP_API_E_INTERNAL_ERROR;

            l_elem->state = HTTP_ASYNC_STATE_CANCELED;
            l_elem->isCanceledInternal = true;
        }
        /* Now add the easy handle to the multi queue handle */
        else if(CURLM_OK != (l_curl_status = curl_multi_add_handle(queueHandle->multiHandle, l_elem->sessionHandle)))
        {
            DBG_PRINT_E(("Cannot add session handle %#x to multi handle %#x, error = %d",
                    l_elem->sessionHandle, queueHandle->multiHandle, l_curl_status));
            l_status = ConvErrorCodeLib2HTTP((uint8_t)l_curl_status);

            /* Notify event error */
            l_notify = true;
            l_event = HTTP_API_ASYNC_EVENT_ERROR;
            l_ret = HTTP_API_E_INTERNAL_ERROR;

            l_elem->state = HTTP_ASYNC_STATE_CANCELED;
            l_elem->isCanceledInternal = true;
        }
        else
        {
            DBG_PRINT_I(("Session handle %#x added to multi handle %#x. Position in download table = %d",
                    l_elem->sessionHandle, queueHandle->multiHandle, idx));
            l_elem->state = HTTP_ASYNC_STATE_ACTIVE;
            /* nothing to notify */
        }
    }

    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Clean_Destroy(l_elem->sac_handle))))
        {
            DBG_PRINT_E(("HTTP_SAC_Clean_Destroy failed, status = %#x", l_status));
            l_ret_status = l_status;
        }
    }

    *notify = l_notify;
    *event = l_event;
    *ret = l_ret;
    *curl_status = l_curl_status;
    *ret_status = l_ret_status;
}

static void HTTP_ASYNC_TransferProcessingDecryptingState(downloadElem_t *l_elem,
                                                         bool * notify,
                                                         HTTP_API_ASYNC_Event_t * event,
                                                         SYSTEM_STATUS * ret)
{
    SYSTEM_STATUS   l_status = HTTP_API_E_OK;   /* internal status */
    bool isSessionValid = false;
    bool l_notify = *notify;
    HTTP_API_ASYNC_Event_t l_event = *event;
    SYSTEM_STATUS   l_ret = *ret;  /* client callback status */

    DBG_ENTER(("HTTP_ASYNC_TransferProcessingDecryptingState"));

    (void)l_elem;
    (void)l_status;

    /* Is session valid */
    if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_CheckSessionValidity(l_elem->sessionHandle,
                                                                      l_elem->isSAC,
                                                                      &isSessionValid))))
    {
        DBG_PRINT_E(("HTTP_SAC_CheckSessionValidity (status : %#x)",l_status));

        /* Notify event error */
        l_notify = true;
        l_event = HTTP_API_ASYNC_EVENT_ERROR;
        l_ret = HTTP_API_E_INTERNAL_ERROR;
    }
    /* Prepare client response */
    else if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_SAC_Prepare_Client_Response(l_elem->sac_handle))))
    {
        DBG_PRINT_E(("HTTP_Prepare_Client_Response failed (status : %#x)",l_status));

        /* Notify event error */
        l_notify = true;
        l_event = HTTP_API_ASYNC_EVENT_ERROR;
        l_ret = HTTP_API_E_INTERNAL_ERROR;
    }
    else
    {
        l_notify = true;
    }

    *notify = l_notify;
    *event = l_event;
    *ret = l_ret;
}

#endif

/************************** public functions ***************************/
#ifdef USE_HTTP_SAC
SYSTEM_STATUS HTTP_ASYNC_CreateEncodingThread(HTTP_ASYNC_Handle_t *queueHandle,
                                              uint32_t priority)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    SYSTEM_STATUS ret_status = HTTP_API_E_INTERNAL_ERROR;
    char l_thr_name[SYSTEMUTIL_THR_MAX_NAME_SIZE] = {0};

    DBG_ENTER(("HTTP_ASYNC_CreateEncodingThread"));

    (void)l_status;

    if (!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile ( /* SYSTEMUTIL thread     */  &queueHandle->encoding_thread,
                                                                                        /* HTTP config file      */  SYSCONFIG_HTTP_FILENAME,
                                                                                        /* prefix in config file */  HTTP_ASYNC_THREAD))))
    {
        DBG_PRINT_E(("SYSTEMUTIL_THR_InitThreadParamFromConfigFile failed: status = %#x",l_status));
    }
    else if (!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_THR_SetDetachState (&queueHandle->encoding_thread,
                                                                             SYSTEMUTIL_THR_STATE_JOINABLE))))
    {
        DBG_PRINT_E(("SYSTEMUTIL_THR_SetDetachState failed: status = %#x",l_status));
    }
    else if (!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_THR_SetPriority (&queueHandle->encoding_thread,
                                                                          priority))))
    {
        DBG_PRINT_E(("SYSTEMUTIL_THR_SetPriority failed: status = %#x",l_status));
    }
    else
    {
        (void)snprintf(l_thr_name,
                       SYSTEMUTIL_THR_MAX_NAME_SIZE,
                       "HTTP_ASYNC_Encoding_%u",
                       ((HTTP_ASYNC_MultiClientsThread_t*)(queueHandle->shared_thread))->http_workerID);

        /* Create SAC ITC queue */
        l_status = SYSTEMITC_API_CreateEventQueue(&queueHandle->itc_encoding);
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
           DBG_PRINT_E(("SYSTEMITC_API_CreateEventQueue failed: status = %#x",l_status));
           ret_status = HTTP_API_E_INTERNAL_ERROR;
        }
        /* Launch thread main routine */
        else if (!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_THR_Create(/* thread             */ &queueHandle->encoding_thread,
                                                                   /* thread name        */ l_thr_name,
                                                                   /* start routine      */ HTTP_ASYNC_EncodingThreadMain,
                                                                   /* routine arguments  */ (void *)queueHandle,
                                                                   /* SYSTEMUTIL_Context */ gHTTP_ASYNC_SUCtx))))
        {
           DBG_PRINT_E(("SYSTEMUTIL_THR_Create failed: status = %#x",l_status));
            (void)SYSTEMITC_API_DeleteEventQueue(&queueHandle->itc_encoding);
        }
        else
        {
           ret_status = HTTP_API_E_OK;
        }
    }

    DBG_RETURN(("HTTP_ASYNC_CreateEncodingThread"), ret_status);
}
#endif

void *HTTP_ASYNC_WorkerThreadMain(void *args)
{
    SYSTEM_STATUS   l_status = HTTP_API_E_OK;
    HTTP_ASYNC_MultiClientsThread_t *shared_thread;

    DBG_ENTER(("HTTP_ASYNC_WorkerThreadMain"));

    (void)l_status;

    shared_thread = (HTTP_ASYNC_MultiClientsThread_t *)args;

    /* Launch scheduler */
    if(!SYSTEM_STATUS_IS_OK((l_status = http_scheduler_start(shared_thread->sched_hdl))))
    {
        DBG_PRINT_F(("http_scheduler_start failed (status : %#x)", l_status));
    }
    else
    {
        /* Misra */
    }

    DBG_PRINT_I(("Exit worker thread."));

    SYSTEMUTIL_THR_Exit((void *)&l_status);
    return NULL;
}

#ifdef USE_HTTP_SAC
void *HTTP_ASYNC_EncodingThreadMain(void *args)
{
    SYSTEM_STATUS   l_status = HTTP_API_E_OK;
    HTTP_ASYNC_Handle_t *l_queueHandle;
    bool done = 0;
    HTTP_ASYNC_ITC_msg_t l_msg;
#ifdef ENABLE_LP64_SUPPORT
    size_t l_msg_size = sizeof(HTTP_ASYNC_ITC_msg_t);
    uintptr_t event = HTTP_ASYNC_ITC_EVENT_UNDEF;
#else
    uint32_t l_msg_size = sizeof(HTTP_ASYNC_ITC_msg_t);
    HTTP_ASYNC_ITC_event_t event = HTTP_ASYNC_ITC_EVENT_UNDEF;
#endif /*ENABLE_LP64_SUPPORT*/

    DBG_ENTER(("HTTP_ASYNC_EncodingThreadMain"));

    l_queueHandle = (HTTP_ASYNC_Handle_t *)args;

    while(done != 1)
    {
        if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_PendEvent(&l_queueHandle->itc_encoding,
                                                                    SYSTEMITC_API_PEND_FOREVER))))
        {
            DBG_PRINT_E(("SYSTEMITC_API_PendEvent failed (status : %#x)",l_status));
        }
        else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_ReadEvent(&l_queueHandle->itc_encoding,
#ifdef ENABLE_LP64_SUPPORT
                                                                         &event,
#else
                                                                         (uint32_t *)&event,
#endif /*ENABLE_LP64_SUPPORT*/
                                                                         &l_msg,
                                                                         &l_msg_size))))
        {
            DBG_PRINT_E(("SYSTEMITC_API_ReadEvent failed (status : %#x)",l_status));
        }
        else
        {
            /* Misra */
            switch(event)
            {
                case HTTP_ASYNC_ITC_EVENT_ENCRYPTING:

                    DBG_PRINT_EV(("Received Event HTTP_ASYNC_ITC_EVENT_ENCRYPTING in itc_encoding"));

                    HTTP_ASYNC_Encoding_ITC_Encrypting(l_queueHandle,
                                                       l_msg.sessionHandle,
                                                       l_msg.sac_handle);

                    break;

                case HTTP_ASYNC_ITC_EVENT_DECRYPTING:

                    DBG_PRINT_EV(("Received Event HTTP_ASYNC_ITC_EVENT_DECRYPTING in itc_encoding"));

                    HTTP_ASYNC_Encoding_ITC_Decrypting(l_queueHandle,
                                                       l_msg.sessionHandle,
                                                       l_msg.multipart_data);

                    break;

                case HTTP_ASYNC_ITC_EVENT_RESET:

                    DBG_PRINT_EV(("Received Event HTTP_ASYNC_ITC_EVENT_RESET in itc_encoding"));

                    HTTP_ASYNC_Encoding_ITC_Reset(l_queueHandle);

                    break;

                case HTTP_ASYNC_ITC_EVENT_STOP:

                    DBG_PRINT_EV(("Received Event HTTP_ASYNC_ITC_EVENT_STOP in itc_encoding"));

                    HTTP_ASYNC_Encoding_ITC_Stop(l_queueHandle);

                    done = 1;
                    break;

                default:
                    break;
            }
        }
    }

    DBG_PRINT_I(("Exit encoding thread."));

    SYSTEMUTIL_THR_Exit((void *)&l_status);
    return NULL;
}
#endif

void HTTP_ASYNC_fds_Handler(http_scheduler_handle_t *sched_hdl,
                            void *user_ctx,
                            int fd,
                            unsigned short event)
{
    HTTP_ASYNC_Handle_t *l_queueHandle = (HTTP_ASYNC_Handle_t *)user_ctx;

    DBG_ENTER(("HTTP_ASYNC_fds_Handler"));

    (void)sched_hdl;

    if (!(event & (unsigned short)FD_SUBSCRIBE_ERRORS)) /* If error, fd is removed by the scheduler */
    {
        (void)http_scheduler_del_fd_to_monitor(sched_hdl,fd, false);
    }

    HTTP_ASYNC_Worker_ITC_Event_Perform(l_queueHandle);

    DBG_VOID_RETURN(("HTTP_ASYNC_fds_Handler"));
}

void HTTP_ASYNC_heartbeat_Alarm(http_scheduler_handle_t *sched_hdl,
                                void *user_ctx,
                                http_scheduler_alarm_id intern_id)
{
    HTTP_ASYNC_Handle_t *l_queueHandle = (HTTP_ASYNC_Handle_t *)user_ctx;
    HTTP_ASYNC_ITC_msg_t l_msg;
    uint32_t l_msg_len = sizeof(HTTP_ASYNC_ITC_msg_t);
    SYSTEM_STATUS l_status = HTTP_API_E_OK; /* Internal status */

    DBG_ENTER(("HTTP_ASYNC_heartbeat_Alarm"));

    (void)sched_hdl;
    (void)l_status;
    (void)intern_id;

    /* Reset the alarm id to non valid value as it will be destroyed just after this function has returned */
    l_queueHandle->heartbeat_alarm_id = HTTP_SCHEDULER_INVALID_ALARM_ID;

    if(!(l_queueHandle->valid))
    {
        DBG_PRINT_I(("Hearbeat alarm is scheduled while queue %p is being destroyed\n", l_queueHandle));
        return;
    }

    (void)memset(&l_msg,0,sizeof(HTTP_ASYNC_ITC_msg_t));
    if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_PostEvent(&l_queueHandle->itc_worker,
                                                               (uint32_t)HTTP_ASYNC_ITC_EVENT_PERFORM,
                                                               &l_msg,
                                                               l_msg_len))))
    {
        DBG_PRINT_E(("SYSTEMITC_API_PostEvent failed (status : %#x)",l_status));
    }
    DBG_PRINT_EV(("Posted Event HTTP_ASYNC_ITC_EVENT_PERFORM in itc_worker"));

    DBG_VOID_RETURN(("HTTP_ASYNC_heartbeat_Alarm"));
}

void HTTP_ASYNC_GetInactivityTimeoutValue(HTTP_ASYNC_Handle_t * queueHandle, uint32_t *inactivity_timer_value)
{
    DBG_ENTER(("HTTP_ASYNC_GetInactivityTimeoutValue"));
    if(queueHandle != NULL && queueHandle->inactivity_timer_value != HTTP_API_ASYNC_DEFAULT_INACTIVE_TIMEOUT)
    { 
        *inactivity_timer_value = queueHandle->inactivity_timer_value;

    }
    else
    {
         *inactivity_timer_value = gHTTP_InactivityTimeout;
    }
    DBG_VOID_RETURN(("HTTP_ASYNC_GetInactivityTimeoutValue"));
}

void HTTP_ASYNC_Update_Fds_Inactivity_Alarm(HTTP_ASYNC_Handle_t * queueHandle)
{
    SYSTEM_STATUS   l_status = HTTP_API_E_OK; /* Internal status */
    uint32_t inactivity_timer_value = 0;
    DBG_ENTER(("HTTP_ASYNC_Update_Fds_Inactivity_Alarm"));
    
    (void)HTTP_ASYNC_GetInactivityTimeoutValue(queueHandle,&inactivity_timer_value);

    (void)queueHandle;

    if (inactivity_timer_value > 0)  
    {
        if(queueHandle->inactivity_alarm_id != HTTP_SCHEDULER_INVALID_ALARM_ID)
        {
            l_status = http_scheduler_reschedule_alarm(((HTTP_ASYNC_MultiClientsThread_t*)(queueHandle->shared_thread))->sched_hdl,
                                                           inactivity_timer_value,
                                                           http_scheduler_relative,
                                                          queueHandle->inactivity_alarm_id);
            if(!SYSTEM_STATUS_IS_OK(l_status))
            {
               DBG_PRINT_I(("inactivity alarm failed to be rescheduled, status=0x%0x", l_status));
            }
            else
            {
               DBG_PRINT_I(("inactivity alarm rescheduled"));
            }
        }
    }

    DBG_VOID_RETURN(("HTTP_ASYNC_Update_Fds_Inactivity_Alarm"));
}

void HTTP_ASYNC_Update_heartbeat_Alarm(HTTP_ASYNC_Handle_t * queueHandle)
{
    SYSTEM_STATUS   l_status = HTTP_API_E_OK; /* Internal status */

    DBG_ENTER(("HTTP_ASYNC_Update_heartbeat_Alarm"));

    if(!(queueHandle->valid))
    {
        DBG_PRINT_I(("Queue not valid (crash avoided)\n"));
        return;
    }

    /* Also reschedule an alarm for the use case when the connection wont be made to the server.
    * This is for the libcurl to be able to handle its own timeouts and those set by the API client.
    */
    if(HTTP_SCHEDULER_INVALID_ALARM_ID == queueHandle->heartbeat_alarm_id)
    {
        l_status = http_scheduler_add_alarm(((HTTP_ASYNC_MultiClientsThread_t*)(queueHandle->shared_thread))->sched_hdl,
                                          gHTTP_HeartbeatTimeout,
                                          HTTP_ASYNC_heartbeat_Alarm,
                                          HTTP_SCHEDULER_ALARM_FLAG_PRECISE_TIME,
                                          queueHandle,
                                          &(queueHandle->heartbeat_alarm_id));
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            DBG_PRINT_E(("add alarm failed. status=0x%0x", l_status));
        }
    }
    else
    {
        l_status = http_scheduler_reschedule_alarm(((HTTP_ASYNC_MultiClientsThread_t*)(queueHandle->shared_thread))->sched_hdl,
                                                 gHTTP_HeartbeatTimeout,
                                                 http_scheduler_relative,
                                                 queueHandle->heartbeat_alarm_id);

        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
         DBG_PRINT_E(("reschedule alarm failed. status=0x%0x", l_status));
        }
    }

    DBG_VOID_RETURN(("HTTP_ASYNC_Update_heartbeat_Alarm"));
}

void HTTP_ASYNC_Update_Fds_To_Monitor(HTTP_ASYNC_Handle_t * queueHandle)
{
    unsigned short var = 0U;
    int32_t i = 0;
    int l_maxFd;
    fd_set l_fdRd, l_fdWr, l_fdEx;

    /* Initialize fd sets and timeout */
    FD_ZERO(&l_fdRd);
    FD_ZERO(&l_fdWr);
    FD_ZERO(&l_fdEx);

    (void)curl_multi_fdset(queueHandle->multiHandle, &l_fdRd, &l_fdWr, &l_fdEx, &l_maxFd);

    for (i = 3; i <= l_maxFd; i++)
    {
        var = 0U;
        if (FD_ISSET(i,&l_fdWr))
        {
             var |= (unsigned short)FD_SUBSCRIBE_WRITING_AND_ERRORS;
        }
        if(FD_ISSET(i,&l_fdRd) )
        {
             var |= (unsigned short)FD_SUBSCRIBE_LISTEN_AND_ERRORS;
        }
        if (var)
        {
            (void)http_scheduler_add_fd_to_monitor(((HTTP_ASYNC_MultiClientsThread_t*)(queueHandle->shared_thread))->sched_hdl,
                                                (int)i,
                                                var,
                                                (http_scheduler_fd_to_monitor_cb)HTTP_ASYNC_fds_Handler,
                                                NULL,
                                                -1,
                                                (void *)queueHandle,
                                                false);
      }
    }
}

/*
 * +++ HTTP_ASYNC_ITC_EVENT_PERFORM event :
 * #preprocessing :
 * => add easy to multi fails : fatal error in global status.
 * => remove easy from multi fails : global status ok.
 *
 * #postprocessing :
 * => remove easy from multi : fatal error in global status.
 * => state was lost : fatal error in global status.
 *
 * #multiperform :
 * => curl_status : not part of global status.
 *
 * +++ Notifications :
 * => CANCEL : was canceled by API client and no internal errors happened.
 * => ERROR : internal error occurred.
 * => SUCCEED : process of download was successful. (even if a 404 http status is returned).
 */
void HTTP_ASYNC_ITC_Event_Handler(http_scheduler_handle_t *sched_hdl,
                                  void *user_ctx,
                                  int fd,
                                  unsigned short unused_event)
{
    SYSTEM_STATUS   l_status = HTTP_API_E_OK; /* Internal status */
    HTTP_ASYNC_Handle_t *l_queueHandle = (HTTP_ASYNC_Handle_t *)user_ctx;

    HTTP_ASYNC_ITC_msg_t l_msg;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t event = HTTP_ASYNC_ITC_EVENT_UNDEF;
    size_t l_msg_size = sizeof(HTTP_ASYNC_ITC_msg_t);
#else
   HTTP_ASYNC_ITC_event_t event = HTTP_ASYNC_ITC_EVENT_UNDEF;
   uint32_t l_msg_size = sizeof(HTTP_ASYNC_ITC_msg_t);
#endif /*ENABLE_LP64_SUPPORT*/

    DBG_ENTER(("HTTP_ASYNC_ITC_Event_Handler"));

    (void)l_status;
    (void)sched_hdl;
    (void)unused_event;

    if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_PendEvent(&l_queueHandle->itc_worker,
                                                                HTTP_ITC_PENDING_TIMEOUT))))
    {
        DBG_PRINT_E(("SYSTEMITC_API_PendEvent failed (status : %#x)",l_status));
    }
    else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_ReadEvent(&l_queueHandle->itc_worker,
#ifdef ENABLE_LP64_SUPPORT
                                                                     &event,
#else
                                                                     (uint32_t *)&event,
#endif /*ENABLE_LP64_SUPPORT*/

                                                                     &l_msg,
                                                                     &l_msg_size))))
    {
        DBG_PRINT_E(("SYSTEMITC_API_ReadEvent failed (status : %#x)",l_status));
    }
    else if(true == l_queueHandle->queue_stopped)
    {
        DBG_PRINT_W(("Event %d will be ignored",event));
    }
    else
    {
        /* Misra */
        switch(event)
        {
            case HTTP_ASYNC_ITC_EVENT_PERFORM:

                DBG_PRINT_EV(("Received Event HTTP_ASYNC_ITC_EVENT_PERFORM in itc_worker"));

                HTTP_ASYNC_Worker_ITC_Event_Perform(l_queueHandle);

                break;

#ifdef USE_HTTP_SAC
            case HTTP_ASYNC_ITC_EVENT_ENCRYPTED:

                DBG_PRINT_EV(("Received Event HTTP_ASYNC_ITC_EVENT_ENCRYPTED in itc_worker"));

                HTTP_ASYNC_Worker_ITC_Event_Encrypted(l_queueHandle,
                                                      l_msg.sessionHandle,
                                                      l_msg.status);

                break;

            case HTTP_ASYNC_ITC_EVENT_DECRYPTED:

                DBG_PRINT_EV(("Received Event HTTP_ASYNC_ITC_EVENT_DECRYPTED in itc_worker"));

                HTTP_ASYNC_Worker_ITC_Event_Decrypted(l_queueHandle,
                                                      l_msg.sessionHandle,
                                                      l_msg.status,
                                                      l_msg.multipart_data);

                break;
#endif

            case HTTP_ASYNC_ITC_EVENT_RESET:

                DBG_PRINT_EV(("Received Event HTTP_ASYNC_ITC_EVENT_RESET in itc_worker"));

                HTTP_ASYNC_Worker_ITC_Event_Reset(l_queueHandle);

                break;

            case HTTP_ASYNC_ITC_EVENT_RESET_AND_CLOSE:

                DBG_PRINT_EV(("Received Event HTTP_ASYNC_ITC_EVENT_RESET_AND_CLOSE in itc_worker"));

                HTTP_ASYNC_Worker_ITC_Event_Reset_And_Close(l_queueHandle, false);

                break;

            case HTTP_ASYNC_ITC_EVENT_INTERNAL_RESET_AND_CLOSE:

               DBG_PRINT_EV(("Received Event HTTP_ASYNC_ITC_EVENT_INTERNAL_RESET_AND_CLOSE in itc_worker"));

               HTTP_ASYNC_Worker_ITC_Event_Reset_And_Close(l_queueHandle, true);

                break;

            case HTTP_ASYNC_ITC_EVENT_STOP:

                DBG_PRINT_EV(("Received Event HTTP_ASYNC_ITC_EVENT_STOP in itc_worker"));

                HTTP_ASYNC_Worker_ITC_Event_Stop(l_queueHandle);

                break;

            default:
                DBG_PRINT_F(("Unknown error received: %d", event));
                break;
        }
    }
}


#if defined(DEBUG) || defined(RELEASE_DBG)
void HTTP_ASYNC_DisplayDownloadElement(downloadElem_t *elem)
{
    DBG_ENTER(("HTTP_ASYNC_DisplayDownloadElement"));

    (void)elem;

    DBG_PRINT_I(("elem->sessionHandle : %p",elem->sessionHandle));
    DBG_PRINT_I(("elem->state : %d",elem->state));
    DBG_PRINT_I(("elem->sac_handle : %p",elem->sac_handle));
    DBG_PRINT_I(("elem->isEncryptingDecrypting : %d",elem->isEncryptingDecrypting));
    DBG_PRINT_I(("elem->isSAC : %d",elem->isSAC));
    DBG_PRINT_I(("elem->post_process_event : %d",elem->post_process_event));
    DBG_PRINT_I(("elem->post_process_status : %#x",elem->post_process_status));
    DBG_PRINT_I(("elem->isCanceledInternal : %d",elem->isCanceledInternal));
    DBG_PRINT_I(("elem->httpAsyncCB : %p",elem->httpAsyncCB));
    DBG_PRINT_I(("elem->userData : %p",elem->userData));
}
#endif
