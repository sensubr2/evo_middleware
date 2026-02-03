/*
 * Copyright (c) Synamedia Limited 2025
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
 * mhc_http_wrapperCommonMock.cpp
 * ============================
 *
 * @Author - GitHub CoPilot
 * @Created date - 25-06-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for HTTP_API external calls. it uses Unique class object to handle C to CPP call transition.
 */

#include "mhc_http_wrapperCommonMock.h"

extern "C" {

/* Mock Function Implementation */
SYSTEM_STATUS HTTP_API_Init()
{
    return (GetInstance<mhc_http_wrapperMock>().HTTP_API_Init());
}

SYSTEM_STATUS HTTP_API_Term()
{
    return (GetInstance<mhc_http_wrapperMock>().HTTP_API_Term());
}

HTTP_API_Handle_t* HTTP_API_SessionCreate()
{
    return (GetInstance<mhc_http_wrapperMock>().HTTP_API_SessionCreate());
}

void HTTP_API_SessionDestroy(HTTP_API_Handle_t * handle)
{
    GetInstance<mhc_http_wrapperMock>().HTTP_API_SessionDestroy(handle);
}

SYSTEM_STATUS HTTP_API_Setopt(HTTP_API_Handle_t * handle, HTTP_API_Option_t option, ...)
{
    return (GetInstance<mhc_http_wrapperMock>().HTTP_API_Setopt(handle, option));
}

void HTTP_API_Reset(HTTP_API_Handle_t * handle)
{
    GetInstance<mhc_http_wrapperMock>().HTTP_API_Reset(handle);
}

SYSTEM_STATUS HTTP_API_GetInfo(HTTP_API_Handle_t * handle, HTTP_API_Info_t info, ...)
{
    return (GetInstance<mhc_http_wrapperMock>().HTTP_API_GetInfo(handle, info));
}

SYSTEM_STATUS HTTP_API_Perform(HTTP_API_Handle_t * handle)
{
    return (GetInstance<mhc_http_wrapperMock>().HTTP_API_Perform(handle));
}

char* HTTP_API_Escape(const char *url, int length)
{
    return (GetInstance<mhc_http_wrapperMock>().HTTP_API_Escape(url, length));
}

char* HTTP_API_Unescape(const char *url, int length)
{
    return (GetInstance<mhc_http_wrapperMock>().HTTP_API_Unescape(url, length));
}

void HTTP_API_Free(char *ptr)
{
    GetInstance<mhc_http_wrapperMock>().HTTP_API_Free(ptr);
}

time_t HTTP_API_GetDate(const char *dateString, const time_t * tnow)
{
    return (GetInstance<mhc_http_wrapperMock>().HTTP_API_GetDate(dateString, tnow));
}

const char* HTTP_API_Strerror(SYSTEM_STATUS errorNum)
{
    return (GetInstance<mhc_http_wrapperMock>().HTTP_API_Strerror(errorNum));
}

HTTP_API_Slist_t* HTTP_API_SlistAppend(struct HTTP_API_Slist *list, const char *string)
{
    return (GetInstance<mhc_http_wrapperMock>().HTTP_API_SlistAppend(list, string));
}

void HTTP_API_SlistFreeAll(struct HTTP_API_Slist *list)
{
    GetInstance<mhc_http_wrapperMock>().HTTP_API_SlistFreeAll(list);
}

SYSTEM_STATUS HTTP_API_DefaultHeadersSet(HTTP_API_Handle_t * handle)
{
    return (GetInstance<mhc_http_wrapperMock>().HTTP_API_DefaultHeadersSet(handle));
}

SYSTEM_STATUS HTTP_API_DefaultHeadersUnset(HTTP_API_Handle_t * handle)
{
    return (GetInstance<mhc_http_wrapperMock>().HTTP_API_DefaultHeadersUnset(handle));
}

SYSTEM_STATUS HTTP_API_TriggerWriteCallback(HTTP_API_Handle_t * handle, int trigger_value)
{
    return (GetInstance<mhc_http_wrapperMock>().HTTP_API_TriggerWriteCallback(handle, trigger_value));
}

void HTTP_API_FormFree(struct HTTP_API_Httppost *http_post)
{
    GetInstance<mhc_http_wrapperMock>().HTTP_API_FormFree(http_post);
}

SYSTEM_STATUS HTTP_API_SessionResume(HTTP_API_Handle_t *handle)
{
    return (GetInstance<mhc_http_wrapperMock>().HTTP_API_SessionResume(handle));
}

/* Mock Function Implementation */
SYSTEM_STATUS HTTP_API_ASYNC_Init()
{
    return (GetInstance<mhc_http_wrapperMock>().HTTP_API_ASYNC_Init());
}

HTTP_API_ASYNC_Handle_t* HTTP_API_ASYNC_CreateQueue(uint32_t priority, uint32_t *maxDlNb)
{
    return (GetInstance<mhc_http_wrapperMock>().HTTP_API_ASYNC_CreateQueue(priority, maxDlNb));
}

SYSTEM_STATUS HTTP_API_ASYNC_Perform(HTTP_API_ASYNC_Handle_t *queueHandle,
                                     HTTP_API_Handle_t *sessionHandle,
                                     HTTP_API_ASYNC_NotificationCB_t httpAsyncCB,
                                     void *userData)
{
    return (GetInstance<mhc_http_wrapperMock>().HTTP_API_ASYNC_Perform(queueHandle, sessionHandle, httpAsyncCB, userData));
}

SYSTEM_STATUS HTTP_API_ASYNC_CancelDownload(HTTP_API_ASYNC_Handle_t *queueHandle,
                                            HTTP_API_Handle_t *sessionHandle)
{
    return (GetInstance<mhc_http_wrapperMock>().HTTP_API_ASYNC_CancelDownload(queueHandle, sessionHandle));
}

SYSTEM_STATUS HTTP_API_ASYNC_DestroyQueue(HTTP_API_ASYNC_Handle_t *queueHandle)
{
    return (GetInstance<mhc_http_wrapperMock>().HTTP_API_ASYNC_DestroyQueue(queueHandle));
}

SYSTEM_STATUS HTTP_API_ASYNC_Term()
{
    return (GetInstance<mhc_http_wrapperMock>().HTTP_API_ASYNC_Term());
}

SYSTEM_STATUS HTTP_API_ASYNC_ResetQueue(HTTP_API_ASYNC_Handle_t *queueHandle)
{
    return (GetInstance<mhc_http_wrapperMock>().HTTP_API_ASYNC_ResetQueue(queueHandle));
}

SYSTEM_STATUS HTTP_API_ASYNC_Setopt(HTTP_API_Handle_t * queue, HTTP_API_ASYNC_Option_t option, ...)
{
    return (GetInstance<mhc_http_wrapperMock>().HTTP_API_ASYNC_Setopt(queue, option));
}

SYSTEM_STATUS HTTP_API_ASYNC_SetQueueActiveState(HTTP_API_ASYNC_Handle_t *queueHandle, int state)
{
    return (GetInstance<mhc_http_wrapperMock>().HTTP_API_ASYNC_SetQueueActiveState(queueHandle, state));
}

SYSTEM_STATUS HTTP_API_ASYNC_Set_Inactivity_Timeout(HTTP_API_ASYNC_Handle_t *queueHandle, uint32_t inactivity_timer_value)
{
    return (GetInstance<mhc_http_wrapperMock>().HTTP_API_ASYNC_Set_Inactivity_Timeout(queueHandle, inactivity_timer_value));
}

/* Mock Function Implementation - CURL Library */
curl_version_info_data* curl_version_info(CURLversion type)
{
    return (GetInstance<mhc_http_wrapperMock>().curl_version_info(type));
}

} /* extern "C" */