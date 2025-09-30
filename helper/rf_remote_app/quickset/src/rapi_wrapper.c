/*****************************************************************************
*  Copyright (c) 2014 : Cisco Video Technologies India Pvt Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name            : Procesess
*  Task/Module Name        : rf4ceapp process
*  File Name               : rapi_wrapper.c
*  Author                  : sabthang
*  Originated              : 24/7/2018
*  Description             : Remote API wrapper function definetion
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/* Standard Includes */
#include "stdio.h"
#include "string.h"
#include "stdio.h"

/* General includes */
#include "uapi.h"
#include "safe_lib.h"

/* Intramodule includes */
#include "rf4ceapp_common.h"
#include "qs_type.h"
#include "qs.h"
#include "qs_int.h"
#include "qs_debug.h"
#include "qs_payload.h"
#include "rapi_wrapper.h"

static void QS_RAPI_Callback( void* data);

#if defined (ENABLE_RAPI_DATA_DEBUG) || defined (ENABLE_UAPI_COMMUNICATION_LOGS)
static void DumpRapiData(UINT16 length, UINT8 *remoteAPIdata);

static void DumpRapiData(UINT16 length, UINT8 *remoteAPIdata)
{
    UINT16 loop = 0;

    printf("RF4CE_DEBUG DumpRapiData Length[%d]\n", length);
    printf("RF4CE_DEBUG DumpRapiData Payload : ");
    for (loop = 0; loop < length; loop++)
    {
        printf(" 0X%X|", remoteAPIdata[loop]);
    }

    printf("\n DUMP END\n");
}
#endif /* ENABLE_RAPI_DATA_DEBUG || ENABLE_UAPI_COMMUNICATION_LOGS*/

/*****************************************************************************
* Function Name :   QS_RAPI_RegisterCallback
* Description   :   This API will register RAPI callbacks function.
* Parameters    :
* Changes       :
* Returns       :   UAPI_SUCCESS - If the UAPI Register call is success.
*****************************************************************************/
uapi_status_t QS_RAPI_RegisterCallback(void)
{
    uapi_status_t uei_status = UAPI_SUCCESS;
    QS_DBG_ENTRY_EXIT("Enter");

    uei_status = UAPI_RegisterCallback(UAPI_REMOTEAPI_NAME, QS_RAPI_Callback);
    QS_DBG_INFO("RAPI Register uapi_status[%d]", uei_status);

    QS_DBG_ENTRY_EXIT("Exit");
    return uei_status;
}

/*****************************************************************************
* Function Name :   QS_RAPI_RegisterCallback
* Description   :   This API will call RAPI to download the given image to remote.
*  Parameters    :  [IN] data - Remote ID
*                   [IN] pUserRecord - download image buffer pointer
*                   [IN] dataLen - download image buffer length
*                   [OUT] None
* Changes       :
* Returns       :   UAPI_SUCCESS - If the UAPI download call is success.
*****************************************************************************/
uapi_status_t QS_RAPI_SetRecord(UAPI_RemoteID_t remoteId, UINT8 * pUserRecord, UINT16 dataLen)
{
    uapi_status_t uei_status = UAPI_FAILURE;

    QS_DBG_ENTRY_EXIT("Enter");

    uei_status = UAPI_RAPISetRecord(remoteId, pUserRecord, dataLen);

    QS_DBG_ENTRY_EXIT("Exit");
    return uei_status;
}

/*****************************************************************************
* Function Name :  QS_RAPI_Callback
* Description   :  This callback will give the Remote codeset for TV/AMP is downloaded.
*  Parameters    : [IN] data
*                  [OUT] None
* Changes       :
* Returns       :  None
*****************************************************************************/
static void QS_RAPI_Callback(void* data)
{
    UAPIFeatureData_t *feature = (UAPIFeatureData_t *)data;
    UAPI_RemoteAPI_t* rapiData = NULL;
    QS_PL_RAPI_CALLBACK payload = {0};

    QS_DBG_ENTRY_EXIT("Enter");

    if((NULL != feature) && (NULL != feature->featureData))
    {
        rapiData = (UAPI_RemoteAPI_t*)feature->featureData;
        QS_DBG_INFO("remoteId[%d] FeatureID[%d]", feature->remoteId, feature->featureId);

        if ((feature->remoteId != INVALID_REMOTE_ID) && (feature->featureId == UAPIFeatureIDRemoteAPI))
        {
            QS_DBG_INFO("recordLength[%d] remoteId[%d] MaxLength[%d]", rapiData->recordLength,feature->remoteId, QS_MAX_REMOTE_API_DATA_SIZE);

            payload.remote_id = feature->remoteId;
            payload.record_length = rapiData->recordLength;

#if defined (ENABLE_RAPI_DATA_DEBUG) || defined (ENABLE_UAPI_COMMUNICATION_LOGS)
            DumpRapiData(rapiData->recordLength, rapiData->remoteAPIdata);
#endif /* ENABLE_RAPI_DATA_DEBUG || ENABLE_UAPI_COMMUNICATION_LOGS*/

            if (payload.record_length > QS_MAX_REMOTE_API_DATA_SIZE)
            {
                payload.record_length = QS_MAX_REMOTE_API_DATA_SIZE;
            }

            memcpy_s (payload.record_data, QS_MAX_REMOTE_API_DATA_SIZE,
                                   rapiData->remoteAPIdata, payload.record_length);

            QS_SendSelfPostEventAsync(QS_EV_INT_RAPI_CB_DATA_RECEIVED, (void*)&payload, sizeof(QS_PL_RAPI_CALLBACK));
        }
    }

    QS_DBG_ENTRY_EXIT("Exit");
}

uapi_status_t QS_RAPI_GetRecord(UAPI_RemoteID_t remoteId)
{
    uapi_status_t uei_status = UAPI_FAILURE;

    QS_DBG_ENTRY_EXIT("Enter");

    uei_status = UAPI_RAPIGetRecord(remoteId, 1, 0, 0xFF, 0xFF, 0);

    QS_DBG_ENTRY_EXIT("Exit");
    return uei_status;
}

