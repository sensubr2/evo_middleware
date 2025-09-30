/*
 * Copyright (c) NDS Limited 2005-2010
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

#define HTTP_ITC_PENDING_TIMEOUT     5

/************************** public functions ***************************/

void *HTTP_ASYNC_WorkerThreadMain(void *args);

SYSTEM_STATUS HTTP_ASYNC_CreateEncodingThread(HTTP_ASYNC_Handle_t *queueHandle,
                                              uint32_t priority);

void *HTTP_ASYNC_EncodingThreadMain(void *args);

void HTTP_ASYNC_ITC_Event_Handler(http_scheduler_handle_t *sched_hdl,
                                  void *user_ctx,
                                  int fd,
                                  unsigned short unused_event);

#if defined(DEBUG) || defined(RELEASE_DBG)
void HTTP_ASYNC_DisplayDownloadElement(downloadElem_t *elem);
#endif
