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
/*#define AVCU_CDM_PERFORM_MEMPOOL_CHK*/

/* project include files */
extern "C" {
#include <string.h>
#include "diag_log.h"
#include "memman_api.h"
#include "systemconfig.h"

/* AVCU_CDM */
#include "avcu_cdm_api.h"
#include "avcu_cdm_server.h"
#include "avcu_cdm_server_ipc.h"
#include "avcu_cdm_common.h"

#include "vgc_drm_hardening.h"
#ifdef SUPPORT_CDM_v15
#include "OEMCryptoCENC.h"
#endif /* SUPPORT_CDM_v15 */

/** AVCU CDM Server segment ID for DIAG */
extern  uint32_t                gAvcuCdmSegmentId;
#define AVCU_CDM_DIAG_SEG_ID    gAvcuCdmSegmentId
#define INVALID_SESSION_ID      (0xFFFFFFFF)
static uint32_t g_OEMCryptoSession = INVALID_SESSION_ID;

extern MEMMAN_API_MemoryPoolHandle *avcu_cdm_server_memory_pool;    /* AVCU CDM server memory pool handle */

}
#include <new>
#include "avcu_cdm_decrypter.hpp"
#include "avcu_cdm_clearkey.hpp"
#include "avcu_cdm_statemachine.hpp"

typedef uint32_t CDM_DECRYPTER_INSTANCE_HANDLE;

using namespace CDMCPP;

CdmInstance * g_cdm_instance_handle[MAX_NUMBER_OF_CDM_INSTANCES]={NULL};

SYSTEM_STATUS AVCU_CDM_Server_Init(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    return status;
}

static SYSTEM_STATUS AVCU_CDM_Server_SerialiseSystemObject(SYSTEMOBJECT_HANDLE objectHandle,
                                                           uint8_t **buffer,
                                                           uint32_t *size)
{
    uint8_t *l_buffer = NULL;
    uint32_t l_size = 0u;
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_SerialiseSystemObject");

    if (SYSTEMOBJECT_STATUS_OK != SYSTEMOBJECT_GetSize(objectHandle, &l_size))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Failed to calculate size of buffer required to store serializsd system object"));
    }
    else if (NULL == (l_buffer = (uint8_t *)AVCU_CDM_MEM_calloc(1, l_size)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Failed to allocate %u bytes required to store serialised system object", l_size));
    }
    else
    {
        if (SYSTEMOBJECT_STATUS_OK != SYSTEMOBJECT_Serialise(objectHandle, l_buffer, &l_size))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Failed to serialise system object"));

            AVCU_CDM_MEM_free(buffer);
        }
        else
        {
            *buffer = l_buffer;
            *size = l_size;

            status = AVCU_CDM_API_STATUS_OK;
        }
    }

    return status;
}

static SYSTEM_STATUS CreateInstanceNotification(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                                SYSTEM_EXCEPTION_Type exception,
                                                uint8_t *serialisedSysObject,
                                                uint32_t serialisedSysObjectSize,
                                                void *priv,
                                                AVCU_CDM_IPC_MESSAGE **msg,
                                                uint32_t *msg_size)
{
    AVCU_CDM_IPC_MESSAGE *l_msg;
    uint32_t l_msg_size = sizeof(AVCU_CDM_IPC_MESSAGE);
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CreateInstanceNotification");

    if (serialisedSysObject != NULL)
    {
        l_msg_size += AVCU_CDM_WORD_ALIGNED_SZ(serialisedSysObjectSize);
    }

    if (NULL == (l_msg = (AVCU_CDM_IPC_MESSAGE *)AVCU_CDM_MEM_calloc(1, l_msg_size)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Failed to allocate %u bytes required to sent IPC message", l_msg_size));

        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        AVCU_CDM_IpcInitVarData(&l_msg->payload.cdmInstanceErrorNotyfication.vszMem, l_msg_size);

        if (serialisedSysObject != NULL)
        {
            if (AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcStoreVarData(serialisedSysObject, serialisedSysObjectSize,
                                                                   &l_msg->payload.cdmInstanceErrorNotyfication.serialisedSystemObject,
                                                                   &l_msg->payload.cdmInstanceErrorNotyfication.vszMem))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to copy serialised system object (%u bytes) to IPC message", l_msg_size));

                status = AVCU_CDM_API_STATUS_ERROR;
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcMarkClosedVarData(&l_msg->payload.cdmInstanceErrorNotyfication.vszMem))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to close var len IPC"));

                status = AVCU_CDM_API_STATUS_ERROR;
            }
            else
            {

                l_msg->payload.cdmInstanceErrorNotyfication.cdmInstanceHandle   = cdmInstanceHandle;
                l_msg->payload.cdmInstanceErrorNotyfication.cdmInstanceCallback = (AVCU_CDM_API_InstanceCallback) priv;
                l_msg->payload.cdmInstanceErrorNotyfication.exception           = exception;
                l_msg->payload.cdmInstanceErrorNotyfication.isSystemObjectValid = (serialisedSysObject != NULL);
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            *msg = l_msg;
            *msg_size = l_msg_size;
        }
        else
        {
            AVCU_CDM_MEM_free(l_msg);
        }
    }

    return status;
}


static void AVCU_CDM_Server_InstanceCallback(CdmInstance *cdmInstanceObject,
                                             SYSTEM_EXCEPTION_Type exception,
                                             SYSTEMOBJECT_HANDLE objectHandle,
                                             void *priv)
{
    AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle;
    AVCU_CDM_IPC_MESSAGE *msg = NULL;
    uint32_t msg_size = 0u;
    uint8_t *buffer = NULL;
    uint32_t size = 0u;
    uint32_t index = 0U;
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_InstanceCallback");

    /* Find location of the instance on the list to calculate its handle.
     */
    for (index = 0u; index < MAX_NUMBER_OF_CDM_INSTANCES; index++)
    {
        if (g_cdm_instance_handle[index] == cdmInstanceObject)
        {
            break;
        }
    }

    if (index >= MAX_NUMBER_OF_CDM_INSTANCES)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Failed to find CdmInstanceHandle by the address of CdmInstanceObject(%p)", cdmInstanceObject));
    }
    else
    {
        /* Use located index to generate CdmInstanceHandle.
         */
        cdmInstanceHandle = AVCU_CDM_INSTANCE_HANDLE_SET(index);

        if (objectHandle != SYSTEMOBJECT_HANDLE_INVALID)
        {
            if (AVCU_CDM_API_STATUS_OK != (status = AVCU_CDM_Server_SerialiseSystemObject(objectHandle, &buffer, &size)))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to serialise system object, cdmInstanceHandle: %u", cdmInstanceHandle));
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            if (AVCU_CDM_API_STATUS_OK != CreateInstanceNotification(cdmInstanceHandle, exception, buffer, size, priv, &msg, &msg_size))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to create IPC message, cdmInstanceHandle: %u", cdmInstanceHandle));
            }
            else
            {
                if (AVCU_CDM_API_STATUS_OK != AVCU_CDM_SVR_SendInstanceNotification(cdmInstanceHandle, AVCU_CDM_IPC_MSG_TO_CLI_CDM_INSTANCE_ERROR, msg, msg_size))
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("Failed to send error notification over IPC, cdmInstanceHandle: %u", cdmInstanceHandle));
                }
            }
        }

        if (buffer != NULL)
        {
            AVCU_CDM_MEM_free(buffer);
        }

        if (msg != NULL)
        {
            AVCU_CDM_MEM_free(msg);
        }
    }
}

SYSTEM_STATUS AVCU_CDM_Server_CreateInstance(uint32_t avcuSessionHandle, AVCU_CDM_API_InstanceCallback clientProvidedCallback, AVCU_CDM_API_INSTANCE_HANDLE *pInstanceHandle)
{
    uint32_t    index = 0U;
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    CdmInstance *cdmInstanceObject = NULL;
    AVCU_API_SESSION_TYPE session_type = AVCU_API_SESSION_TYPE_UNDEF;
    uint8_t secure_output_type = false;
    void* temp_p = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_CreateInstance");

    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    if( (NULL != pInstanceHandle) && (avcuSessionHandle != 0U) )
    {
        /* search for a free slot */
        for(index = 0U; index < MAX_NUMBER_OF_CDM_INSTANCES; index++)
        {
            if(g_cdm_instance_handle[index] == NULL)
            {
                break;
            }
        }

        // get avcu session type
        if (AVCU_API_STATUS_OK != AVCU_API_GetSessionType(avcuSessionHandle, &session_type))
        {
            AVCU_CDM_DIAG_LOG_WARN((" AVCU_API_GetSessionType failed "));
        }

        if (AVCU_API_STATUS_OK != AVCU_API_GetSecureOutputType(avcuSessionHandle, &secure_output_type))
        {
            AVCU_CDM_DIAG_LOG_WARN((" AVCU_API_GetSessionType failed "));
        }

        if(index >= MAX_NUMBER_OF_CDM_INSTANCES)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("max number of CDM instances reached (%d/%d)", index, MAX_NUMBER_OF_CDM_INSTANCES));
            status = AVCU_CDM_API_STATUS_QUOTA_EXCEEDED;
        }
        else if((temp_p = AVCU_CDM_MEM_malloc(sizeof(CdmInstance))) == NULL)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Failed to allocate memory for avcuSessionHandle"));
        }
        else if(NULL == (cdmInstanceObject = (CdmInstance *)new(temp_p) CdmInstance(avcuSessionHandle,
                                                                                    AVCU_CDM_Server_InstanceCallback,
                                                                                    (void *)clientProvidedCallback, session_type)))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("create CdmInstance object failed"));
        }
        else if ( AVCU_CDM_API_STATUS_OK != cdmInstanceObject->InitCDMDecrypterSessionMutex())
        {
            AVCU_CDM_DIAG_LOG_ERROR(("InitCDMDecrypterSessionMutex failed"));

            if(cdmInstanceObject != NULL)
            {
                cdmInstanceObject->~CdmInstance();
                (void)AVCU_CDM_MEM_free((void*)cdmInstanceObject);
                cdmInstanceObject = NULL;
            }
            *pInstanceHandle = 0U;
        }
        else if(AVCU_CDM_API_STATUS_OK != cdmInstanceObject->CreateVgcDrmObject())
        {
            AVCU_CDM_DIAG_LOG_ERROR(("CreateVgcDrmObject failed"));

            /* Destroy DRM session Mutex */
            cdmInstanceObject->DestroyCDMDecrypterSessionMutex();

            /* Delete the CDM instance object when create VGC DRM Object failed */
            if(cdmInstanceObject != NULL)
            {
                cdmInstanceObject->~CdmInstance();
                (void)AVCU_CDM_MEM_free((void*)cdmInstanceObject);
                cdmInstanceObject = NULL;
            }
            *pInstanceHandle = 0U;
        }
#ifdef FEATURE_NETFLIX_PLAYREADY_DRM
        else if (AVCU_CDM_API_STATUS_OK != cdmInstanceObject->SetAvcuSessionHandle(avcuSessionHandle) )
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Set AVCU Session failed, status"));
            /* Destroy DRM session Mutex */
            cdmInstanceObject->DestroyCDMDecrypterSessionMutex();

            /* Delete the CDM instance object when create VGC DRM Object failed */
            if(cdmInstanceObject != NULL)
            {
                cdmInstanceObject->~CdmInstance();
                (void)AVCU_CDM_MEM_free((void*)cdmInstanceObject);
                cdmInstanceObject = NULL;
            }
            *pInstanceHandle = 0U;
        }
        else if(AVCU_CDM_API_STATUS_OK != cdmInstanceObject->PrepareVgcDrmService())
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Prepare VGC DRM Service failed"));
            /* Destroy DRM session Mutex */
            cdmInstanceObject->DestroyCDMDecrypterSessionMutex();

            /* Delete the CDM instance object when create VGC DRM Object failed */
            if(cdmInstanceObject != NULL)
            {
                cdmInstanceObject->~CdmInstance();
                (void)AVCU_CDM_MEM_free((void*)cdmInstanceObject);
                cdmInstanceObject = NULL;
            }
            *pInstanceHandle = 0U;
        }
#endif /* FEATURE_NETFLIX_PLAYREADY_DRM */
        else if(AVCU_CDM_API_STATUS_OK != cdmInstanceObject->CreateKeyTable())
        {
            AVCU_CDM_DIAG_LOG_ERROR(("CreateKeyTable failed"));
            /* Destroy DRM session Mutex */
            cdmInstanceObject->DestroyCDMDecrypterSessionMutex();

            /* Delete the CDM instance object when create key table failed */
            (void)cdmInstanceObject->DestroyVgcDrmObject();
            if(cdmInstanceObject != NULL)
            {
                cdmInstanceObject->~CdmInstance();
                (void)AVCU_CDM_MEM_free((void*)cdmInstanceObject);
                cdmInstanceObject = NULL;
            }
            *pInstanceHandle = 0U;
        }
        else
        {
#ifdef FEATURE_NETFLIX_PLAYREADY_DRM
            cdmInstanceObject->SetMediaKeySystemType(CdmMediaKeySystemType_Netflix_PlayReady);
#endif /* FEATURE_NETFLIX_PLAYREADY_DRM */

#ifdef FEATURE_DASH_WIDEVINE_DRM
            cdmInstanceObject->SetSecureOutputType(secure_output_type);
#endif /* FEATURE_DASH_WIDEVINE_DRM */

            g_cdm_instance_handle[index] = cdmInstanceObject;
            *pInstanceHandle = AVCU_CDM_INSTANCE_HANDLE_SET(index);
            AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Server_CreateInstance cdmInstanceHandle: 0x%x, index=%d",*pInstanceHandle, index));
            status = AVCU_CDM_API_STATUS_OK;
        }
    }
    else
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_Server_CreateInstance failed"));
    }

    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_Server_DestroyInstance(AVCU_CDM_API_DECRYPTER_HANDLE cdmInstanceHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
    uint32_t    index = 0U;
    CdmInstance *cdmInstanceObject = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_DestroyInstance");
    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    index = AVCU_CDM_INSTANCE_HANDLE_GET(cdmInstanceHandle);

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Server_DestroyInstance(): cdmInstanceHandle: 0x%x, index=%d", cdmInstanceHandle, index));

    if((index >= MAX_NUMBER_OF_CDM_INSTANCES) || (g_cdm_instance_handle[index] == NULL))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_Server_DestroyInstance(): cdmInstanceHandle: 0x%x not found", cdmInstanceHandle));
        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        cdmInstanceObject = g_cdm_instance_handle[index];

        /* Destroy all decrypters */
        cdmInstanceObject->DeleteAllCdmDecrypterSessions();

        /* Destroy the CDM Key Mapping Table (and its content) */
        cdmInstanceObject->DestroyKeyTable();

        /* Destroy the VGC DRM Object */
        cdmInstanceObject->DestroyVgcDrmObject();

        /* Destroy DRM session Mutex */
        cdmInstanceObject->DestroyCDMDecrypterSessionMutex();

        if(cdmInstanceObject != NULL)
        {
            cdmInstanceObject->~CdmInstance();
            (void)AVCU_CDM_MEM_free((void*)cdmInstanceObject);
            cdmInstanceObject = NULL;
        }
        g_cdm_instance_handle[index] = NULL;
    }

    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_Server_CleanUp (uint32_t sessionHandle)
{
    uint32_t    index = 0U;
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
    CdmInstance *cdmInstanceObject = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_CleanUp");

    /* search for a free slot */
    for(index = 0U; index < MAX_NUMBER_OF_CDM_INSTANCES; index++)
    {
        cdmInstanceObject = g_cdm_instance_handle[index];

        AVCU_CDM_DIAG_LOG_INFO(("cdmInstanceObject: 0x%x index:%d", cdmInstanceObject, index));
        if (cdmInstanceObject != NULL)
        {
            if (cdmInstanceObject->GetMediaKeySystemType() == CdmMediaKeySystemType_Netflix_PlayReady)
            {
                /* Destroy the CDM Key Mapping Table (and its content) */
                cdmInstanceObject->DestroyKeyTable();
            }

            /* Destroy all decrypters */
            cdmInstanceObject->DeleteAllCdmDecrypterSessions();

            /* Destroy the VGC DRM Object */
            cdmInstanceObject->DestroyVgcDrmObject();

            /* Destroy DRM session Mutex */
            cdmInstanceObject->DestroyCDMDecrypterSessionMutex();

            status = AVCU_API_DestroySession(cdmInstanceObject->GetAvcuSessionHandle());
            sessionHandle = AVCU_API_SESSION_HANDLE_ILLEGAL;
            cdmInstanceObject->~CdmInstance();
            (void)AVCU_CDM_MEM_free((void*)cdmInstanceObject);
            cdmInstanceObject = NULL;

            g_cdm_instance_handle[index] = NULL;
        }
    }

    if (sessionHandle != AVCU_API_SESSION_HANDLE_ILLEGAL)
    {
        AVCU_CDM_DIAG_LOG_INFO(("sessionHandle: 0x%x", sessionHandle));
        status = AVCU_API_DestroySession(sessionHandle);
        sessionHandle = AVCU_API_SESSION_HANDLE_ILLEGAL;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_API_SetAVCUSession(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                                    uint32_t avcuSessionHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    uint32_t index = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_SetAVCUSession");

    index = AVCU_CDM_INSTANCE_HANDLE_GET(cdmInstanceHandle);

    AVCU_CDM_DIAG_LOG_INFO(("cdmInstanceHandle: 0x%x, index=%d", cdmInstanceHandle, index));

    if((index >= MAX_NUMBER_OF_CDM_INSTANCES) || (g_cdm_instance_handle[index] == NULL))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("cdmInstanceHandle: 0x%x not found", cdmInstanceHandle));
    }
    else if(AVCU_CDM_API_STATUS_OK != (status = g_cdm_instance_handle[index]->SetAvcuSessionHandle(avcuSessionHandle)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Set AVCU Session failed, status 0x%x", status));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("Set AVCU Session succeed"));
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_API_RegisterSessionCallback(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                       void *userData,
                                       AVCU_CDM_API_SessionCallback sessionCallback)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    uint32_t index = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_RegisterSessionCallback");

    index = AVCU_CDM_INSTANCE_HANDLE_GET(cdmInstanceHandle);

    AVCU_CDM_DIAG_LOG_INFO(("cdmInstanceHandle: 0x%x, index=%d", cdmInstanceHandle, index));

    if((index >= MAX_NUMBER_OF_CDM_INSTANCES) || (g_cdm_instance_handle[index] == NULL))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("cdmInstanceHandle: 0x%x not found", cdmInstanceHandle));
    }
    else if(AVCU_CDM_API_STATUS_OK != (status = g_cdm_instance_handle[index]->SetSessionCallback(userData,sessionCallback)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Set AVCU SetSessionCallback failed, status 0x%x", status));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("Set AVCU SetSessionCallback succeed"));
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_Server_UpdateServiceCert( AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                              AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                             AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo,
                                             uint32_t httpCode)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    CdmInstance *cdmInstance = NULL;
    void *userData = NULL;
    AVCU_CDM_API_SessionCallback sessionCallback = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_UpdateServiceCertificate");
    AVCU_CDM_DIAG_LOG_PARAMS(("AVCU_CDM_Server_UpdateServiceCert(): CdmDecrypterHandle: 0x%x, serviceCertificateDataLen=: %d, serviceCertificateData: \"%.10s\"",
                                    cdmDecrypterHandle, serviceCertificateInfo->serviceCertificateData.size, serviceCertificateInfo->serviceCertificateData.pData));
    if(NULL == (cdmInstance = GetCdmInstance(cdmInstanceHandle)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("CdmInstance not found for handle (0x%x)", cdmInstanceHandle));
    }
    else
    {
        cdmInstance->GetSessionCallbackData(&userData);
        cdmInstance->GetSessionCallback(&sessionCallback);
        if (!SYSTEM_STATUS_IS_OK(status = AVCU_CDM_Server_ServiceCertUpdateNonIpc(cdmInstanceHandle,
                                            cdmDecrypterHandle,
                                            userData,
                                            sessionCallback,
                                            serviceCertificateInfo,
                                            httpCode)))
        {
            AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Server_ServiceCertUpdateNonIpc() failed, status = %08x", status));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = AVCU_CDM_Server_GenerateKeyNonIpc(cdmDecrypterHandle, userData, sessionCallback)))
        {
            AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Server_GenerateKeyNonIpc() failed, status = %08x", status));
        }
    }
    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS AVCU_CDM_Server_SetServiceCert(
                                          AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                          AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                          AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    CdmInstance *cdmInstance = NULL;
    void *userData;
    AVCU_CDM_API_SessionCallback sessionCallback;
    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_SetServiceCert");

    AVCU_CDM_DIAG_LOG_PARAMS(("AVCU_CDM_Server_SetServiceCert(): CdmDecrypterHandle: 0x%x, serviceCertificateDataLen=: %d, serviceCertificateData: \"%.10s\"",
                                cdmDecrypterHandle, serviceCertificateInfo->serviceCertificateData.size,  serviceCertificateInfo->serviceCertificateData.pData));
    if(NULL == (cdmInstance = GetCdmInstance(cdmInstanceHandle)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("CdmInstance not found for handle (0x%x)", cdmInstanceHandle));
    }
    else
    {
        cdmInstance->GetSessionCallbackData(&userData);
        cdmInstance->GetSessionCallback(&sessionCallback);
        if (!SYSTEM_STATUS_IS_OK(status = AVCU_CDM_Server_ServiceCertSetNonIpc(cdmInstanceHandle,
                                                                                cdmDecrypterHandle,
                                                                                userData,
                                                                                sessionCallback,
                                                                                serviceCertificateInfo)))
        {
            AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Server_ServiceCertSetNonIpc() failed, status = %08x", status));
        }
    }
    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_Server_HandleSecureStop_Services(const uint8_t* message, uint16_t msg_size)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
#ifdef FEATURE_NETFLIX_PLAYREADY_DRM
    AVCU_CDM_IPC_MESSAGE *session_msg = (AVCU_CDM_IPC_MESSAGE *) message;
    AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle = session_msg->payload.secureStopService.cdmDecrypterHandle;
    uint32_t index = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_HandleSecureStop_Services");

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Server_HandleSecureStop_Services(): CdmDecrypterHandle: 0x%x", cdmInstanceHandle));

    index = AVCU_CDM_INSTANCE_HANDLE_GET(cdmInstanceHandle);

    AVCU_CDM_DIAG_LOG_INFO(("cdmInstanceHandle: 0x%x, index=%d", cdmInstanceHandle, index));

    if((index >= MAX_NUMBER_OF_CDM_INSTANCES) || (g_cdm_instance_handle[index] == NULL))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("cdmInstanceHandle: 0x%x not found", cdmInstanceHandle));
    }
    else if(AVCU_CDM_API_STATUS_OK != (status = g_cdm_instance_handle[index]->CDM_HandleSecureStop_Services(message, msg_size)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("CDM_HandleSecureStop_Services failed, status 0x%x", status));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("CDM_HandleSecureStop_Services succeed"));
    }
    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
#endif /* FEATURE_NETFLIX_PLAYREADY_DRM */
    return status;
}

SYSTEM_STATUS AVCU_CDM_DestroyFactoryInstance( void )
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_DestroyFactoryInstance");
    /* Destroy Decrypter Factory Instance */
    if((status = CdmDecrypterFactory::DestroyCdmDecrypterFactoryInstance()) != AVCU_CDM_API_STATUS_OK)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Failed to destroy factory instance"));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("Successfully destroyed factory instance"));
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AVCU_CDM_Server_DeleteDecrypterInstance(AVCU_CDM_API_DECRYPTER_HANDLE cdmInstanceHandle, AVCU_CDM_API_DECRYPTER_HANDLE decrypterHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
    uint32_t    index = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_DeleteDecrypterInstance");

    index = AVCU_CDM_INSTANCE_HANDLE_GET(cdmInstanceHandle);

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Server_DeleteDecrypterInstance(): CdmDecrypterHandle: 0x%x, cdmInstanceHandle: 0x%x, index=%d",decrypterHandle, cdmInstanceHandle, index));

    if((index >= MAX_NUMBER_OF_CDM_INSTANCES) || (g_cdm_instance_handle[index] == NULL))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("cdmInstanceHandle = 0x%x", cdmInstanceHandle));
        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        status = g_cdm_instance_handle[index]->DeleteCdmDecrypterSession(decrypterHandle);
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_Server_SetCacheDirectory(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle, SYSTEMLOCATOR_Handle cacheDirLocatorHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
    uint32_t    index = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_DeleteDecrypterInstance");

    index = AVCU_CDM_INSTANCE_HANDLE_GET(cdmInstanceHandle);

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Server_SetCacheDirectory() cdmInstanceHandle: 0x%x, index=%d", cdmInstanceHandle, index));

    if((index >= MAX_NUMBER_OF_CDM_INSTANCES) || (g_cdm_instance_handle[index] == NULL))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("cdmInstanceHandle = 0x%x", cdmInstanceHandle));
        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        status = g_cdm_instance_handle[index]->SetCacheDirHandle(cacheDirLocatorHandle);
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

/** @brief Create a CDM session instance for the corresponding CDM decrypter.
 *  @param[in] cdmInstanceHandle handle to the CDM instance
 *  @param[in] mediaKeySystemHandle - Media Key system
 *  @param[in] initDataHandle - Initialization data consists of container-specific data used for Key Request generation
 *  @param[in] appDataHandle - Carries application-specific data with the Key Request
 *  @param[out] pCdmDecrypterHandle handle to the CDM decrypter instance
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if failed
 *  @retval #AVCU_CDM_API_STATUS_NOT_SUPPORTED if the api is not supported.
 */
SYSTEM_STATUS AVCU_CDM_Server_CreateDecrypterInstance(const AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                                      const uint8_t* pEventData,
                                                      uint16_t msg_size,
                                                      AVCU_CDM_API_DECRYPTER_HANDLE *pCdmDecrypterHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    uint32_t index = 0U;
    AVCU_CDM_IPC_MESSAGE *pSessionMsg = (AVCU_CDM_IPC_MESSAGE*)pEventData;
    SYSTEMSTRING_Handle             mediaKeySytemSysHandle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle             appDataSysHandle = SYSTEMSTRING_NULL_HANDLE;    /* Freed when AVCU_CDM_Server_MediaKeyRemove is called */
    uint8_t* initData_p = NULL;                                                     /* Freed when AVCU_CDM_Server_MediaKeyRemove is called */

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_CreateDecrypterInstance");

    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    index = AVCU_CDM_INSTANCE_HANDLE_GET(cdmInstanceHandle);

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Server_CreateDecrypterInstance() cdmInstanceHandle: 0x%x, index=%d", cdmInstanceHandle, index));

    if((index >= MAX_NUMBER_OF_CDM_INSTANCES) || (g_cdm_instance_handle[index] == NULL))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("cdmInstanceHandle: 0x%x invalid", cdmInstanceHandle));
    }
    else if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_CreateLong( (const uint8_t*)pSessionMsg->payload.createDecrypterInfo.mediaKeySytemBuff.pBuf,
                                                       pSessionMsg->payload.createDecrypterInfo.mediaKeySytemBuff.szData,
                                                       SYSTEMSTRING_ENCODING_ISO_8859_1,
                                                       SYSTEMLANG_ISO639_any,
                                                       true,
                                                       &mediaKeySytemSysHandle))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("System string create failed"));
    }
    else if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_CreateLong( (const uint8_t*)pSessionMsg->payload.createDecrypterInfo.appDataBuff.pBuf,
                                                            pSessionMsg->payload.createDecrypterInfo.appDataBuff.szData,
                                                            SYSTEMSTRING_ENCODING_ISO_8859_1,
                                                            SYSTEMLANG_ISO639_any,
                                                            true,
                                                            &appDataSysHandle))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("System string create failed"));
    }
    else if((initData_p = (uint8_t *) AVCU_CDM_MEM_malloc(pSessionMsg->payload.createDecrypterInfo.initDataBuff.szData + 1)) == NULL)//Additional one byte to NULL terminate it
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_MEM_malloc"));
    }
    else
    {
        /*
         * OEM Crypto session is used to copy the clear samples to secure contig memory.
         * As crypto session created in avcu create session & WV CDM can't coexists,
         * Crypto session created to copy the clear samples has to be closed/terminated
         * before create the CDM (WV,Playready, etc.,) session if already opened.
         *
         * This function will not affect the platform which do not support SMP.
         */
        AVCU_CDM_SERVER_INTERNAL_CloseOEMCryptoSession();

        memset(initData_p, '\0', (pSessionMsg->payload.createDecrypterInfo.initDataBuff.szData + 1));

        memcpy((void*)initData_p, (const void*)pSessionMsg->payload.createDecrypterInfo.initDataBuff.pBuf, (uint32_t)pSessionMsg->payload.createDecrypterInfo.initDataBuff.szData);

        if(AVCU_CDM_API_STATUS_OK != (status = g_cdm_instance_handle[index]->GetCdmDecrypterSession(
                                                                                                cdmInstanceHandle, mediaKeySytemSysHandle, initData_p,
                                                                                                pSessionMsg->payload.createDecrypterInfo.initDataBuff.szData,
                                                                                                appDataSysHandle, pCdmDecrypterHandle)) )
        {
            AVCU_CDM_DIAG_LOG_ERROR(("GetCdmDecrypterSession Failed"));
        }
        else
        {
            AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Server_CreateDecrypterInstance(): CdmDecrypterHandle: 0x%x created for cdmInstanceHandle: 0x%x", *pCdmDecrypterHandle, cdmInstanceHandle));

        }
    }

    /* Delete the init Data*/
    if(initData_p != NULL)
    {
        AVCU_CDM_MEM_free(initData_p);
    }
    if(mediaKeySytemSysHandle != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(mediaKeySytemSysHandle);
    }
    if(appDataSysHandle != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(appDataSysHandle);
    }

    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}


void AVCU_CDM_Server_GenerateKey(const uint8_t* message, uint16_t msg_size)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE *session_msg = (AVCU_CDM_IPC_MESSAGE *) message;
    CdmDecrypterSession * cdmDecrypterSessionInstance = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_GenerateKey");

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Server_GenerateKey(): CdmDecrypterHandle: 0x%x", session_msg->payload.generateKeyInfo.cdmDecrypterHandle));

    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    status = GetCdmDecrypterSessionInstance(session_msg->payload.generateKeyInfo.cdmDecrypterHandle, &cdmDecrypterSessionInstance);
    if( status == AVCU_CDM_API_STATUS_OK)
    {
        /* Send event to the state machine handler */
        cdmDecrypterSessionInstance->handleEvent(CdmDecrypterSessionEvent_RequestLicense, message, (uint32_t)msg_size);
    }

    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return;
}

SYSTEM_STATUS AVCU_CDM_Server_GenerateKeyNonIpc(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                                            const void *userData,
                                                            AVCU_CDM_API_SessionCallback sessionCallback)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE message;
    CdmDecrypterSession *cdmDecrypterSessionInstance = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_GenerateKeyNonIpc");

    AVCU_CDM_DIAG_LOG_INFO(("cdmDecrypterHandle: 0x%x", cdmDecrypterHandle));

    status = GetCdmDecrypterSessionInstance(cdmDecrypterHandle, &cdmDecrypterSessionInstance);
    if( status == AVCU_CDM_API_STATUS_OK)
    {
        memset(&message, 0, sizeof(AVCU_CDM_IPC_MESSAGE));
        // Set the handle invalid so the rest of the module knows not to send an IPC reply
        message.clientId = IPC_HANDLE_INVALID;
        message.payload.generateKeyInfo.userData = userData;
        message.payload.generateKeyInfo.cdmDecrypterHandle = cdmDecrypterHandle;
        message.payload.generateKeyInfo.cdmSessionCallback = sessionCallback;
        /* Send event to the state machine handler */
        cdmDecrypterSessionInstance->handleEvent(CdmDecrypterSessionEvent_RequestLicense, (uint8_t *)&message, (uint32_t)sizeof(message));

        if(CdmDecrypterStateId_Error == cdmDecrypterSessionInstance->GetCurrentState())
        {
            status = AVCU_CDM_API_STATUS_ERROR;
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_Server_DownloadKeyNonIpc(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                                            const void *userData,
                                                            AVCU_CDM_API_SessionCallback sessionCallback,
                                                            const uint8_t * keyUri)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE message;
    CdmDecrypterSession *cdmDecrypterSessionInstance = NULL;
    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_DownloadKeyNonIpc");

    AVCU_CDM_DIAG_LOG_INFO(("cdmDecrypterHandle: 0x%x", cdmDecrypterHandle));

    status = GetCdmDecrypterSessionInstance(cdmDecrypterHandle, &cdmDecrypterSessionInstance);
    if( status == AVCU_CDM_API_STATUS_OK)
    {
        memset(&message, 0, sizeof(AVCU_CDM_IPC_MESSAGE));
        // Set the handle invalid so the rest of the module knows not to send an IPC reply
        message.clientId = IPC_HANDLE_INVALID;
        message.payload.downloadKeyInfo.userData            = userData;
        message.payload.downloadKeyInfo.cdmDecrypterHandle  = cdmDecrypterHandle;
        message.payload.downloadKeyInfo.cdmSessionCallback  = sessionCallback;
        message.payload.downloadKeyInfo.keyUri              = keyUri;
        /* Send event to the state machine handler */
        cdmDecrypterSessionInstance->handleEvent(CdmDecrypterSessionEvent_DownloadKey, (uint8_t *)&message, (uint32_t)sizeof(message));

        if(CdmDecrypterStateId_Error == cdmDecrypterSessionInstance->GetCurrentState())
        {
            status = AVCU_CDM_API_STATUS_ERROR;
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_Server_ServiceCertSetNonIpc(
                                                    AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                                    AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                                    const void *userData,
                                                    AVCU_CDM_API_SessionCallback sessionCallback,
                                                    AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE message;
    CdmDecrypterSession * cdmDecrypterSessionInstance = NULL;
    CdmInstance     *cdmInstance = NULL;
    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_ServiceCertSetNonIpc");

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Server_ServiceCertSetNonIpc(): CdmDecrypterHandle: 0x%x", cdmDecrypterHandle));

    status = GetCdmDecrypterSessionInstance(cdmDecrypterHandle, &cdmDecrypterSessionInstance);
    if( status == AVCU_CDM_API_STATUS_OK)
    {
        cdmInstance = GetCdmInstance( cdmInstanceHandle);
        memset(&message, 0, sizeof(AVCU_CDM_IPC_MESSAGE));
        // Set the handle invalid so the rest of the module knows not to send an IPC reply
        message.clientId = IPC_HANDLE_INVALID;
        message.payload.serviceCertificateInfo.cdmDecrypterHandle = cdmDecrypterHandle;
        message.payload.serviceCertificateInfo.userData = userData;
        message.payload.serviceCertificateInfo.cdmSessionCallback = sessionCallback;
        message.payload.serviceCertificateInfo.serviceCertificateBuff.pBuf = (void*)serviceCertificateInfo->serviceCertificateData.pData;
        message.payload.serviceCertificateInfo.serviceCertificateBuff.szData= serviceCertificateInfo->serviceCertificateData.size;
        /* Send event to the state machine handler */
        cdmDecrypterSessionInstance->handleEvent(CdmDecrypterSessionEvent_ServiceCertSet, (uint8_t *)&message, (uint32_t)sizeof(message));
        status = message.status;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS AVCU_CDM_Server_ServiceCertUpdateNonIpc(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                                                             AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                                                             const void *userData,
                                                                             AVCU_CDM_API_SessionCallback sessionCallback,
                                                                             AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo,
                                                                             uint32_t httpCode)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE message;
    CdmDecrypterSession * cdmDecrypterSessionInstance = NULL;
    CdmInstance     *cdmInstance = NULL;
    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_ServiceCertUpdateNonIpc");

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Server_ServiceCertUpdateNonIpc(): CdmDecrypterHandle: 0x%x", cdmDecrypterHandle));

    status = GetCdmDecrypterSessionInstance(cdmDecrypterHandle, &cdmDecrypterSessionInstance);
    if( status == AVCU_CDM_API_STATUS_OK)
    {
        cdmInstance = GetCdmInstance( cdmInstanceHandle);
        memset(&message, 0, sizeof(AVCU_CDM_IPC_MESSAGE));
        // Set the handle invalid so the rest of the module knows not to send an IPC reply
        message.clientId = IPC_HANDLE_INVALID;
        message.payload.serviceCertificateInfo.cdmDecrypterHandle = cdmDecrypterHandle;
        message.payload.serviceCertificateInfo.userData = userData;
        message.payload.serviceCertificateInfo.cdmSessionCallback = sessionCallback;
        message.payload.serviceCertificateInfo.serviceCertificateBuff.pBuf = (void*)serviceCertificateInfo->serviceCertificateData.pData;
        message.payload.serviceCertificateInfo.serviceCertificateBuff.szData= serviceCertificateInfo->serviceCertificateData.size;
        message.payload.serviceCertificateInfo.httpCode= httpCode;
        /* Send event to the state machine handler */
        cdmDecrypterSessionInstance->handleEvent(CdmDecrypterSessionEvent_ServiceCertUpdate,
                                                (uint8_t *)&message, (uint32_t)sizeof(message));
        status = message.status;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

void AVCU_CDM_Server_ProvisionResponseUpdate(const uint8_t* message, uint16_t msg_size)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE *session_msg = (AVCU_CDM_IPC_MESSAGE *) message;
    CdmDecrypterSession * cdmDecrypterSessionInstance = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_ProvisionResponseUpdate");

    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Server_ProvisionResponseUpdate(): CdmDecrypterHandle: 0x%x", session_msg->payload.provisionResponseUpdateInfo.cdmDecrypterHandle));

    status = GetCdmDecrypterSessionInstance(session_msg->payload.provisionResponseUpdateInfo.cdmDecrypterHandle, &cdmDecrypterSessionInstance);
    if( status == AVCU_CDM_API_STATUS_OK)
    {
        /* Send event to the state machine handler */
        cdmDecrypterSessionInstance->handleEvent(CdmDecrypterSessionEvent_ProvisionResponseUpdate,  message,(uint32_t)msg_size);
    }

    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return;
}

SYSTEM_STATUS AVCU_CDM_Server_ProvisionResponseUpdateNonIpc(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                                                                const void *userData,
                                                                                AVCU_CDM_API_SessionCallback sessionCallback,
                                                                                const uint8_t *provisionResponseData,
                                                                                uint32_t    provisionResponseDataLen)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE message;
    CdmDecrypterSession * cdmDecrypterSessionInstance = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_ProvisionResponseUpdateNonIpc");

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Server_ProvisionResponseUpdateNonIpc(): CdmDecrypterHandle: 0x%x", cdmDecrypterHandle));

    status = GetCdmDecrypterSessionInstance(cdmDecrypterHandle, &cdmDecrypterSessionInstance);
    if( status == AVCU_CDM_API_STATUS_OK)
    {
        memset(&message, 0, sizeof(AVCU_CDM_IPC_MESSAGE));
        // Set the handle invalid so the rest of the module knows not to send an IPC reply
        message.clientId = IPC_HANDLE_INVALID;
        message.payload.provisionResponseUpdateInfo.cdmDecrypterHandle = cdmDecrypterHandle;
        message.payload.provisionResponseUpdateInfo.userData = userData;
        message.payload.provisionResponseUpdateInfo.cdmSessionCallback = sessionCallback;
        message.payload.provisionResponseUpdateInfo.provisionDataBuff.pBuf = (void*)provisionResponseData;
        message.payload.provisionResponseUpdateInfo.provisionDataBuff.szData = provisionResponseDataLen;
        /* Send event to the state machine handler */
        cdmDecrypterSessionInstance->handleEvent(CdmDecrypterSessionEvent_ProvisionResponseUpdate,  (uint8_t *)&message,(uint32_t)sizeof(message));
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS AVCU_CDM_Server_MediaKeyUpdateNonIpc(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                          const void *userData,
                                            AVCU_CDM_API_SessionCallback sessionCallback,
                                            const uint8_t *licenseResponseData,
                                            uint32_t    responseDataLen)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE message;
    CdmDecrypterSession * cdmDecrypterSessionInstance = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_MediaKeyUpdateNonIpc");

    AVCU_CDM_DIAG_LOG_INFO(("CdmDecrypterHandle: 0x%x", cdmDecrypterHandle));

    status = GetCdmDecrypterSessionInstance(cdmDecrypterHandle, &cdmDecrypterSessionInstance);
    if( status == AVCU_CDM_API_STATUS_OK)
    {
        memset(&message, 0, sizeof(AVCU_CDM_IPC_MESSAGE));
        // Set the handle invalid so the rest of the module knows not to send an IPC reply
        message.clientId = IPC_HANDLE_INVALID;
        message.payload.mediaKeyUpdateInfo.cdmDecrypterHandle = cdmDecrypterHandle;
        message.payload.mediaKeyUpdateInfo.userData = userData;
        message.payload.mediaKeyUpdateInfo.cdmSessionCallback = sessionCallback;
        message.payload.mediaKeyUpdateInfo.licenseDataBuff.pBuf = (void*)licenseResponseData;
        message.payload.mediaKeyUpdateInfo.licenseDataBuff.szData = responseDataLen;
        /* Send event to the state machine handler */
        cdmDecrypterSessionInstance->handleEvent(CdmDecrypterSessionEvent_Update,  (uint8_t *)&message,(uint32_t)sizeof(message));
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

void AVCU_CDM_Server_MediaKeyUpdate(const uint8_t* message, uint16_t msg_size)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE *session_msg = (AVCU_CDM_IPC_MESSAGE *) message;
    CdmDecrypterSession * cdmDecrypterSessionInstance = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_MediaKeyUpdate");

    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Server_MediaKeyUpdate(): CdmDecrypterHandle: 0x%x", session_msg->payload.mediaKeyUpdateInfo.cdmDecrypterHandle));

    status = GetCdmDecrypterSessionInstance(session_msg->payload.mediaKeyUpdateInfo.cdmDecrypterHandle, &cdmDecrypterSessionInstance);
    if( status == AVCU_CDM_API_STATUS_OK)
    {
        /* Send event to the state machine handler */
        cdmDecrypterSessionInstance->handleEvent(CdmDecrypterSessionEvent_Update, message, (uint32_t)msg_size);
    }

    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return;
}

SYSTEM_STATUS AVCU_CDM_Server_MediaKeyCloseNonIpc(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE message;
    CdmDecrypterSession * cdmDecrypterSessionInstance = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_MediaKeyCloseNonIpc");

    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_INFO(("CdmDecrypterHandle: 0x%x", cdmDecrypterHandle));

    status = GetCdmDecrypterSessionInstance(cdmDecrypterHandle, &cdmDecrypterSessionInstance);
    if(status == AVCU_CDM_API_STATUS_OK)
    {
        memset(&message, 0, sizeof(AVCU_CDM_IPC_MESSAGE));

        // Set the handle invalid so the rest of the module knows not to send an IPC reply
        message.clientId = IPC_HANDLE_INVALID;
        message.payload.cdmDecrypterHandle = cdmDecrypterHandle;

        /* Send event to the state machine handler */
        cdmDecrypterSessionInstance->handleEvent(CdmDecrypterSessionEvent_Close, (uint8_t *) &message, sizeof(message));
    }

    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

void AVCU_CDM_Server_MediaKeyClose(const uint8_t* message, uint16_t msg_size)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE *session_msg = (AVCU_CDM_IPC_MESSAGE *) message;
    CdmDecrypterSession * cdmDecrypterSessionInstance = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_MediaKeyClose");

    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Server_MediaKeyClose(): CdmDecrypterHandle: 0x%x", session_msg->payload.cdmDecrypterHandle));

    status = GetCdmDecrypterSessionInstance(session_msg->payload.cdmDecrypterHandle, &cdmDecrypterSessionInstance);
    if( status == AVCU_CDM_API_STATUS_OK)
    {
        /* Send event to the state machine handler */
        cdmDecrypterSessionInstance->handleEvent(CdmDecrypterSessionEvent_Close, message, (uint32_t)msg_size);
    }
    else
    {
        /* still aknowledge client */
        AVCU_CDM_StateMachine_SendStatusToClient(message, (uint32_t)msg_size, AVCU_CDM_API_STATUS_ERROR);
    }
    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return;
}

void AVCU_CDM_Server_MediaKeyRemove(const uint8_t* message, uint16_t msg_size)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS status_tmp = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE *session_msg = (AVCU_CDM_IPC_MESSAGE *) message;
    CdmDecrypterSession * cdmDecrypterSessionInstance = NULL;
    AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_MediaKeyRemove");

    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Server_MediaKeyRemove(): CdmDecrypterHandle: 0x%x", session_msg->payload.mediakeyRemoveInfo.cdmDecrypterHandle));

    status = GetCdmDecrypterSessionInstanceAndCdmInstance(session_msg->payload.mediakeyRemoveInfo.cdmDecrypterHandle, &cdmDecrypterSessionInstance, &cdmInstanceHandle);
    if( status == AVCU_CDM_API_STATUS_OK)
    {
        /* Send event to the state machine handler */
        if(cdmDecrypterSessionInstance != NULL)
        {
            cdmDecrypterSessionInstance->handleEvent(CdmDecrypterSessionEvent_Remove, message, (uint32_t)msg_size);
        }

        /* delete decrypter */
        if(AVCU_CDM_API_STATUS_OK == (status = AVCU_CDM_StateMachine_MediaKeyRemove(message, msg_size)) )
        {
            AVCU_CDM_DIAG_LOG_INFO(("Session removed."));
        }
        else
        {
            /* Will remain in the same state, print error log */
            AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_StateMachine_MediaKeyRemove failed"));
        }

        /* free up state machine */
        status_tmp = AVCU_CDM_Server_DeleteDecrypterInstance(cdmInstanceHandle, session_msg->payload.mediakeyRemoveInfo.cdmDecrypterHandle);
        if( AVCU_CDM_API_STATUS_OK != status_tmp )
        {
            status = status_tmp;
        }
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("Session does not exist, remove failed."));
    }

    /* send message to client to tell that everything is done */
    AVCU_CDM_StateMachine_SendStatusToClient(message, msg_size, status);

    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return;
}

SYSTEM_STATUS AVCU_CDM_Server_MediaKeyRemoveNonIpc(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
    SYSTEM_STATUS call_status;

    AVCU_CDM_IPC_MESSAGE message;
    CdmDecrypterSession * cdmDecrypterSessionInstance = NULL;
    AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_MediaKeyRemoveNonIpc");

    AVCU_CDM_DIAG_LOG_INFO(("CdmDecrypterHandle: 0x%x", cdmDecrypterHandle));

    status = GetCdmDecrypterSessionInstanceAndCdmInstance(cdmDecrypterHandle, &cdmDecrypterSessionInstance, &cdmInstanceHandle);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* Send event to the state machine handler */
        if (cdmDecrypterSessionInstance != NULL)
        {
            memset(&message, 0, sizeof(AVCU_CDM_IPC_MESSAGE));
            // Set the handle invalid so the rest of the module knows not to send an IPC reply
            message.clientId = IPC_HANDLE_INVALID;
            message.payload.cdmDecrypterHandle = cdmDecrypterHandle;

            cdmDecrypterSessionInstance->handleEvent(CdmDecrypterSessionEvent_Remove, (uint8_t *) &message, (uint32_t)sizeof(message));

            /* delete decrypter */
            if (SYSTEM_STATUS_IS_OK(call_status = AVCU_CDM_StateMachine_MediaKeyRemove((uint8_t *) &message, sizeof(message))))
            {
                AVCU_CDM_DIAG_LOG_INFO(("Session removed."));
            }
            else
            {
                /* Will remain in the same state, print error log */
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_StateMachine_MediaKeyRemove failed, status 0x%x", call_status));
                status = AVCU_CDM_API_STATUS_ERROR;
            }
        }

        /* free up state machine */
        if (SYSTEM_STATUS_IS_OK(call_status = AVCU_CDM_Server_DeleteDecrypterInstance(cdmInstanceHandle, cdmDecrypterHandle)))
        {
            AVCU_CDM_DIAG_LOG_INFO(("Decrypter Instance deleted"));
        }
        else
        {
            AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_Server_DeleteDecrypterInstance failed, status 0x%x", call_status));

            status = AVCU_CDM_API_STATUS_ERROR;
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

AVCU_CDM_API_INSTANCE_HANDLE AVCU_CDM_Server_GetInstanceHandleForAvcuSession(uint32_t avcuSessionHandle)
{
    CdmInstance * pCdmInstance = NULL;
    uint32_t idx = 0U;
    AVCU_CDM_API_INSTANCE_HANDLE handle = AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_GetInstanceHandleForAvcuSession");

    if( AVCU_CDM_API_STATUS_OK != GetCdmInstanceFromAvcuSession(avcuSessionHandle, &pCdmInstance) )  /* find CDM instance */
    {
        AVCU_CDM_DIAG_LOG_ERROR(("FindCdmInstance failed"));
    }
    else
    {
        // Now find what index it was at, and recreate the instance handle from that
        for(idx = 0U ; idx < MAX_NUMBER_OF_CDM_INSTANCES; idx++)
        {
            if (pCdmInstance == g_cdm_instance_handle[idx])
            {
                break;
            }
        }
        handle = AVCU_CDM_INSTANCE_HANDLE_SET(idx);
    }

    return handle;
}

/** @brief Decrypt data for the AVCU session
 *  @param[in]  avcuSessionHandle - AVCU session handle
 *  @param[in]  kid               - key id for sample to be decrypted
 *  @param[in]  pCiphertext       - encrypted data
 *  @param[in]  ciphertextLen     - encrypted data length
 *  @param[in]  iv                - initialization vector for sample
 *  @param[out] pCleartext - pointer clear text (decrypted data)
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if not found/failed
 */
SYSTEM_STATUS AVCU_CDM_Server_DecryptData(  uint32_t        avcuSessionHandle,
                                            const ACVU_CDM_RAW_DATA *pKeyId,
                                            uint8_t   *pCiphertext,
                                            const uint32_t  ciphertextLen,
                                            const ACVU_CDM_RAW_DATA *pInitVector,
                                            uint8_t         *pCleartext)
{
    SYSTEM_STATUS   status        = AVCU_CDM_API_STATUS_ERROR;
    CdmInstance     *pCdmInstance = NULL;
    CdmMediaKeySystemType mediaKeySystemType;
    CdmDecrypterSession * decrypterInstance = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_DecryptData");

    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    if(AVCU_CDM_API_STATUS_OK != (status = GetCdmInstanceFromAvcuSession(avcuSessionHandle, &pCdmInstance)))  /* find CDM instance */
    {
        AVCU_CDM_DIAG_LOG_ERROR(("GetCdmInstanceFromAvcuSession failed, status = 0x%X", status));
    }
    else
    {
        /* Get the Media key system type associated with the CDM instance */
        mediaKeySystemType = pCdmInstance->GetMediaKeySystemType();

        AVCU_CDM_DIAG_LOG_INFO(("Media key system type is: %d", mediaKeySystemType));

        switch(mediaKeySystemType)
        {
            case CdmMediaKeySystemType_ClearKey:
             #ifdef CLEARKEY_WITH_VGC
                if(AVCU_CDM_API_STATUS_OK != (status = pCdmInstance->DecryptData(pKeyId, pCiphertext, ciphertextLen, pInitVector, pCleartext)))
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("Clearkey Decrypt for the given data is failed, status = 0x%X", status));
                }
            #else
                /* Get the ClearKey Decrypter session which is associated with the given KID and decrypt the content with it */
                if(AVCU_CDM_API_STATUS_OK != (status = pCdmInstance->GetCdmDecrypterSession(pKeyId, &decrypterInstance)))
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("GetCdmDecrypterSessionInstance for the given KID is failed, status = 0x%X", status));
                }
                else if(AVCU_CDM_API_STATUS_OK != (status = decrypterInstance->Decrypt(pKeyId, pCiphertext, ciphertextLen, pInitVector, pCleartext)))
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("Clearkey Decrypt for the given data is failed, status = 0x%X", status));
                }
            #endif
                else
                {
                    /* Making MISRA happy */
                }

                break;
            case CdmMediaKeySystemType_PlayReady:
            case CdmMediaKeySystemType_Netflix_PlayReady:
                /* Get the PlayReady Decrypter session which is associated with the given KID and decrypt the content with it */
                if(AVCU_CDM_API_STATUS_OK != (status = pCdmInstance->GetCdmDecrypterSession(pKeyId, &decrypterInstance)))
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("GetCdmDecrypterSessionInstance for the given KID is failed, status = 0x%X", status));
                }
                else if(AVCU_CDM_API_STATUS_OK != (status = decrypterInstance->Decrypt(pKeyId, pCiphertext, ciphertextLen, pInitVector, pCleartext)))
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("PlayReady Decrypt for the given data is failed, status = 0x%X", status));
                }
                else
                {
                    /* Making MISRA happy */
                }
                break;
            case CdmMediaKeySystemType_WideVine:
                /* Get the PlayReady Decrypter session which is associated with the given KID and decrypt the content with it */
                if(AVCU_CDM_API_STATUS_OK != (status = pCdmInstance->GetCdmDecrypterSession(pKeyId, &decrypterInstance)))
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("GetCdmDecrypterSessionInstance for the given KID failed for Widevine, status = 0x%X", status));
                }
                else if(AVCU_CDM_API_STATUS_OK != (status = decrypterInstance->Decrypt(pKeyId, pCiphertext, ciphertextLen, pInitVector, pCleartext)))
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("Widevine Decrypt for the given data failed, status = 0x%X", status));
                }
                else
                {
                    /* Making MISRA happy */
                }
                break;

            default:
                AVCU_CDM_DIAG_LOG_ERROR(("Unsupported Media key system type for decryption, Type: %d", mediaKeySystemType));
                break;
        }

    }

    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_Server_DecryptSubsampleData(  uint32_t        avcuSessionHandle,
                                            const ACVU_CDM_RAW_DATA *pKeyId,
                                            uint8_t   *pCiphertext,
                                            const uint32_t  ciphertextLen,
                                            const ACVU_CDM_RAW_DATA *pInitVector,
                                            uint8_t         *pCleartext,
                                            AVCU_CDM_API_SUBSAMPLE_INFO subsample_info)
{
    SYSTEM_STATUS   status        = AVCU_CDM_API_STATUS_ERROR;
    CdmInstance     *pCdmInstance = NULL;
    CdmMediaKeySystemType mediaKeySystemType;
    CdmDecrypterSession * decrypterInstance = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_DecryptSubsampleData");

    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    if(AVCU_CDM_API_STATUS_OK != (status = GetCdmInstanceFromAvcuSession(avcuSessionHandle, &pCdmInstance)))  /* find CDM instance */
    {
        AVCU_CDM_DIAG_LOG_ERROR(("GetCdmInstanceFromAvcuSession failed, status = 0x%X", status));
    }
    else
    {
        /* Get the Media key system type associated with the CDM instance */
        mediaKeySystemType = pCdmInstance->GetMediaKeySystemType();

        AVCU_CDM_DIAG_LOG_INFO(("Media key system type is: %d", mediaKeySystemType));
        switch(mediaKeySystemType)
        {
            case CdmMediaKeySystemType_WideVine:
                /* Get the Widevine Decrypter session which is associated with the given KID and decrypt the content with it */
                if(AVCU_CDM_API_STATUS_OK != (status = pCdmInstance->GetCdmDecrypterSession(pKeyId, &decrypterInstance)))
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("CdmMediaKeySystemType_WideVine GetCdmDecrypterSessionInstance for the given KID is failed, status = 0x%X", status));
                }
                else if(AVCU_CDM_API_STATUS_OK != (status = decrypterInstance->DecryptSubSample(pKeyId, pCiphertext, ciphertextLen, pInitVector, pCleartext,subsample_info)))
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("CdmMediaKeySystemType_WideVine Decrypt for the given data is failed, status = 0x%X", status));
                }
                else
                {
                    /* Making MISRA happy */
                }
                break;

            default:
                AVCU_CDM_DIAG_LOG_ERROR(("Unsupported Media key system type for decryption, Type: %d", mediaKeySystemType));
                break;
        }

    }

    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

/** @brief Update the decrypter with device instance for the given decrypter handle
 *  @param[in]  cdmDecrypterHandle  - CDM decrypter handle
 *  @param[in]  deviceInstance      - Contigous memory device instance
 *  @retval #AVCU_CDM_API_STATUS_OK if set the decrypter successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if failed
 */
SYSTEM_STATUS AVCU_CDM_Server_UpdateDecrypterDeviceInstance(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                                            uint32_t                      deviceInstance)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    CdmDecrypterSession * cdmDecrypterSessionInstance = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_UpdateDecrypterDeviceInstance");

    AVCU_CDM_DIAG_LOG_INFO(("cdmDecrypterHandle: 0x%x", cdmDecrypterHandle));

    status = GetCdmDecrypterSessionInstance(cdmDecrypterHandle, &cdmDecrypterSessionInstance);
    if( status != AVCU_CDM_API_STATUS_OK)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("GetCdmDecrypterSessionInstance failed, status = 0x%X", status));
    }
    else
    {
        status = cdmDecrypterSessionInstance->UpdateDecrypterDeviceInstance(deviceInstance);
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_Server_SessionDecrypt(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                             int sectionInfoFlag,
                                             uint8_t * buffer,
                                             uint32_t bufferLen,
                                             const uint8_t * keyId,
                                             uint32_t keyIdLen,
                                             uint8_t * iv)
{
    SYSTEM_STATUS status;
    CdmDecrypterSession * cdmDecrypterSessionInstance = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_SessionDecrypt");

    AVCU_CDM_DIAG_LOG_INFO(("cdmDecrypterHandle: 0x%x", cdmDecrypterHandle));

    if (!SYSTEM_STATUS_IS_OK(status = GetCdmDecrypterSessionInstance(cdmDecrypterHandle, &cdmDecrypterSessionInstance)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("GetCdmDecrypterSessionInstance failed, status = 0x%X", status));
    }
    else
    {
        status = cdmDecrypterSessionInstance->Decrypt(sectionInfoFlag,
                                                      buffer,
                                                      bufferLen,
                                                      keyId,
                                                      keyIdLen,
                                                      iv);
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_Server_SessionGetDecryptionParams(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                                         AVCU_CDM_API_SESSION_DECRYPTION_PARAMS * decryption_params)
{
    SYSTEM_STATUS status;
    CdmDecrypterSession * cdmDecrypterSessionInstance = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_SessionGetDecryptionParams");

    AVCU_CDM_DIAG_LOG_INFO(("cdmDecrypterHandle: 0x%x", cdmDecrypterHandle));

    if (!SYSTEM_STATUS_IS_OK(status = GetCdmDecrypterSessionInstance(cdmDecrypterHandle, &cdmDecrypterSessionInstance)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("GetCdmDecrypterSessionInstance failed, status = 0x%X", status));
    }
    else
    {
        status = cdmDecrypterSessionInstance->GetDecryptionParams(decryption_params);
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

AVCU_CDM_API_SessionCallback AVCU_CDM_Server_Get_SessionCallback(uint32_t avcuSessionHandle)
{
    CdmInstance * pCdmInstance = NULL;
   AVCU_CDM_API_SessionCallback cdmSessionCallback;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_Get_SessionCallback");

    if( AVCU_CDM_API_STATUS_OK != GetCdmInstanceFromAvcuSession(avcuSessionHandle, &pCdmInstance) )  /* find CDM instance */
    {
        AVCU_CDM_DIAG_LOG_ERROR(("FindCdmInstance failed"));
    }
    else
    {
        pCdmInstance->GetSessionCallback(&cdmSessionCallback);
    }
        return cdmSessionCallback;
}
void * AVCU_CDM_Server_Get_SessionCallbackData(uint32_t avcuSessionHandle)
{
    CdmInstance * pCdmInstance = NULL;
   void *sessionCbPrivData;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_Get_SessionCallbackData");

    if( AVCU_CDM_API_STATUS_OK != GetCdmInstanceFromAvcuSession(avcuSessionHandle, &pCdmInstance) )  /* find CDM instance */
    {
        AVCU_CDM_DIAG_LOG_ERROR(("FindCdmInstance failed"));
    }
    else
    {
        pCdmInstance->GetSessionCallbackData(&sessionCbPrivData);
    }

    return sessionCbPrivData;
}

/*
 * AVCU_CDM_SERVER_INTERNAL_OpenOEMCryptoSession 
 * AVCU_CDM_SERVER_INTERNAL_CloseOEMCryptoSession
 * AVCU_CDM_SERVER_INTERNAL_CopyClearBuffer
 * These functions are internal function, hence cdm instance is not required
 */

/**  @brief Intialize and open the OME crypto session for SMP.
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS AVCU_CDM_SERVER_INTERNAL_OpenOEMCryptoSession (void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

#if defined(SUPPORT_CDM_v15) && defined(FEATURE_DASH_WIDEVINE_DRM)
    OEMCryptoResult OEMCryptoStatus;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_SERVER_INTERNAL_OpenOEMCryptionSession");

    OEMCryptoStatus = OEMCrypto_Initialize();
    if ( OEMCryptoStatus == OEMCrypto_SUCCESS )
    {
        OEMCryptoStatus = OEMCrypto_OpenSession (&g_OEMCryptoSession);
        if ( OEMCryptoStatus != OEMCrypto_SUCCESS )
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("OEMCrypto_OpenSession Failed error = %d", OEMCryptoStatus));
            OEMCryptoStatus = OEMCrypto_Terminate();
            DIAG_LOG_MIL(gAvcuSegmentId, ("OEMCrypto_Terminate status = %d", OEMCryptoStatus));
            g_OEMCryptoSession = INVALID_SESSION_ID;
            status = AVCU_CDM_API_STATUS_ERROR;
        }
        else
        {
            status = AVCU_CDM_API_STATUS_OK;
            DIAG_LOG_MIL(gAvcuSegmentId, ("OEMCrypto Session open successfull  = %d", g_OEMCryptoSession));
        }
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("OEMCrypto_Initialize Failed error = %d", OEMCryptoStatus));
        g_OEMCryptoSession = INVALID_SESSION_ID;
        status = AVCU_CDM_API_STATUS_ERROR;
    }
    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
#endif /* defined(SUPPORT_CDM_v15) && defined(FEATURE_DASH_WIDEVINE_DRM) */
    return status;
}

/**  @brief Close and Terminate OME crypto session for SMP.
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS AVCU_CDM_SERVER_INTERNAL_CloseOEMCryptoSession (void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
#if defined(SUPPORT_CDM_v15) && defined(FEATURE_DASH_WIDEVINE_DRM)
    OEMCryptoResult OEMCryptoStatus;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_SERVER_INTERNAL_CloseOEMCryptoSession");

    if ( g_OEMCryptoSession != INVALID_SESSION_ID )
    {
        OEMCryptoStatus = OEMCrypto_CloseSession(g_OEMCryptoSession);
        if ( OEMCryptoStatus == OEMCrypto_SUCCESS )
        {
            OEMCryptoStatus = OEMCrypto_Terminate();
            g_OEMCryptoSession = INVALID_SESSION_ID;
            DIAG_LOG_MIL(gAvcuSegmentId, ("OEMCrypto_Terminate status = %d", OEMCryptoStatus));
        }
        else
        {
            status = AVCU_CDM_API_STATUS_ERROR;
            DIAG_LOG_ERROR(gAvcuSegmentId, ("OEMCrypto Session close failed  = %d", OEMCryptoStatus));
        }
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("OEMCrypto Session Not exist"));
        status = AVCU_CDM_API_STATUS_ERROR;
    }
    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
#endif /* defined(SUPPORT_CDM_v15) && defined(FEATURE_DASH_WIDEVINE_DRM) */
    return status;
}

/**
 * @brief To copy clear Audio/Video to secure contig memory for SMP.
 *
 * @param[in]  stream_type - Stream type (Audio/video/Subtitle)
 * @param[in]  InBuffer - input data from heap/shared memory.
 * @param[in]  buffer_size - input buffer size.
 * @param[out] OutBuffer - output buffer (opaque handle).
 * @retval #AVCU_CDM_API_STATUS_OK if successful
 *         #AVCU_CDM_API_STATUS_ERROR in the event of an error
 */
SYSTEM_STATUS AVCU_CDM_SERVER_INTERNAL_CopyClearBuffer (
        uint32_t stream_type, const uint8_t *InBuffer, size_t buffer_size, void *OutBuffer)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
#if defined(SUPPORT_CDM_v15) && defined(FEATURE_DASH_WIDEVINE_DRM)
    OEMCryptoResult OEMCryptoStatus;
    OEMCrypto_DestBufferDesc dest_buffer;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_SERVER_INTERNAL_CopyClearBuffer");

    DIAG_LOG_INFO(gAvcuSegmentId, ("Enter OEMCryptoSession = %d InBuffer = %p buffer_size = %d, OutBuffer = %p",
                g_OEMCryptoSession, InBuffer, buffer_size, OutBuffer));

    if (stream_type == AVCU_API_STREAM_TYPE_SUBTITLE )
    {
        memcpy(OutBuffer,InBuffer,buffer_size);
        return AVCU_CDM_API_STATUS_OK;
    }

    /*
     * check CDM session is available or not, if available, then use
     * the cdm session to copy to clear buffer to secure region
     */
    if (AVCU_CDM_Server_IsCDMSessionAvailable() == AVCU_BOOL_TRUE)
    {
        return AVCU_CDM_API_STATUS_SESSION_AVAILABLE;
    }

    /* if cdm session not available, then check crypto session is exist or not */
    if ( g_OEMCryptoSession == INVALID_SESSION_ID )
    {
        /* OEM crypto session is closed, so open it here */
        AVCU_CDM_SERVER_INTERNAL_OpenOEMCryptoSession();
    }

    if ( g_OEMCryptoSession != INVALID_SESSION_ID )
    {
        /* OEM crypto session is available, so use it */
        if (stream_type == AVCU_API_STREAM_TYPE_VIDEO )
        {
            dest_buffer.type = OEMCrypto_BufferType_Secure;
            dest_buffer.buffer.secure.handle = OutBuffer;
            dest_buffer.buffer.secure.max_length = buffer_size;
            dest_buffer.buffer.secure.offset = 0;
        }
        else if (stream_type == AVCU_API_STREAM_TYPE_AUDIO )
        {
            dest_buffer.type = OEMCrypto_BufferType_Clear;
            dest_buffer.buffer.clear.address = (uint8_t *)OutBuffer;
            dest_buffer.buffer.clear.max_length = buffer_size;
        }
        else
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Unknown stream type %d", stream_type));
            return status;
        }

        DIAG_LOG_INFO(gAvcuSegmentId, ("Before call OEMCrypto_CopyBuffer"));
        OEMCryptoStatus = OEMCrypto_CopyBuffer(g_OEMCryptoSession,
                                             InBuffer,
                                             buffer_size,
                                             &dest_buffer,
                                             (OEMCrypto_FirstSubsample | OEMCrypto_LastSubsample));
        DIAG_LOG_MIL(gAvcuSegmentId, ("OEMCrypto_CopyBuffer status = %d\n", OEMCryptoStatus));

        if (OEMCryptoStatus == OEMCrypto_SUCCESS )
        {
            DIAG_LOG_MIL(gAvcuSegmentId, ("Fill data to opaque_handle [%p] for type %d", OutBuffer, stream_type));
            status = AVCU_CDM_API_STATUS_OK;
        }
        else
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Fill data to opaque_handle [%p] for type %d OEMCryptoStatus = %d", OutBuffer, stream_type, OEMCryptoStatus));
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
#endif /* defined(SUPPORT_CDM_v15) && defined(FEATURE_DASH_WIDEVINE_DRM) */

    return status;
}

/**
 * @brief To check any CDM instance and cdm decrypter session is avialable or not.
 *
 * @retval #TRUE if cdm session is available
 *         #FALSE otherwise
 */

AVCU_BOOL AVCU_CDM_Server_IsCDMSessionAvailable(void)
{
    CdmInstance * pCdmInstance = NULL;
    uint32_t idx = 0U;
    AVCU_BOOL cdm_session_found = AVCU_BOOL_FALSE;
    CdmDecrypterSession * decrypterInstance = NULL;
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_IsCDMSessionAvailable");

    // Now find what index it was at, and recreate the instance handle from that
    for(idx = 0U ; idx < MAX_NUMBER_OF_CDM_INSTANCES; idx++)
    {
        pCdmInstance = g_cdm_instance_handle[idx];

        if (g_cdm_instance_handle[idx] != NULL)
        {
            /* loop thru all the cdm decrypter session and get the active decrypter session instance */
            if(AVCU_CDM_API_STATUS_OK != (status = pCdmInstance->GetCdmDecrypterSession(&decrypterInstance)))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("GetCdmDecrypterSessionInstance for the CDM Instance failed, status = 0x%X", status));
            }
            else
            {
                /* cdm decrypter session found */
                cdm_session_found = AVCU_BOOL_TRUE;
            }
            break;
        }
    }
    return cdm_session_found;
}

