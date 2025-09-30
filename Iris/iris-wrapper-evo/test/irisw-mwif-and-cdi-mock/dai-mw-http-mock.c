

/*****************************************************************************
 * *  Copyright (c) 2020  : SYNAMEDIA
 * *
 * *  P R O P R I E T A R Y        C O N F I D E N T I A L
 * *
 * *  The copyright of this document is vested in SYNAMEDIA Limited without
 * *  whose prior written permission its contents must not be published,adapted
 * *  or reproduced in any form or disclosed or issued to any third party.
 * ******************************************************************************
 * *
 * *  Task/Module Name    :  dai-mwif-and-cdi-mock
 * *  File Name           :  dai-mw-xml-parser-mock.c
 * *
 * *  Description         : mock Interface for open source expat lib
 * *                      :
 * ******************************************************************************/

#include "http_api.h"
#include "http_api_async.h"

/*****************************************************************************
 *  *  Local Definitions
 *   *****************************************************************************/

/*****************************************************************************
 *  *  Local variables
 *   *****************************************************************************/
/* For positive test case verification below valid address passed to Http apis requested */
int32_t testlRequestHdl ;
int32_t testlAsyncRequestHdl ;

/*****************************************************************************
 *  *  Local function declarations
 *   *****************************************************************************/

/*****************************************************************************
 *  *  API implementation
 *   *****************************************************************************/

SYSTEM_STATUS HTTP_API_Init(void)
{
    SYSTEM_STATUS lStatus = HTTP_API_E_OK;
    return lStatus;
}

SYSTEM_STATUS HTTP_API_Term(void)
{
    SYSTEM_STATUS lStatus = HTTP_API_E_OK;
    return lStatus;
}

HTTP_API_Handle_t *HTTP_API_SessionCreate(void)
{
    HTTP_API_Handle_t *lRequestHdl = (HTTP_API_Handle_t *)&testlRequestHdl;
    return lRequestHdl;
}

SYSTEM_STATUS HTTP_API_Setopt(HTTP_API_Handle_t * handle, HTTP_API_Option_t option, ...)
{
    SYSTEM_STATUS lStatus = HTTP_API_E_OK;
    return lStatus;
}

void HTTP_API_SessionDestroy(HTTP_API_Handle_t * handle)
{
    return ;
}

SYSTEM_STATUS HTTP_API_GetInfo(HTTP_API_Handle_t * handle, HTTP_API_Info_t info, ...)
{
    SYSTEM_STATUS lStatus = HTTP_API_E_OK;
    return lStatus;
}

SYSTEM_STATUS HTTP_API_Perform(HTTP_API_Handle_t * handle)
{
    SYSTEM_STATUS lStatus = HTTP_API_E_OK;
    return lStatus;
}

SYSTEM_STATUS HTTP_API_ASYNC_Init(void)
{
    SYSTEM_STATUS lStatus = HTTP_API_E_OK;
    return lStatus;
}

HTTP_API_ASYNC_Handle_t * HTTP_API_ASYNC_CreateQueue(uint32_t priority, uint32_t *maxDlNb)
{
    HTTP_API_ASYNC_Handle_t *l_queueHandle = (HTTP_API_ASYNC_Handle_t *)&testlAsyncRequestHdl;

    if(maxDlNb)
    {
        /* for positive test case verification assigned count value 1*/
        *maxDlNb=1;
    }
    return l_queueHandle;
}

SYSTEM_STATUS HTTP_API_ASYNC_DestroyQueue(HTTP_API_ASYNC_Handle_t *queueHandle)
{
    SYSTEM_STATUS lStatus = HTTP_API_E_OK;
    return lStatus;
}

SYSTEM_STATUS HTTP_API_ASYNC_Term(void)
{
    SYSTEM_STATUS lStatus = HTTP_API_E_OK;
    return lStatus;
}

SYSTEM_STATUS HTTP_API_ASYNC_Perform(HTTP_API_ASYNC_Handle_t *queueHandle,
                                     HTTP_API_Handle_t *sessionHandle,
                                     HTTP_API_ASYNC_NotificationCB_t httpAsyncCB,
                                     void *userData)
{
    SYSTEM_STATUS lStatus = HTTP_API_E_OK;
    return lStatus;
}

SYSTEM_STATUS HTTP_API_ASYNC_CancelDownload(HTTP_API_ASYNC_Handle_t *queueHandle,
                                            HTTP_API_Handle_t *sessionHandle)
{
    SYSTEM_STATUS lStatus = HTTP_API_E_OK;
    return lStatus;
}

HTTP_API_Slist_t *HTTP_API_SlistAppend(struct HTTP_API_Slist *list,
                                       const char *string)
{
    return list;
}

void HTTP_API_SlistFreeAll(struct HTTP_API_Slist *list)
{

}
