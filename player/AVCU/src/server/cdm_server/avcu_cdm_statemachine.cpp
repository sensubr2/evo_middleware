/*
  Copyright (c) NDS Limited 2016

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the license that you have entered into with NDS Limited.
  Use of this material without an express license from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/* Enable below to print memory used messages on most IPC messages */
/*#define AVCU_CDM_PERFORM_MEMPOOL_CHK */
/* project include files */
extern "C" {
#include "diag_log.h"
#include "memman_api.h"
#include "systemconfig.h"
#include "avcu_cdm_server_ipc.h"
#include "avcu_cdm_api.h"
#include "avcu_cdm_common.h"
#include "avcu_cdm_server.h"
#include "avcu_cdm_json.h"
#include <string.h>
/** AVCU CDM Server segment ID for DIAG */
extern  uint32_t                gAvcuCdmSegmentId;
#define AVCU_CDM_DIAG_SEG_ID    gAvcuCdmSegmentId
extern MEMMAN_API_MemoryPoolHandle *avcu_cdm_server_memory_pool;
}

#include "avcu_cdm_statemachine.hpp"
#include "avcu_cdm_decrypter.hpp"
#include "avcu_cdm_clearkey.hpp"

using namespace CDMCPP;

/* Length of ("error:" 6bytes) +  Max of uint32 + null terminator */
#define UPDATE_ERROR_STATUS_MAX_LEN (17)

static SYSTEM_STATUS AVCU_CDM_StateMachine_GenerateKey(const uint8_t *pEventData, uint32_t eventDataLen, AVCU_CDM_API_EventType *pEventType);
static SYSTEM_STATUS AVCU_CDM_StateMachine_ProvisioningResponseUpdate(const uint8_t *pEventData, uint32_t eventDataLen, AVCU_CDM_API_EventType *pEventType);
static SYSTEM_STATUS AVCU_CDM_StateMachine_MediaKeyUpdate(const uint8_t *pEventData, uint32_t eventDataLen, AVCU_CDM_API_EventType *pEventType);
static SYSTEM_STATUS AVCU_CDM_StateMachine_MediaKeyClose(const uint8_t *pEventData, uint32_t eventDataLen);
static SYSTEM_STATUS AVCU_CDM_StateMachine_ServiceCertificateUpdate(const uint8_t *pEventData, uint32_t eventDataLen, AVCU_CDM_API_EventType *pEventType);
static SYSTEM_STATUS AVCU_CDM_StateMachine_ServiceCertificateSet(const uint8_t *pEventData, uint32_t eventDataLen, AVCU_CDM_API_EventType *pEventType);
static SYSTEM_STATUS AVCU_CDM_StateMachine_DownloadKey(const uint8_t *pEventData, uint32_t eventDataLen, AVCU_CDM_API_EventType *pEventType);

/*
 * Expected behaviour:
 *   CreateSession (AVCU_CDM_IPC_MSG_TO_SVR_CREATE_DECRYPTER_INSTANCE from client) -> START (first state)
 *
 *   START      -> Media key Ready  -> PENDING
 *   PENDING    -> Media key Update -> READY
 *   READY      -> Media key close  -> CLOSE
 *   CLOSE      -> Media key remove -> CLOSE        (last state)
 *
 *   Any state  -> On error         -> ERROR        (only close/remove are handled in ERROR state)
 *
 *   On error
 */

void CdmDecrypterStatePending::handleStateEvent(CdmDecrypterSessionEvent event, const uint8_t *pEventData, uint32_t eventDataLen)
{
    bool return_err_to_client = false;
    AVCU_CDM_API_EventType eventType = AVCU_CDM_API_EventType_UNDEF;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmDecrypterStatePending::handleStateEvent");

    AVCU_CDM_DIAG_LOG_INFO(("CdmDecrypterStatePending::handleStateEvent(): event=0x%x, pEventData = 0x%x eventDataLen=%d", event, pEventData, eventDataLen));

    switch(event)
    {
        case CdmDecrypterSessionEvent_ServiceCertUpdate:
            if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_StateMachine_ServiceCertificateUpdate(pEventData, eventDataLen, &eventType))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_StateMachine_ServiceCertificateUpdate failed moving to error state...."));
                m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Error);
            }
            // If the service certificate retried is sucessful then the CdmDecrypterSessionEvent_RequestLicense should be allowed
            else
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_StateMachine_ServiceCertificateUpdate sucess!! keeping to  state as pending...."));
            }
            break;
        case CdmDecrypterSessionEvent_RequestLicense:
            if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_StateMachine_GenerateKey(pEventData, eventDataLen, &eventType))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_StateMachine_GenerateKey failed moving to error state...."));
                m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Error);
            }
            else if(eventType == AVCU_CDM_API_EventType_KeyReady)
            {
                m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Ready);
            }
            else
            {
                m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Pending);
            }
            break;
        case CdmDecrypterSessionEvent_ProvisionResponseUpdate:
            if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_StateMachine_ProvisioningResponseUpdate(pEventData, eventDataLen, &eventType))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_StateMachine_ProvisioningResponseUpdate failed moving to error state...."));
                m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Error);
            }
            break;
        case CdmDecrypterSessionEvent_Update:
            if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_StateMachine_MediaKeyUpdate(pEventData, eventDataLen,&eventType))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_StateMachine_MediaKeyUpdate failed moving to error state...."));
                m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Error);
            }
            else if(eventType != AVCU_CDM_API_EventType_ServiceCertificateRequest)
            {
                 m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Ready);
            }
            break;
        case CdmDecrypterSessionEvent_Remove:
            m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Last);
            break;
        case CdmDecrypterSessionEvent_Error:
            m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Error);
            return_err_to_client = true;
            break;
        case CdmDecrypterSessionEvent_Close:
            if(AVCU_CDM_API_STATUS_OK == AVCU_CDM_StateMachine_MediaKeyClose(pEventData, eventDataLen))
            {
                m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Close);
            }
            else
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_StateMachine_MediaKeyClose failed moving to error state...."));
                m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Error);
            }
            break;
        case CdmDecrypterSessionEvent_ServiceCertSet:
        default:
            return_err_to_client = true;
            break;
    }

    if(return_err_to_client == true)
    {
        AVCU_CDM_IPC_MESSAGE  *pSessionMsg = (AVCU_CDM_IPC_MESSAGE*) pEventData;

        /* for payload, first element is always cdmDecrypterHandle or cdmInstance */
        AVCU_CDM_DIAG_LOG_ERROR(("CdmDecrypterStatePending::handleStateEvent(): event=0x%x not expected for CdmDecrypterHandle/cdmInstance: 0x%x", event,
            pSessionMsg->payload.cdmDecrypterHandle ));

        /* send message to client in order to unblock client, and process the error message */
        (void) AVCU_CDM_StateMachine_SendStatusToClient(pEventData, eventDataLen, AVCU_CDM_API_STATUS_ERROR);
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(0U);
    return;
}

void CdmDecrypterStateStart::handleStateEvent(CdmDecrypterSessionEvent event, const uint8_t *pEventData, uint32_t eventDataLen)
{
    bool return_err_to_client = false;
    AVCU_CDM_API_EventType eventType = AVCU_CDM_API_EventType_UNDEF;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmDecrypterStateStart::handleStateEvent");

    AVCU_CDM_DIAG_LOG_INFO(("CdmDecrypterStateStart::handleStateEvent(): event=0x%x, pEventData = 0x%x eventDataLen=%d", event, pEventData, eventDataLen));

    switch(event)
    {
        case CdmDecrypterSessionEvent_ServiceCertSet:
            if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_StateMachine_ServiceCertificateSet(pEventData, eventDataLen, &eventType))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_StateMachine_ServiceCertificateSet failed moving to error state...."));
                m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Error);
            }
            else
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_StateMachine_ServiceCertificateSet sucess!! moving to pending state...."));
                m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Pending);
            }
            break;

        case CdmDecrypterSessionEvent_RequestLicense:
            if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_StateMachine_GenerateKey(pEventData, eventDataLen, &eventType))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_StateMachine_GenerateKey failed moving to error state...."));
                m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Error);
            }
            else if(eventType == AVCU_CDM_API_EventType_KeyReady)
            {
                m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Ready);
            }
            else
            {
                m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Pending);
            }
            break;
        case CdmDecrypterSessionEvent_Remove:
            m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Last);
            break;
        case CdmDecrypterSessionEvent_Error:
            m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Error);
            return_err_to_client = true;
            break;
        case CdmDecrypterSessionEvent_Close:
            if(AVCU_CDM_API_STATUS_OK == AVCU_CDM_StateMachine_MediaKeyClose(pEventData, eventDataLen))
            {
                m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Close);
            }
            else
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_StateMachine_MediaKeyClose failed moving to error state...."));
                m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Error);
            }
            break;
        case CdmDecrypterSessionEvent_DownloadKey:
            if(AVCU_CDM_API_STATUS_OK == AVCU_CDM_StateMachine_DownloadKey(pEventData,eventDataLen, &eventType))
            {
                m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Pending);
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_StateMachine_DownloadKey success. Moving state to pending"));
            }
            else
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_StateMachine_DownloadKey failed moving to error state...."));
                m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Error);
            }
            break;

        case CdmDecrypterSessionEvent_Update:
        case CdmDecrypterSessionEvent_ProvisionResponseUpdate:
        default:
            return_err_to_client = true;
            break;
    }

    if(return_err_to_client == true)
    {
        AVCU_CDM_IPC_MESSAGE  *pSessionMsg = (AVCU_CDM_IPC_MESSAGE*) pEventData;

        /* for payload, first element is always cdmDecrypterHandle or cdmInstance */
        AVCU_CDM_DIAG_LOG_ERROR(("CdmDecrypterStateStart::handleStateEvent(): event=0x%x not expected for CdmDecrypterHandle/cdmInstance: 0x%x", event,
            pSessionMsg->payload.cdmDecrypterHandle ));

        /* send message to client in order to unblock client, and process the error message */
        (void) AVCU_CDM_StateMachine_SendStatusToClient(pEventData, eventDataLen, AVCU_CDM_API_STATUS_ERROR);
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(0U);
    return;
}

void CdmDecrypterStateError::handleStateEvent(CdmDecrypterSessionEvent event, const uint8_t *pEventData, uint32_t eventDataLen)
{
    bool return_err_to_client = false;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmDecrypterStateError::handleStateEvent");

    AVCU_CDM_DIAG_LOG_INFO(("CdmDecrypterStateError::handleStateEvent(): event=0x%x, pEventData = 0x%x eventDataLen=%d", event, pEventData, eventDataLen));

    switch(event)
    {
        case CdmDecrypterSessionEvent_Close:
            if(AVCU_CDM_API_STATUS_OK == AVCU_CDM_StateMachine_MediaKeyClose(pEventData, eventDataLen))
            {
                m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Close);
            }
            else
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_StateMachine_MediaKeyClose failed moving to error state...."));
                m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Error);
            }
            break;
        case CdmDecrypterSessionEvent_Remove:
            m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Last);
            break;
        case CdmDecrypterSessionEvent_ServiceCertSet:
        case CdmDecrypterSessionEvent_ServiceCertUpdate:
        case CdmDecrypterSessionEvent_ProvisionResponseUpdate:
        case CdmDecrypterSessionEvent_Update:
        case CdmDecrypterSessionEvent_Error:
        case CdmDecrypterSessionEvent_RequestLicense:
        default:
            return_err_to_client = true;
            break;
    }

    if(return_err_to_client == true)
    {
        AVCU_CDM_IPC_MESSAGE  *pSessionMsg = (AVCU_CDM_IPC_MESSAGE*) pEventData;

        /* for payload, first element is always cdmDecrypterHandle or cdmInstance */
        AVCU_CDM_DIAG_LOG_ERROR(("CdmDecrypterStateError::handleStateEvent(): event=0x%x not expected for CdmDecrypterHandle/cdmInstance: 0x%x", event,
            pSessionMsg->payload.cdmDecrypterHandle ));

        /* send message to client in order to unblock client, and process the error message */
        (void) AVCU_CDM_StateMachine_SendStatusToClient(pEventData, eventDataLen, AVCU_CDM_API_STATUS_ERROR);
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(0U);
    return;
}

void CdmDecrypterStateClose::handleStateEvent(CdmDecrypterSessionEvent event, const uint8_t *pEventData, uint32_t eventDataLen)
{
    bool return_err_to_client = false;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmDecrypterStateClose::handleStateEvent");

    AVCU_CDM_DIAG_LOG_INFO(("CdmDecrypterStateClose::handleStateEvent(): event=0x%x, pEventData = 0x%x eventDataLen=%d", event, pEventData, eventDataLen));

    switch(event)
    {
        case CdmDecrypterSessionEvent_Remove:
            m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Last);
            break;


        case CdmDecrypterSessionEvent_Close:
            AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_StateMachine_MediaKeyClose (already closed)"));
            return_err_to_client = true;
            break;

        case CdmDecrypterSessionEvent_ServiceCertSet:
        case CdmDecrypterSessionEvent_ServiceCertUpdate:
        case CdmDecrypterSessionEvent_ProvisionResponseUpdate:
        case CdmDecrypterSessionEvent_RequestLicense:
        case CdmDecrypterSessionEvent_Update:
        case CdmDecrypterSessionEvent_Error:
        default:
            return_err_to_client = true;
            break;
    }

    if(return_err_to_client == true)
    {
        AVCU_CDM_IPC_MESSAGE  *pSessionMsg = (AVCU_CDM_IPC_MESSAGE*) pEventData;

        /* for payload, first element is always cdmDecrypterHandle or cdmInstance */
        AVCU_CDM_DIAG_LOG_ERROR(("CdmDecrypterStateClose::handleStateEvent(): event=0x%x not expected for CdmDecrypterHandle/cdmInstance: 0x%x", event,
            pSessionMsg->payload.cdmDecrypterHandle ));

        /* send message to client in order to unblock client, and process the error message */
        (void) AVCU_CDM_StateMachine_SendStatusToClient(pEventData, eventDataLen, AVCU_CDM_API_STATUS_ERROR);
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(0U);
    return;
}

void CdmDecrypterStateReady::handleStateEvent(CdmDecrypterSessionEvent event, const uint8_t *pEventData, uint32_t eventDataLen)
{
    bool return_err_to_client = false;
    AVCU_CDM_API_EventType eventType = AVCU_CDM_API_EventType_UNDEF;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmDecrypterStateReady::handleStateEvent");

    AVCU_CDM_DIAG_LOG_INFO(("CdmDecrypterStateReady::handleStateEvent(): event=0x%x, pEventData = 0x%x eventDataLen=%d", event, pEventData, eventDataLen));

    switch(event)
    {
        case CdmDecrypterSessionEvent_RequestLicense:
            if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_StateMachine_GenerateKey(pEventData, eventDataLen, &eventType))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_StateMachine_GenerateKey failed moving to error state...."));
                m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Error);
            }
            else if(eventType == AVCU_CDM_API_EventType_KeyReady)
            {
                m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Ready);
            }
            else
            {
                m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Pending);
            }
            break;

        case CdmDecrypterSessionEvent_Update:
            /* License will be updated and no change of state will occur */
            if(AVCU_CDM_API_STATUS_OK == AVCU_CDM_StateMachine_MediaKeyUpdate(pEventData, eventDataLen,&eventType))
            {
                AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_MediaKeyUpdate..no state required as we are currently in CdmDecrypterStateReady already"));
            }
            else
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_StateMachine_MediaKeyUpdate failed moving to error state...."));
                m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Error);
            }
            break;
        case CdmDecrypterSessionEvent_Remove:
            m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Last);
            break;
        case CdmDecrypterSessionEvent_Close:
            if(AVCU_CDM_API_STATUS_OK == AVCU_CDM_StateMachine_MediaKeyClose(pEventData, eventDataLen))
            {
                m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Close);
            }
            else
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_StateMachine_MediaKeyClose failed moving to error state...."));
                m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Error);
            }
            break;

        case CdmDecrypterSessionEvent_Error:
            m_cdmDecrypterSession->SetCurrentState(CdmDecrypterStateId_Error);
            return_err_to_client = true;
            break;

        case CdmDecrypterSessionEvent_ServiceCertSet:
        default:
            return_err_to_client = true;
            break;
    }

    if(return_err_to_client == true)
    {
        AVCU_CDM_IPC_MESSAGE  *pSessionMsg = (AVCU_CDM_IPC_MESSAGE*) pEventData;

        /* for payload, first element is always cdmDecrypterHandle or cdmInstance */
        AVCU_CDM_DIAG_LOG_ERROR(("CdmDecrypterStateReady::handleStateEvent(): event=0x%x not expected for CdmDecrypterHandle/cdmInstance: 0x%x", event,
            pSessionMsg->payload.cdmDecrypterHandle ));

        /* send message to client in order to unblock client, and process the error message */
        (void) AVCU_CDM_StateMachine_SendStatusToClient(pEventData, eventDataLen, AVCU_CDM_API_STATUS_ERROR);
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(0U);
    return;
}
static SYSTEM_STATUS AVCU_CDM_StateMachine_ServiceCertificateSet(const uint8_t *pEventData, uint32_t eventDataLen, AVCU_CDM_API_EventType *pEventType)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
#ifdef FEATURE_DASH_WIDEVINE_DRM
    AVCU_CDM_IPC_MESSAGE *pSessionMsg = (AVCU_CDM_IPC_MESSAGE*)pEventData;
    CdmDecrypterSession * cdmDecrypterSessionInstance = NULL;
    AVCU_CDM_API_SERVICE_CERT_INFO serviceCertificateInfo = {0};
    AVCU_CDM_API_SERVICE_CERT_RESPONSE_DATA responseData = {AVCU_CDM_API_EventType_KeyError,0};
    uint8_t updateErrorStatus[UPDATE_ERROR_STATUS_MAX_LEN] = {0};

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_StateMachine_ServiceCertificateSet");
    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_ServiceCertificateSet(): CdmDecrypterHandle: 0x%x", pSessionMsg->payload.provisionResponseUpdateInfo.cdmDecrypterHandle));

    serviceCertificateInfo.serviceCertificateData.pData = (uint8_t *)(pSessionMsg->payload.serviceCertificateInfo.serviceCertificateBuff.pBuf);
    serviceCertificateInfo.serviceCertificateData.size = pSessionMsg->payload.serviceCertificateInfo.serviceCertificateBuff.szData;

    if(AVCU_CDM_API_STATUS_OK != GetCdmDecrypterSessionInstance(pSessionMsg->payload.serviceCertificateInfo.cdmDecrypterHandle, &cdmDecrypterSessionInstance))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("cdmDecrypterSessionInstance(0x%x) invalid",cdmDecrypterSessionInstance));
    }
    else if(AVCU_CDM_API_STATUS_OK != cdmDecrypterSessionInstance->SetServiceCertificate(&serviceCertificateInfo,&responseData))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_StateMachine_ServiceCertificateSet():Service Certificate Update for cdmDecrypterSessionInstance(0x%x) failed",cdmDecrypterSessionInstance));
    }
    else
    {
        status = AVCU_CDM_API_STATUS_OK;
    }

    pSessionMsg->status = status;

    if(responseData.pEventType == AVCU_CDM_API_EventType_ServiceCertificateRequest)
    {
        AVCU_CDM_DIAG_LOG_INFO(("Callback (%p) function invoked for updating Service Certificate response failure: CdmDecrypterHandle: 0x%x, userData 0x%x event: %d",
                            pSessionMsg->payload.serviceCertificateInfo.cdmSessionCallback,
                            pSessionMsg->payload.serviceCertificateInfo.cdmDecrypterHandle,
                            pSessionMsg->payload.serviceCertificateInfo.userData,
                            responseData.pEventType));
        /*Status is updated as error to avoid Generate key call incase service certificate is pending */

        pSessionMsg->status = AVCU_CDM_API_STATUS_ERROR;

        if(pSessionMsg->payload.serviceCertificateInfo.cdmSessionCallback != NULL)
        {
            pSessionMsg->payload.serviceCertificateInfo.cdmSessionCallback(pSessionMsg->payload.serviceCertificateInfo.cdmDecrypterHandle,
                                                pSessionMsg->payload.serviceCertificateInfo.userData,
                                                responseData.pEventType,
                                                (const uint8_t*)&updateErrorStatus,
                                                UPDATE_ERROR_STATUS_MAX_LEN);
        }
        else
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Callback function(%p) is not valid for CdmDecrypterHandle: 0x%x", pSessionMsg->payload.serviceCertificateInfo.cdmSessionCallback, pSessionMsg->payload.serviceCertificateInfo.cdmDecrypterHandle));
        }
    }
    if(pEventType != NULL)
    {
        *pEventType = responseData.pEventType;
    }
    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_ServiceCertificateSet(): CdmDecrypterHandle: 0x%x, cdmDecrypterSessionInstance (0x%x), client id: %d, status=0x%x %s",
                            pSessionMsg->payload.serviceCertificateInfo.cdmDecrypterHandle,
                            cdmDecrypterSessionInstance,
                            pSessionMsg->clientId,
                            status,
                            (SYSTEM_STATUS_IS_OK(status) ? "successful" : "failed") ));

    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);
#endif
    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

static SYSTEM_STATUS AVCU_CDM_StateMachine_ServiceCertificateUpdate(const uint8_t *pEventData, uint32_t eventDataLen, AVCU_CDM_API_EventType *pEventType)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
#ifdef FEATURE_DASH_WIDEVINE_DRM
    AVCU_CDM_IPC_MESSAGE *pSessionMsg = (AVCU_CDM_IPC_MESSAGE*)pEventData;
    CdmDecrypterSession * cdmDecrypterSessionInstance = NULL;
    AVCU_CDM_API_SERVICE_CERT_INFO serviceCertificateInfo = {0};
    AVCU_CDM_API_SERVICE_CERT_RESPONSE_DATA responseData = {AVCU_CDM_API_EventType_KeyError,0};
    uint8_t updateErrorStatus[UPDATE_ERROR_STATUS_MAX_LEN] = {0};

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_StateMachine_ServiceCertificateUpdate");
    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_ServiceCertificateUpdate(): CdmDecrypterHandle: 0x%x", pSessionMsg->payload.provisionResponseUpdateInfo.cdmDecrypterHandle));

    serviceCertificateInfo.serviceCertificateData.pData = (uint8_t *)(pSessionMsg->payload.serviceCertificateInfo.serviceCertificateBuff.pBuf);
    serviceCertificateInfo.serviceCertificateData.size = pSessionMsg->payload.serviceCertificateInfo.serviceCertificateBuff.szData;

    if(AVCU_CDM_API_STATUS_OK != GetCdmDecrypterSessionInstance(pSessionMsg->payload.serviceCertificateInfo.cdmDecrypterHandle, &cdmDecrypterSessionInstance))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("cdmDecrypterSessionInstance(0x%x) invalid",cdmDecrypterSessionInstance));
    }
    else if(AVCU_CDM_API_STATUS_OK != cdmDecrypterSessionInstance->UpdateServiceCertificate(&serviceCertificateInfo,
                                                                                            pSessionMsg->payload.serviceCertificateInfo.httpCode,
                                                                                            &responseData))
    {
       AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_StateMachine_ServiceCertificateUpdate():Service Certificate Update for cdmDecrypterSessionInstance(0x%x) failed",cdmDecrypterSessionInstance));
    }
    else
    {
        status = AVCU_CDM_API_STATUS_OK;
    }

    if(responseData.pEventType == AVCU_CDM_API_EventType_ServiceCertificateError)
    {
        AVCU_CDM_DIAG_LOG_INFO(("Callback (%p) function invoked for updating Service Certificate response failure: CdmDecrypterHandle: 0x%x, userData 0x%x event: %d",
                            pSessionMsg->payload.serviceCertificateInfo.cdmSessionCallback,
                            pSessionMsg->payload.serviceCertificateInfo.cdmDecrypterHandle,
                            pSessionMsg->payload.serviceCertificateInfo.userData,
                            responseData.pEventType));
        if(pSessionMsg->payload.serviceCertificateInfo.cdmSessionCallback != NULL)
        {
            sprintf((char*)&updateErrorStatus[0], "%s%d", "error:", responseData.errorCode);
            pSessionMsg->payload.serviceCertificateInfo.cdmSessionCallback(pSessionMsg->payload.serviceCertificateInfo.cdmDecrypterHandle,
                                                pSessionMsg->payload.serviceCertificateInfo.userData,
                                                responseData.pEventType,
                                                (const uint8_t*)&updateErrorStatus,
                                                UPDATE_ERROR_STATUS_MAX_LEN);
        }
        else
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Callback function(%p) is not valid for CdmDecrypterHandle: 0x%x", pSessionMsg->payload.serviceCertificateInfo.cdmSessionCallback, pSessionMsg->payload.serviceCertificateInfo.cdmDecrypterHandle));
        }
    }
    if(pEventType != NULL)
    {
        *pEventType = responseData.pEventType;
    }

    pSessionMsg->status = status;

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_ServiceCertificateUpdate(): CdmDecrypterHandle: 0x%x, cdmDecrypterSessionInstance (0x%x), client id: %d, status=0x%x %s",
                            pSessionMsg->payload.serviceCertificateInfo.cdmDecrypterHandle,
                            cdmDecrypterSessionInstance,
                            pSessionMsg->clientId,
                            status,
                            (SYSTEM_STATUS_IS_OK(status) ? "successful" : "failed") ));

    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);
#endif
    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

static SYSTEM_STATUS AVCU_CDM_StateMachine_DownloadKey(const uint8_t *pEventData, uint32_t eventDataLen, AVCU_CDM_API_EventType *pEventType)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE* pSessionMsg = (AVCU_CDM_IPC_MESSAGE*) pEventData;
    AVCU_CDM_IPC_MESSAGE *reply_msg = NULL;
    CdmDecrypterSession * cdmDecrypterSessionInstance = NULL;
    AVCU_CDM_API_EventType eventType = AVCU_CDM_API_EventType_KeyError;
    uint32_t ipcMsgLen = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_StateMachine_DownloadKey");

    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_DownloadKey(): CdmDecrypterHandle: 0x%x, userData: 0x%x keyUri: %s \n",
                            pSessionMsg->payload.downloadKeyInfo.cdmDecrypterHandle,
                            pSessionMsg->payload.downloadKeyInfo.userData,
                            pSessionMsg->payload.downloadKeyInfo.keyUri));
    if(pEventType == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid argument pEventType=0x%x", pEventType));
    }
    else
    {
        *pEventType = AVCU_CDM_API_EventType_KeyError;
    }

    if(AVCU_CDM_API_STATUS_OK != GetCdmDecrypterSessionInstance(  pSessionMsg->payload.downloadKeyInfo.cdmDecrypterHandle,
                                                                                &cdmDecrypterSessionInstance))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("cdmDecrypterSessionInstance: 0x%x invalid", cdmDecrypterSessionInstance));
    }
    else if(AVCU_CDM_API_STATUS_OK != cdmDecrypterSessionInstance->DownloadKey(  pSessionMsg->payload.downloadKeyInfo.cdmSessionCallback,
                                                                                 &eventType,
                                                                                 pSessionMsg->payload.downloadKeyInfo.keyUri))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Download Key request for cdmDecrypterSessionInstance: 0x%x failed", cdmDecrypterSessionInstance));
    }
    else
    {
        pSessionMsg->payload.downloadKeyInfo.cdmSessionCallback(pSessionMsg->payload.downloadKeyInfo.cdmDecrypterHandle,
                                            pSessionMsg->payload.downloadKeyInfo.userData,
                                            eventType,
                                            (const uint8_t*)pSessionMsg->payload.downloadKeyInfo.keyUri,
                                            strlen((char *)pSessionMsg->payload.downloadKeyInfo.keyUri));
        if(pEventType != NULL)
        {
         *pEventType = eventType;
        }
        status = AVCU_CDM_API_STATUS_OK;
    }
    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_DownloadKey(): CdmDecrypterHandle: 0x%x, cdmDecrypterSessionInstance (0x%x), client id: %d, status=0x%x %s keyUri [%s]",
                            pSessionMsg->payload.downloadKeyInfo.cdmDecrypterHandle,
                            cdmDecrypterSessionInstance,
                            pSessionMsg->clientId,
                            status,
                            (SYSTEM_STATUS_IS_OK(status) ? "successful" : "failed"),
                            pSessionMsg->payload.downloadKeyInfo.keyUri));

    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

static SYSTEM_STATUS AVCU_CDM_StateMachine_GenerateKey(const uint8_t *pEventData, uint32_t eventDataLen, AVCU_CDM_API_EventType *pEventType)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE* pSessionMsg = (AVCU_CDM_IPC_MESSAGE*) pEventData;
    AVCU_CDM_IPC_MESSAGE *reply_msg = NULL;
    CdmDecrypterSession * cdmDecrypterSessionInstance = NULL;
    AVCU_CDM_API_EventType eventType = AVCU_CDM_API_EventType_KeyError;
    uint32_t ipcMsgLen = 0U;
    ACVU_CDM_RAW_DATA licenseRequest = {};

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_StateMachine_GenerateKey");

    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_GenerateKey(): uint8LDL: %d CdmDecrypterHandle: 0x%x, userData: 0x%x\n",
                            pSessionMsg->payload.generateKeyInfo.uint8LDL,
                            pSessionMsg->payload.generateKeyInfo.cdmDecrypterHandle,
                            pSessionMsg->payload.generateKeyInfo.userData));

    if(pEventType == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid argument pEventType=0x%x", pEventType));
    }
    else
    {
        *pEventType = AVCU_CDM_API_EventType_KeyError;
    }

    if(AVCU_CDM_API_STATUS_OK != GetCdmDecrypterSessionInstance(  pSessionMsg->payload.generateKeyInfo.cdmDecrypterHandle,
                                                                                &cdmDecrypterSessionInstance))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("cdmDecrypterSessionInstance: 0x%x invalid", cdmDecrypterSessionInstance));
    }
    else if(AVCU_CDM_API_STATUS_OK != cdmDecrypterSessionInstance->RequestLicense(pSessionMsg->payload.generateKeyInfo.uint8LDL,
                                                                                   pSessionMsg->payload.generateKeyInfo.cdmSessionCallback,
                                                                                   &eventType,
                                                                                   &licenseRequest))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Media key Request license for cdmDecrypterSessionInstance: 0x%x failed", cdmDecrypterSessionInstance));
    }
    else
    {
        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_GenerateKey => Exit RequestLicense pSessionMsg->clientId = %d\n", pSessionMsg->clientId));

    // Only create a reply if the client handle of the message is valid.
    // Otherwise, this call will have originated on the server side and
    // there will be no need to send a response back.
    if (pSessionMsg->clientId != IPC_HANDLE_INVALID)
    {

        AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_GenerateKey => licenseRequest.size = %d\n",licenseRequest.size));

        /* IPC Stuff for dyn mem */
        ipcMsgLen = sizeof(AVCU_CDM_IPC_MESSAGE) + AVCU_CDM_WORD_ALIGNED_SZ(licenseRequest.size);

        reply_msg = (AVCU_CDM_IPC_MESSAGE *) AVCU_CDM_SVR_MEM_Calloc(1U, ipcMsgLen);
        if(reply_msg == NULL)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Unable to allocate memory for sending full IPC message: %d", ipcMsgLen));

            /* try with less memory in order to send fail message */
            ipcMsgLen = sizeof(AVCU_CDM_IPC_MESSAGE);
            reply_msg = (AVCU_CDM_IPC_MESSAGE *) AVCU_CDM_SVR_MEM_Calloc(1U, ipcMsgLen);
            if(reply_msg == NULL)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Unable to allocate memory for sending error IPC message: %d", ipcMsgLen));
            }

            status = AVCU_CDM_API_STATUS_ERROR;
        }
        else
        {
            if(status == AVCU_CDM_API_STATUS_OK)
            {
                /* assume that we would fail */
                status = AVCU_CDM_API_STATUS_ERROR;

                AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_GenerateKey => Enter AVCU_CDM_IpcStoreVarData\n"));

                AVCU_CDM_IpcInitVarData(&reply_msg->payload.generateKeyReply.vszMem, ipcMsgLen);
                if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcStoreVarData( licenseRequest.pData,   /* licenseReqObj */
                                                                        licenseRequest.size,
                                                                        &reply_msg->payload.generateKeyReply.licenseReqObj,
                                                                        &reply_msg->payload.generateKeyReply.vszMem))
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("Failed to store LicenseReqObj in IPC"));
                }
                else if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcMarkClosedVarData( /* mark it closed / reset idxVarDataBuf buffer to be read from peer side */
                                                                            &reply_msg->payload.generateKeyReply.vszMem))
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("Failed to close var len IPC"));
                }
                else
                {

                    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_GenerateKey => Exit AVCU_CDM_IpcStoreVarData & AVCU_CDM_IpcMarkClosedVarData\n"));
                    /* all passed till here */
                    status = AVCU_CDM_API_STATUS_OK;
                }
            }

            AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_GenerateKey => eventType = %d\n", eventType));

            if( (status != AVCU_CDM_API_STATUS_OK) && (eventType == AVCU_CDM_API_EventType_KeyReady) )
            {
                /* don't send KeyReady on error */
                eventType = AVCU_CDM_API_EventType_KeyError;
            }

            reply_msg->status = status;
            reply_msg->payload.generateKeyReply.eventType = eventType;
            reply_msg->payload.generateKeyReply.cdmSessionCallback = pSessionMsg->payload.generateKeyInfo.cdmSessionCallback;
            reply_msg->payload.generateKeyReply.cdmDecrypterHandle = pSessionMsg->payload.generateKeyInfo.cdmDecrypterHandle;
            reply_msg->payload.generateKeyReply.userData = pSessionMsg->payload.generateKeyInfo.userData;

            if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_SVR_SendMsgToClient(pSessionMsg->clientId, AVCU_CDM_IPC_MSG_TO_CLI_GENERATE_KEY, reply_msg, ipcMsgLen))
            {
                /* overwrite status only if it was successful and IPC had failed */
                status = AVCU_CDM_API_STATUS_OS_FAILURE;

                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_SVR_SendMsgToClient failed"));
            }

            AVCU_CDM_SVR_MEM_Free(reply_msg);
            reply_msg = NULL;
        }
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("Callback (%p) function invoked for generateKey request: CdmDecrypterHandle: 0x%x, userData 0x%x event: %d, Response.size %d response size: %s",
            pSessionMsg->payload.generateKeyInfo.cdmSessionCallback,
            pSessionMsg->payload.generateKeyInfo.cdmDecrypterHandle,
            pSessionMsg->payload.generateKeyInfo.userData,
            eventType,
            licenseRequest.size,
            licenseRequest.pData));

            pSessionMsg->payload.generateKeyInfo.cdmSessionCallback(pSessionMsg->payload.generateKeyInfo.cdmDecrypterHandle,
                                                pSessionMsg->payload.generateKeyInfo.userData,
                                                eventType,
                                                (uint8_t*)licenseRequest.pData,
                                                licenseRequest.size);
    }

    /* Free the memory allocated by JSON lib once we copied the license request to the reply */
    if(licenseRequest.pData)
    {
        AVCU_CDM_MEM_free((void*)licenseRequest.pData);
    }

    if(pEventType != NULL)
    {
        *pEventType = eventType;
    }

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_GenerateKey(): CdmDecrypterHandle: 0x%x, cdmDecrypterSessionInstance (0x%x), client id: %d, status=0x%x %s",
                            pSessionMsg->payload.generateKeyInfo.cdmDecrypterHandle,
                            cdmDecrypterSessionInstance,
                            pSessionMsg->clientId,
                            status,
                            (SYSTEM_STATUS_IS_OK(status) ? "successful" : "failed") ));

    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}


static SYSTEM_STATUS AVCU_CDM_StateMachine_ProvisioningResponseUpdate(const uint8_t *pEventData, uint32_t eventDataLen, AVCU_CDM_API_EventType *pEventType)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE *pSessionMsg = (AVCU_CDM_IPC_MESSAGE*)pEventData;
    CdmDecrypterSession * cdmDecrypterSessionInstance = NULL;
    ACVU_CDM_RAW_DATA     SessionID = {0};
    AVCU_CDM_API_EventType eventType = AVCU_CDM_API_EventType_KeyError;
    ACVU_CDM_RAW_DATA licenseRequest = {};
    uint32_t cdmStatus = 0;
    uint8_t updateErrorStatus[UPDATE_ERROR_STATUS_MAX_LEN] = {0};

    AVCU_CDM_IPC_MESSAGE *reply_msg = NULL;
    uint32_t ipcMsgLen = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_StateMachine_ProvisioningResponseUpdate");

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_ProvisioningResponseUpdate(): CdmDecrypterHandle: 0x%x", pSessionMsg->payload.provisionResponseUpdateInfo.cdmDecrypterHandle));

    if(AVCU_CDM_API_STATUS_OK != GetCdmDecrypterSessionInstance(pSessionMsg->payload.provisionResponseUpdateInfo.cdmDecrypterHandle, &cdmDecrypterSessionInstance))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("cdmDecrypterSessionInstance(0x%x) invalid",cdmDecrypterSessionInstance));
    }
    else if(AVCU_CDM_API_STATUS_OK != cdmDecrypterSessionInstance->UpdateProvisioningResponse(
                                                                        (uint8_t *)pSessionMsg->payload.provisionResponseUpdateInfo.provisionDataBuff.pBuf,
                                                                        pSessionMsg->payload.provisionResponseUpdateInfo.provisionDataBuff.szData,
                                                                        pSessionMsg->payload.provisionResponseUpdateInfo.cdmSessionCallback,
                                                                        &eventType,
                                                                        &licenseRequest,
                                                                        &cdmStatus))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Provision Reponse Update license for cdmDecrypterSessionInstance(0x%x) failed",cdmDecrypterSessionInstance));
    }
    else
    {
        status = AVCU_CDM_API_STATUS_OK;
    }

    if (pSessionMsg->clientId != IPC_HANDLE_INVALID)
    {
        uint32_t response_size;
        uint8_t *response_data = NULL;

        AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_ProvisioningResponseUpdate => eventType = %d licenseRequest.size = %d\n",eventType, licenseRequest.size));

        if (eventType == AVCU_CDM_API_EventType_KeyMessage)
        {
            response_data = licenseRequest.pData;
            response_size = licenseRequest.size;
        }
        else if (eventType == AVCU_CDM_API_EventType_ProvisioningFetchError)
        {
            response_data = (uint8_t*) pSessionMsg->payload.provisionResponseUpdateInfo.provisionDataBuff.pBuf;
            response_size = pSessionMsg->payload.provisionResponseUpdateInfo.provisionDataBuff.szData;
        }
        else if (eventType == AVCU_CDM_API_EventType_ProvisioningUpdateError)
        {
            sprintf((char*)&updateErrorStatus[0], "%s%d", "error:", cdmStatus);
            response_data = (uint8_t*)&updateErrorStatus;
            response_size = UPDATE_ERROR_STATUS_MAX_LEN;
        }

        AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_ProvisioningResponseUpdate => response_size = %d\n",response_size));

        /* IPC Stuff for dyn mem */
        ipcMsgLen = sizeof(AVCU_CDM_IPC_MESSAGE) + AVCU_CDM_WORD_ALIGNED_SZ(response_size);

        reply_msg = (AVCU_CDM_IPC_MESSAGE *) AVCU_CDM_SVR_MEM_Calloc(1U, ipcMsgLen);
        if(reply_msg == NULL)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Unable to allocate memory for sending full IPC message: %d", ipcMsgLen));

            /* try with less memory in order to send fail message */
            ipcMsgLen = sizeof(AVCU_CDM_IPC_MESSAGE);
            reply_msg = (AVCU_CDM_IPC_MESSAGE *) AVCU_CDM_SVR_MEM_Calloc(1U, ipcMsgLen);
            if(reply_msg == NULL)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Unable to allocate memory for sending error IPC message: %d", ipcMsgLen));
            }

            status = AVCU_CDM_API_STATUS_ERROR;
        }
        else
        {
            /* assume that we would fail */
            status = AVCU_CDM_API_STATUS_ERROR;

            AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_ProvisioningResponseUpdate => Enter AVCU_CDM_IpcStoreVarData\n"));

            AVCU_CDM_IpcInitVarData(&reply_msg->payload.generateKeyReply.vszMem, ipcMsgLen);
            if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcStoreVarData( response_data,   /* licenseReqObj */
                                                                    response_size,
                                                                    &reply_msg->payload.generateKeyReply.licenseReqObj,
                                                                    &reply_msg->payload.generateKeyReply.vszMem))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to store LicenseReqObj in IPC"));
            }
            else if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcMarkClosedVarData( /* mark it closed / reset idxVarDataBuf buffer to be read from peer side */
                                                                        &reply_msg->payload.generateKeyReply.vszMem))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to close var len IPC"));
            }
            else
            {

                AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_ProvisioningResponseUpdate => Exit AVCU_CDM_IpcStoreVarData & AVCU_CDM_IpcMarkClosedVarData\n"));
                /* all passed till here */
                status = AVCU_CDM_API_STATUS_OK;
            }

            reply_msg->status = status;
            reply_msg->payload.generateKeyReply.eventType = eventType;
            reply_msg->payload.generateKeyReply.cdmSessionCallback = pSessionMsg->payload.provisionResponseUpdateInfo.cdmSessionCallback;
            reply_msg->payload.generateKeyReply.cdmDecrypterHandle = pSessionMsg->payload.provisionResponseUpdateInfo.cdmDecrypterHandle;
            reply_msg->payload.generateKeyReply.userData = pSessionMsg->payload.provisionResponseUpdateInfo.userData;

            if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_SVR_SendMsgToClient(pSessionMsg->clientId, AVCU_CDM_IPC_MSG_TO_CLI_GENERATE_KEY, reply_msg, ipcMsgLen))
            {
                /* overwrite status only if it was successful and IPC had failed */
                status = AVCU_CDM_API_STATUS_OS_FAILURE;

                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_SVR_SendMsgToClient failed"));
            }

            AVCU_CDM_SVR_MEM_Free(reply_msg);
            reply_msg = NULL;
        }
    }
    else
    {
        if(eventType == AVCU_CDM_API_EventType_KeyMessage)
        {
            AVCU_CDM_DIAG_LOG_INFO(("Callback (%p) function invoked for updating provisioning response: CdmDecrypterHandle: 0x%x, userData 0x%x event: %d, license size %d LicenseSz data: %s",
                                pSessionMsg->payload.provisionResponseUpdateInfo.cdmSessionCallback,
                                pSessionMsg->payload.provisionResponseUpdateInfo.cdmDecrypterHandle,
                                pSessionMsg->payload.provisionResponseUpdateInfo.userData,
                                eventType,
                                licenseRequest.size,
                                licenseRequest.pData));

            if(pSessionMsg->payload.provisionResponseUpdateInfo.cdmSessionCallback != NULL)
            {
                pSessionMsg->payload.provisionResponseUpdateInfo.cdmSessionCallback(pSessionMsg->payload.provisionResponseUpdateInfo.cdmDecrypterHandle,
                                                    pSessionMsg->payload.provisionResponseUpdateInfo.userData,
                                                    eventType,
                                                    (uint8_t*)licenseRequest.pData,
                                                    licenseRequest.size);
            }
            else
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Callback function(%p) is not valid for CdmDecrypterHandle: 0x%x with eventType: %d", pSessionMsg->payload.provisionResponseUpdateInfo.cdmSessionCallback, pSessionMsg->payload.provisionResponseUpdateInfo.cdmDecrypterHandle, eventType));
            }
        }
        else if (eventType == AVCU_CDM_API_EventType_ProvisioningFetchError)
        {
            /* Return the error back to the Player to take action accordingly */
            AVCU_CDM_DIAG_LOG_INFO(("Callback (%p) function invoked for updating provisioning response failure: CdmDecrypterHandle: 0x%x, userData 0x%x event: %d",
                                pSessionMsg->payload.provisionResponseUpdateInfo.cdmSessionCallback,
                                pSessionMsg->payload.provisionResponseUpdateInfo.cdmDecrypterHandle,
                                pSessionMsg->payload.provisionResponseUpdateInfo.userData,
                                eventType));

            if(pSessionMsg->payload.provisionResponseUpdateInfo.cdmSessionCallback != NULL)
            {
                pSessionMsg->payload.provisionResponseUpdateInfo.cdmSessionCallback(pSessionMsg->payload.provisionResponseUpdateInfo.cdmDecrypterHandle,
                                                    pSessionMsg->payload.provisionResponseUpdateInfo.userData,
                                                    eventType,
                                                    (uint8_t *)pSessionMsg->payload.provisionResponseUpdateInfo.provisionDataBuff.pBuf,
                                                    pSessionMsg->payload.provisionResponseUpdateInfo.provisionDataBuff.szData);
            }
            else
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Callback function(%p) is not valid for CdmDecrypterHandle: 0x%x with eventType: %d", pSessionMsg->payload.provisionResponseUpdateInfo.cdmSessionCallback, pSessionMsg->payload.provisionResponseUpdateInfo.cdmDecrypterHandle, eventType));
            }
        }
        else if (eventType == AVCU_CDM_API_EventType_ProvisioningUpdateError)
        {
            AVCU_CDM_DIAG_LOG_INFO(("Callback (%p) function invoked for updating provisioning response failure: CdmDecrypterHandle: 0x%x, userData 0x%x event: %d",
                                pSessionMsg->payload.provisionResponseUpdateInfo.cdmSessionCallback,
                                pSessionMsg->payload.provisionResponseUpdateInfo.cdmDecrypterHandle,
                                pSessionMsg->payload.provisionResponseUpdateInfo.userData,
                                eventType));

            if(pSessionMsg->payload.provisionResponseUpdateInfo.cdmSessionCallback != NULL)
            {
                sprintf((char*)&updateErrorStatus[0], "%s%d", "error:", cdmStatus);
                pSessionMsg->payload.provisionResponseUpdateInfo.cdmSessionCallback(pSessionMsg->payload.provisionResponseUpdateInfo.cdmDecrypterHandle,
                                                    pSessionMsg->payload.provisionResponseUpdateInfo.userData,
                                                    eventType,
                                                    (const uint8_t*)&updateErrorStatus,
                                                    UPDATE_ERROR_STATUS_MAX_LEN);
            }
            else
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Callback function(%p) is not valid for CdmDecrypterHandle: 0x%x with eventType: %d", pSessionMsg->payload.provisionResponseUpdateInfo.cdmSessionCallback, pSessionMsg->payload.provisionResponseUpdateInfo.cdmDecrypterHandle, eventType));
            }
        }
    }
    /* Free the memory allocated by JSON lib once we copied the license request to the reply */
    if(licenseRequest.pData)
    {
        AVCU_CDM_MEM_free((void*)licenseRequest.pData);
    }

    if(pEventType != NULL)
    {
        *pEventType = eventType;
    }

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_ProvisioningResponseUpdate(): CdmDecrypterHandle: 0x%x, cdmDecrypterSessionInstance (0x%x), client id: %d, status=0x%x %s",
                            pSessionMsg->payload.generateKeyInfo.cdmDecrypterHandle,
                            cdmDecrypterSessionInstance,
                            pSessionMsg->clientId,
                            status,
                            (SYSTEM_STATUS_IS_OK(status) ? "successful" : "failed") ));

    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

static SYSTEM_STATUS AVCU_CDM_StateMachine_MediaKeyUpdate(const uint8_t *pEventData, uint32_t eventDataLen,AVCU_CDM_API_EventType *pEventType)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE *pSessionMsg = (AVCU_CDM_IPC_MESSAGE*)pEventData;
    AVCU_CDM_IPC_MESSAGE *reply_msg = NULL;
    uint32_t ipcMsgLen = 0U;
    CdmDecrypterSession * cdmDecrypterSessionInstance = NULL;
    ACVU_CDM_RAW_DATA     SessionID = {0};
    AVCU_CDM_API_EventType eventType = AVCU_CDM_API_EventType_KeyError;
    uint32_t cdmStatus = 0;
    uint8_t updateErrorStatus[UPDATE_ERROR_STATUS_MAX_LEN] = {0};

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_StateMachine_MediaKeyUpdate");

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_MediaKeyUpdate(): CdmDecrypterHandle: 0x%x", pSessionMsg->payload.mediaKeyUpdateInfo.cdmDecrypterHandle));

    if(AVCU_CDM_API_STATUS_OK != GetCdmDecrypterSessionInstance(pSessionMsg->payload.mediaKeyUpdateInfo.cdmDecrypterHandle,&cdmDecrypterSessionInstance))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("cdmDecrypterSessionInstance(0x%x) invalid",cdmDecrypterSessionInstance));
    }
    else if(AVCU_CDM_API_STATUS_OK != cdmDecrypterSessionInstance->UpdateDecrypter(
                                                                        (uint8_t *)pSessionMsg->payload.mediaKeyUpdateInfo.licenseDataBuff.pBuf,
                                                                        pSessionMsg->payload.mediaKeyUpdateInfo.licenseDataBuff.szData,
                                                                        pSessionMsg->payload.mediaKeyUpdateInfo.cdmSessionCallback,
                                                                        &eventType,
                                                                        &SessionID,
                                                                        &cdmStatus))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Media key Update license for cdmDecrypterSessionInstance(0x%x) failed",cdmDecrypterSessionInstance));
    }
    else
    {
        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_MediaKeyUpdate(): CdmDecrypterHandle: 0x%x, cdmDecrypterSessionInstance (0x%x) client id = 0x%x, status=0x%x %s",
                            pSessionMsg->payload.mediaKeyUpdateInfo.cdmDecrypterHandle,
                            cdmDecrypterSessionInstance, pSessionMsg->clientId, status,
                            (SYSTEM_STATUS_IS_OK(status) ? "successful" : "failed") ));
    // Only create a reply if the client handle of the message is valid.
    // Otherwise, this call will have originated on the server side and
    // there will be no need to send a response back.
    if (pSessionMsg->clientId != IPC_HANDLE_INVALID)
    {

        AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_MediaKeyUpdate => SessionID.size = %d\n",SessionID.size));

        /* IPC Stuff for dyn mem */
        ipcMsgLen = sizeof(AVCU_CDM_IPC_MESSAGE) + AVCU_CDM_WORD_ALIGNED_SZ(SessionID.size);

        reply_msg = (AVCU_CDM_IPC_MESSAGE *) AVCU_CDM_SVR_MEM_Calloc(1U, ipcMsgLen);
        if(reply_msg == NULL)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Unable to allocate memory for sending full IPC message: %d", ipcMsgLen));

            /* try with less memory in order to send fail message */
            ipcMsgLen = sizeof(AVCU_CDM_IPC_MESSAGE);
            reply_msg = (AVCU_CDM_IPC_MESSAGE *) AVCU_CDM_SVR_MEM_Calloc(1U, ipcMsgLen);
            if(reply_msg == NULL)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Unable to allocate memory for sending error IPC message: %d", ipcMsgLen));
            }

            status = AVCU_CDM_API_STATUS_ERROR;
        }
        else
        {
            if(status == AVCU_CDM_API_STATUS_OK)
            {
                /* assume that we would fail */
                status = AVCU_CDM_API_STATUS_ERROR;

                AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_GenerateKey => Enter AVCU_CDM_IpcStoreVarData\n"));

                AVCU_CDM_IpcInitVarData(&reply_msg->payload.mediakeyUpdateReply.vszMem, ipcMsgLen);
                if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcStoreVarData( SessionID.pData,   /* sessionID */
                                                                        SessionID.size,
                                                                        &reply_msg->payload.mediakeyUpdateReply.SessionIDBuff,
                                                                        &reply_msg->payload.mediakeyUpdateReply.vszMem))
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("Failed to store SessionID in IPC"));
                }
                else if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcMarkClosedVarData( /* mark it closed / reset idxVarDataBuf buffer to be read from peer side */
                                                                            &reply_msg->payload.mediakeyUpdateReply.vszMem))
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("Failed to close var len IPC"));
                }
                else
                {

                    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_MediaKeyUpdate => Exit AVCU_CDM_IpcStoreVarData & AVCU_CDM_IpcMarkClosedVarData\n"));
                    /* all passed till here */
                    status = AVCU_CDM_API_STATUS_OK;
                }
            }

            AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_MediaKeyUpdate => eventType = %d\n", eventType));

            if( (status != AVCU_CDM_API_STATUS_OK) && (eventType == AVCU_CDM_API_EventType_KeyReady) )
            {
                /* don't send KeyReady on error */
                eventType = AVCU_CDM_API_EventType_KeyError;
            }

            reply_msg->status = status;
            reply_msg->payload.mediakeyUpdateReply.eventType = eventType;
            reply_msg->payload.mediakeyUpdateReply.cdmSessionCallback = pSessionMsg->payload.mediaKeyUpdateInfo.cdmSessionCallback;
            reply_msg->payload.mediakeyUpdateReply.cdmDecrypterHandle = pSessionMsg->payload.mediaKeyUpdateInfo.cdmDecrypterHandle;
            reply_msg->payload.mediakeyUpdateReply.userData = pSessionMsg->payload.generateKeyInfo.userData;

            if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_SVR_SendMsgToClient(pSessionMsg->clientId, AVCU_CDM_IPC_MSG_TO_CLI_MEDIA_KEY_UPDATE, reply_msg, ipcMsgLen))
            {
                /* overwrite status only if it was successful and IPC had failed */
                status = AVCU_CDM_API_STATUS_OS_FAILURE;

                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_SVR_SendMsgToClient failed"));
            }

            AVCU_CDM_SVR_MEM_Free(reply_msg);
            reply_msg = NULL;
        }
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("Callback function invoked for mediaKeyUpdate request: CdmDecrypterHandle: 0x%x, userData 0x%x, event: %d",
            pSessionMsg->payload.mediaKeyUpdateInfo.cdmDecrypterHandle,
            pSessionMsg->payload.generateKeyInfo.userData,
            eventType));

        if(eventType == AVCU_CDM_API_EventType_LicenseRequestCancelled)
        {
            AVCU_CDM_DIAG_LOG_INFO((" Not notifying back httplyr, as it not an error"));
        }
        /* Return the error back to the Player to take action accordingly */
        else if(eventType == AVCU_CDM_API_EventType_LicenseFetchError)
        {
            if(pSessionMsg->payload.mediaKeyUpdateInfo.cdmSessionCallback != NULL)
            {
                pSessionMsg->payload.mediaKeyUpdateInfo.cdmSessionCallback(pSessionMsg->payload.mediaKeyUpdateInfo.cdmDecrypterHandle,
                                                pSessionMsg->payload.generateKeyInfo.userData,
                                                eventType,
                                                (uint8_t *)pSessionMsg->payload.mediaKeyUpdateInfo.licenseDataBuff.pBuf,
                                                pSessionMsg->payload.mediaKeyUpdateInfo.licenseDataBuff.szData);
            }
            else
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Callback function(%p) is not valid for CdmDecrypterHandle: 0x%x with eventType: %d", pSessionMsg->payload.mediaKeyUpdateInfo.cdmSessionCallback, pSessionMsg->payload.mediaKeyUpdateInfo.cdmDecrypterHandle, eventType));
            }
        }
        else
        {
            if(pSessionMsg->payload.mediaKeyUpdateInfo.cdmSessionCallback != NULL)
            {
                sprintf((char*)&updateErrorStatus[0], "%s%d", "error:", cdmStatus);
                pSessionMsg->payload.mediaKeyUpdateInfo.cdmSessionCallback(pSessionMsg->payload.mediaKeyUpdateInfo.cdmDecrypterHandle,
                                                pSessionMsg->payload.generateKeyInfo.userData,
                                                eventType,
                                                (const uint8_t*)&updateErrorStatus[0],
                                                UPDATE_ERROR_STATUS_MAX_LEN);
            }
            else
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Callback function(%p) is not valid for CdmDecrypterHandle: 0x%x with eventType: %d", pSessionMsg->payload.mediaKeyUpdateInfo.cdmSessionCallback, pSessionMsg->payload.mediaKeyUpdateInfo.cdmDecrypterHandle, eventType));
            }
        }
    }

    if(pEventType != NULL)
    {
        *pEventType = eventType;
    }

    /* Free the memory allocated by JSON lib once we copied the license request to the reply */
    if(SessionID.pData)
    {
        AVCU_CDM_MEM_free((void*)SessionID.pData);
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

static SYSTEM_STATUS AVCU_CDM_StateMachine_MediaKeyClose(const uint8_t *pEventData, uint32_t eventDataLen)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE *pSessionMsg = (AVCU_CDM_IPC_MESSAGE*)pEventData;
    AVCU_CDM_IPC_MESSAGE reply_msg={0};
    CdmDecrypterSession * cdmDecrypterSessionInstance = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_StateMachine_MediaKeyClose");

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_MediaKeyClose(): CdmDecrypterHandle: 0x%x", pSessionMsg->payload.cdmDecrypterHandle));

    if(AVCU_CDM_API_STATUS_OK != GetCdmDecrypterSessionInstance(pSessionMsg->payload.cdmDecrypterHandle, &cdmDecrypterSessionInstance))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("cdmDecrypterSessionInstance(0x%x) invalid",cdmDecrypterSessionInstance));
    }
    else if(AVCU_CDM_API_STATUS_OK != (status = cdmDecrypterSessionInstance->CloseDecrypter()))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Media key close for cdmDecrypterSessionInstance(0x%x) failed",cdmDecrypterSessionInstance));
    }
    else
    {
        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_MediaKeyClose(): CdmDecrypterHandle: 0x%x, cdmDecrypterSessionInstance: 0x%x client id = 0x%x, status=0x%x %s",
                            pSessionMsg->payload.cdmDecrypterHandle,
                            cdmDecrypterSessionInstance, pSessionMsg->clientId, status,
                            (SYSTEM_STATUS_IS_OK(status) ? "successful" : "failed") ));
    if (pSessionMsg->clientId != IPC_HANDLE_INVALID)
    {
        reply_msg.status = status;
        reply_msg.payload.cdmDecrypterHandle = pSessionMsg->payload.cdmDecrypterHandle;

        if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_SVR_SendMsgToClient(pSessionMsg->clientId, AVCU_CDM_IPC_MSG_TO_CLI_MEDIA_KEY_CLOSE, &reply_msg, sizeof(AVCU_CDM_IPC_MESSAGE)))
        {
            /* overwrite status only if it was successful and IPC had failed */
            status = AVCU_CDM_API_STATUS_OS_FAILURE;

            AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_SVR_SendMsgToClient failed"));
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

/* response to client is sent by caller as we need to destroy in two steps (decrypter and then the state machine) */
SYSTEM_STATUS CDMCPP::AVCU_CDM_StateMachine_MediaKeyRemove(const uint8_t *pEventData, uint32_t eventDataLen)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE *pSessionMsg = (AVCU_CDM_IPC_MESSAGE*)pEventData;
    CdmDecrypterSession * cdmDecrypterSessionInstance = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_StateMachine_MediaKeyRemove");

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_MediaKeyRemove(): CdmDecrypterHandle: 0x%x", pSessionMsg->payload.mediakeyRemoveInfo.cdmDecrypterHandle));

    if(AVCU_CDM_API_STATUS_OK != GetCdmDecrypterSessionInstance(pSessionMsg->payload.mediakeyRemoveInfo.cdmDecrypterHandle, &cdmDecrypterSessionInstance))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("cdmDecrypterSessionInstance(0x%x) invalid",cdmDecrypterSessionInstance));
    }
    else if(AVCU_CDM_API_STATUS_OK != (status = cdmDecrypterSessionInstance->RemoveDecrypter()))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Media key remove for CdmDecrypterHandle: 0x%x, cdmDecrypterSessionInstance: 0x%x failed", pSessionMsg->payload.mediakeyRemoveInfo.cdmDecrypterHandle, cdmDecrypterSessionInstance));
    }
    else
    {
        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_StateMachine_MediaKeyRemove(): CdmDecrypterHandle: 0x%x, cdmDecrypterSessionInstance: 0x%x, client id: %d, status: 0x%x %s",
                        pSessionMsg->payload.mediakeyRemoveInfo.cdmDecrypterHandle,
                        cdmDecrypterSessionInstance, pSessionMsg->clientId, status,
                        (SYSTEM_STATUS_IS_OK(status) ? "successful" : "failed") ));

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

SYSTEM_STATUS CDMCPP::AVCU_CDM_StateMachine_SendStatusToClient(const uint8_t *pEventData, uint32_t eventDataLen, SYSTEM_STATUS err_status)
{
    SYSTEM_STATUS                       status = AVCU_CDM_API_STATUS_OK;
    AVCU_CDM_IPC_MESSAGE_TO_CLI_TYPE    msg_to_cli = AVCU_CDM_IPC_MSG_TO_CLI_UNDEF;
    AVCU_CDM_IPC_MESSAGE                *pSessionMsg = (AVCU_CDM_IPC_MESSAGE*) pEventData;
    AVCU_CDM_IPC_MESSAGE                reply_msg={0};

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_StateMachine_SendStatusToClient");

    switch(pSessionMsg->type.msgToServer_type)
    {
        case AVCU_CDM_IPC_MSG_TO_SVR_GENERATE_KEY:
            msg_to_cli = AVCU_CDM_IPC_MSG_TO_CLI_GENERATE_KEY;
            reply_msg.payload.generateKeyReply.cdmSessionCallback = pSessionMsg->payload.generateKeyInfo.cdmSessionCallback;
            reply_msg.payload.generateKeyReply.cdmDecrypterHandle = pSessionMsg->payload.generateKeyInfo.cdmDecrypterHandle;
            reply_msg.payload.generateKeyReply.userData = pSessionMsg->payload.generateKeyInfo.userData;
            reply_msg.payload.generateKeyReply.eventType = AVCU_CDM_API_EventType_KeyError;
            reply_msg.payload.generateKeyReply.licenseReqObj.pBuf  = NULL;
            reply_msg.payload.generateKeyReply.licenseReqObj.szData = 0U;
            break;

        case AVCU_CDM_IPC_MSG_TO_SVR_MEDIA_KEY_UPDATE:
            msg_to_cli = AVCU_CDM_IPC_MSG_TO_CLI_MEDIA_KEY_UPDATE;
            reply_msg.payload.mediakeyUpdateReply.cdmSessionCallback = pSessionMsg->payload.mediaKeyUpdateInfo.cdmSessionCallback;
            reply_msg.payload.mediakeyUpdateReply.cdmDecrypterHandle = pSessionMsg->payload.mediaKeyUpdateInfo.cdmDecrypterHandle;
            reply_msg.payload.mediakeyUpdateReply.userData = pSessionMsg->payload.mediaKeyUpdateInfo.userData;
            reply_msg.payload.mediakeyUpdateReply.eventType = AVCU_CDM_API_EventType_KeyError;
            break;

        case AVCU_CDM_IPC_MSG_TO_SVR_MEDIA_KEY_CLOSE:
            msg_to_cli = AVCU_CDM_IPC_MSG_TO_CLI_MEDIA_KEY_CLOSE;
            reply_msg.payload.cdmDecrypterHandle = pSessionMsg->payload.cdmDecrypterHandle;
            break;

        case AVCU_CDM_IPC_MSG_TO_SVR_MEDIA_KEY_REMOVE:
            msg_to_cli = AVCU_CDM_IPC_MSG_TO_CLI_MEDIA_KEY_REMOVE;
            reply_msg.payload.mediakeyRemoveInfo.cdmDecrypterHandle = pSessionMsg->payload.mediakeyRemoveInfo.cdmDecrypterHandle;
            reply_msg.payload.mediakeyRemoveInfo.cdmSessionCallback = pSessionMsg->payload.mediakeyRemoveInfo.cdmSessionCallback;
            reply_msg.payload.mediakeyRemoveInfo.userData = pSessionMsg->payload.mediakeyRemoveInfo.userData;
            break;

        default:
            AVCU_CDM_DIAG_LOG_ERROR(("Server received unexpected message type = 0x%x", pSessionMsg->type.msgToServer_type));
            status = AVCU_CDM_API_STATUS_ERROR;
            break;
    }

    if(status == AVCU_CDM_API_STATUS_OK)
    {
        reply_msg.status = err_status;
        if(AVCU_CDM_API_STATUS_OK != (status = AVCU_CDM_SVR_SendMsgToClient(pSessionMsg->clientId, msg_to_cli, &reply_msg, sizeof(AVCU_CDM_IPC_MESSAGE))) )
        {
            /* overwrite status only if it was successful and IPC had failed */
            status = AVCU_CDM_API_STATUS_OS_FAILURE;

            AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_SVR_SendMsgToClient failed"));
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

