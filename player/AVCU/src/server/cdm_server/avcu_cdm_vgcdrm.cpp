/*
  Copyright (c) Cisco Limited 2016

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the license that you have entered into with NDS Limited.
  Use of this material without an express license from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/* project include files */
#include <new>

extern "C" {
#include "diag_log.h"
#include "memman_api.h"
#include "systemconfig.h"
#include "systemstring.h"

#include "vg_cadrm_api.h"
#include "vgc_session.h"
#include "vgc_drm_content.h"

#include "avcu_cdm_api.h"
#include "avcu_cdm_common.h"
#include "avcu_cdm_mem.h"

#include "ABR.h"

/** AVCU CDM Server segment ID for DIAG */
extern  uint32_t                gAvcuCdmSegmentId;
#define AVCU_CDM_DIAG_SEG_ID    gAvcuCdmSegmentId

}

#include "avcu_cdm_vgcdrm.hpp"
#include "avcu_cdm_decrypter.hpp"
#include "avcu_cdm_statemachine.hpp"

using namespace CDMCPP;

#define DESCRIPTOR_HEADER_SIZE 2u

#define SESSION_OPERATION_DESCRIPTOR_SIZE          5u
#define SESSION_CONTENT_TYPE_DESCRIPTOR_SIZE       1u
#define SESSION_ASSET_DESCRIPTOR_SIZE              256u
#define SESSION_LICENSE_AUTH_TOKEN_DESCRIPTOR_SIZE 256u
#define SESSION_SSID_DESCRIPTOR_SIZE               2u

#define MAX_DESC_LIST_LENGTH (DESCRIPTOR_HEADER_SIZE + SESSION_OPERATION_DESCRIPTOR_SIZE           \
                            + DESCRIPTOR_HEADER_SIZE + SESSION_CONTENT_TYPE_DESCRIPTOR_SIZE        \
                            + DESCRIPTOR_HEADER_SIZE + SESSION_ASSET_DESCRIPTOR_SIZE               \
                            + DESCRIPTOR_HEADER_SIZE + SESSION_LICENSE_AUTH_TOKEN_DESCRIPTOR_SIZE  \
                            + DESCRIPTOR_HEADER_SIZE + SESSION_SSID_DESCRIPTOR_SIZE)

static porting::map<uint32_t, CdmVGCDRMSession *> g_client_2_session;
static porting::map<VGC_DRM_HANDLE, CdmVGCDRMSession *> g_object_handle_2_session;

static uint8_t *find_descriptor_by_tag(uint8_t descriptor_tag, VG_UBYTE *desc_list, VG_ULONG desc_list_length)
{
    uint8_t *descriptor = NULL;
    uint32_t i = 0;

    while(i + 1 < desc_list_length)
    {
        if (desc_list[i] == descriptor_tag)
        {
            descriptor = &desc_list[i];

            break;
        }

        i += 2u + desc_list[i + 1u];
    }

    return descriptor;
}

static SYSTEM_STATUS getOperationStatusFromDescriptorList(VG_UBYTE *desc_list, VG_ULONG desc_list_length, uint32_t *operation_status)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    uint8_t *descriptor = find_descriptor_by_tag(VG_SESSION_OPERATION_STATUS_DESC_TAG, desc_list, desc_list_length);
    if (descriptor != NULL)
    {
        uint8_t descriptor_length = descriptor[1];

        if (descriptor_length >= 4)
        {
            *operation_status = (descriptor[2] << 24) |
                                (descriptor[3] << 16) |
                                (descriptor[4] << 8) |
                                (descriptor[5]);

            status = AVCU_CDM_API_STATUS_OK;
        }
    }

    return status;
}

static SYSTEM_STATUS getLicenseIdFromDescriptorList(VG_UBYTE *desc_list, VG_ULONG desc_list_length, uint8_t **license_id, uint16_t *license_id_length)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    uint8_t *descriptor = find_descriptor_by_tag(VG_SESSION_LICENSE_IDENTIFIER_DESC_TAG, desc_list, desc_list_length);
    if (descriptor != NULL)
    {
        uint8_t descriptor_length = descriptor[1];

        if (descriptor_length >= 2)
        {
            *license_id_length = (descriptor[2] << 8) | descriptor[3];

            if (*license_id_length > 0u)
            {
                *license_id = &descriptor[4];

                status = AVCU_CDM_API_STATUS_OK;
            }
        }
    }

    return status;
}

static SYSTEM_STATUS getBlobFromDescriptorList(VG_UBYTE *desc_list, VG_ULONG desc_list_length, uint8_t **blob, uint16_t *blob_length)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    uint8_t *descriptor = find_descriptor_by_tag(VG_SESSION_DRM_RESPONSE_BLOB_DESC_TAG, desc_list, desc_list_length);
    if (descriptor != NULL)
    {
        uint8_t descriptor_length = descriptor[1];

        if (descriptor_length >= 2)
        {
            *blob_length = (descriptor[2] << 8) | descriptor[3];

            if (*blob_length > 0u)
            {
                *blob = &descriptor[4];

                status = AVCU_CDM_API_STATUS_OK;
            }
        }
    }

    return status;
}

static VG_STATUS vgc_session_cb(VG_ULONG client_id, VG_ULONG session_handle, VG_ULONG notification_type, VG_ULONG desc_list_length, VG_UBYTE *desc_list)
{
    VG_STATUS vg_status = VG_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("vgc_session_notifcation_cb");

    switch(notification_type)
    {
        case VG_SESSION_NOTIFICATION_CLOSE_ACK:
        {
            AVCU_CDM_DIAG_LOG_INFO(("Received VG_SESSION_NOTIFICATION_CLOSE_ACK"));
        }
        break;

        case VG_SESSION_NOTIFICATION_COMMON:
        {
            uint32_t operation_status;
            uint16_t license_id_length = 0u;
            uint8_t *license_id = NULL;
            uint16_t blob_length = 0u;
            uint8_t *blob = NULL;

            AVCU_CDM_DIAG_LOG_INFO(("Received VG_SESSION_NOTIFICATION_COMMON"));

            if (g_client_2_session.find(client_id) != g_client_2_session.end())
            {
                CdmVGCDRMSession *session = g_client_2_session[client_id];

                if (AVCU_CDM_API_STATUS_OK != getOperationStatusFromDescriptorList(desc_list, desc_list_length, &operation_status))
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("Failed to find OPERATION STATUS DESCRIPTOR - ignoring notification"));

                    session->handleVgcLicenseIdUpdate(VG_SESSION_OPERATION_STATUS_FAILURE, NULL, 0);

                    vg_status = VG_STATUS_FAIL;
                }
                else if(operation_status == VG_SESSION_OPERATION_STATUS_OK)
                {
                    if (AVCU_CDM_API_STATUS_OK != getLicenseIdFromDescriptorList(desc_list, desc_list_length, &license_id, &license_id_length))
                    {
                        AVCU_CDM_DIAG_LOG_ERROR(("Failed to find LICENSE ID DESCRIPTOR - ignoring notification"));

                        session->handleVgcLicenseIdUpdate(VG_SESSION_OPERATION_STATUS_FAILURE, NULL, 0);

                        vg_status = VG_STATUS_FAIL;
                    }
                    else
                    {
                        session->handleVgcLicenseIdUpdate(operation_status, license_id, license_id_length);
                    }
                }
                else
                {
                    if (AVCU_CDM_API_STATUS_OK != getBlobFromDescriptorList(desc_list, desc_list_length, &blob, &blob_length))
                    {
                        AVCU_CDM_DIAG_LOG_ERROR(("Failed to find BLOB DESCRIPTOR - ignoring notification"));

                        vg_status = VG_STATUS_FAIL;
                    }
                    else
                    {
                        session->handleVgcErrorNotification(operation_status, blob, blob_length);
                    }

                    session->handleVgcLicenseIdUpdate(VG_SESSION_OPERATION_STATUS_FAILURE, NULL, 0);
                }
            }
            else
            {
                AVCU_CDM_DIAG_LOG_WARN(("Unknown client ID: %u - ignoring notification", client_id));

                vg_status = VG_STATUS_FAIL;
            }
        }
        break;

        default:
        {
            AVCU_CDM_DIAG_LOG_WARN(("Received unknown notification: %u", notification_type));

            vg_status = VG_STATUS_FAIL;
        }
    }

    return vg_status;
}

/**
 * @brief Content Object operation callback.
 *
 * This callback receives the result of Content Object operations.
 */
VGC_DRM_STATUS vgc_drm_content_operation_notify_callback(VGC_DRM_HANDLE obj_handle, uint32_t operation_id, uint32_t op_status, uint32_t cookie, uint32_t dest_length, uint8_t* next_iv)
{
    VGC_DRM_STATUS status = VGC_DRM_STATUS_OK;
    CdmVGCDRMSession * session;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("vgc_drm_content_operation_notify_callback");

    if (g_object_handle_2_session.find(obj_handle) != g_object_handle_2_session.end())
    {
        session = g_object_handle_2_session[obj_handle];
    }
    else
    {
        AVCU_CDM_DIAG_LOG_WARN(("Unknown objectHandle: %0x%x - ignoring notification", obj_handle));
        status = VGC_DRM_STATUS_FAIL;
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = session->handleContentOperationNotification(operation_id, op_status, cookie, dest_length, next_iv);
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}


CdmVGCDRMSession::CdmVGCDRMSession()
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmVGCDRMSession::CdmVGCDRMSession");

    uint32_t index = 0U;

    m_cdmInstanceHandle = AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL;
    m_next_iv = NULL;

    m_VGCDRMData.m_initData = NULL;
    m_VGCDRMData.m_initDataLength = 0U;
    m_VGCDRMData.m_appDataHandle = SYSTEMSTRING_NULL_HANDLE;
    m_VGCDRMData.m_licenseData = NULL;
    m_VGCDRMData.m_licenseLength = 0;
    m_currentStateId = CdmDecrypterStateId_Last;
    m_VGCDRMData.m_cdmSessionCallback = NULL;
    m_VGCDRMData.m_clientIdValid = false;
    m_VGCDRMData.m_clientId = 0;
    m_VGCDRMData.m_sessionHandleValid = false;
    m_VGCDRMData.m_sessionHandle = 0;
    m_VGCDRMData.m_decryptionObjectHandleValid = false;
    m_VGCDRMData.m_decryptionObjectHandle = 0;

    m_processChunkPending = false;
    m_contentOperationCookie = 0;

    for(index = CdmDecrypterStateId_Start; index < CdmDecrypterStateId_Last; index++)
    {
        m_StateList[index] = NULL;
    }

    SYSTEM_STATUS call_status;

    if (!SYSTEM_STATUS_IS_OK(call_status = VGC_DRM_Init()))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_CONTENT_Init() failed, status %x", call_status));
    }
    else if (!SYSTEM_STATUS_IS_OK(call_status = VGC_DRM_CONTENT_Init()))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_CONTENT_Init() failed, status %x", call_status));
        VGC_DRM_Term();
    }
    else if (!SYSTEM_STATUS_IS_OK(call_status = VGC_SESSION_Init()))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("VGC_SESSION_Init() failed, status %x", call_status));
        VGC_DRM_CONTENT_Term();
        VGC_DRM_Term();
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(0);
    return;
};

SYSTEM_STATUS CdmVGCDRMSession:: SetServiceCertificate(
                                                            AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo,
                                                            AVCU_CDM_API_SERVICE_CERT_RESPONSE_DATA *response_data)
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmVGCDRMSession::SetServiceCertificate");

    /* nothing to be done for now */

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

SYSTEM_STATUS CdmVGCDRMSession:: UpdateServiceCertificate(
                                                            AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo,
                                                            uint32_t httpCode,
                                                            AVCU_CDM_API_SERVICE_CERT_RESPONSE_DATA *response_data)
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmVGCDRMSession::UpdateServiceCertificate");

    /* nothing to be done for now */

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

SYSTEM_STATUS CdmVGCDRMSession::UpdateProvisioningResponse(
                            const uint8_t*                  provisioningResponseData,
                            uint32_t                        provisioningResponseLength,
                            AVCU_CDM_API_SessionCallback    cdmSessionCallback,
                            AVCU_CDM_API_EventType          *pEventType,
                            ACVU_CDM_RAW_DATA               *pLicenseRequest,
                            uint32_t                        *cdmStatus)
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmVGCDRMSession::UpdateProvisioningResponse");

    /* nothing to be done for now */

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

SYSTEM_STATUS CdmVGCDRMSession::TriggerSessionResponseCb(
                            AVCU_CDM_API_EventType eventType,
                            uint8_t *cdmResponseMsg,
                            uint32_t cdmResponseMsgSize)
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmVGCDRMSession::SendCDMResponse");

    /* nothing to be done for now */

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

/**
 * @brief Creates a VGCDRM session.
 *
 * @param[in] initData Pointer to a buffer containing the asset_id of the asset. This
 *                     is expected to be a sequence of bytes with no null terminator.
 * @param[in] initDataLength Length of the data in initData.
 * @praam[in] appDataHandle The token_id for the session.
 *
 * @retval #AVCU_CDM_API_STATUS_OK if successful
 * @retval #AVCU_CDM_API_STATUS_ERROR if an error occurs
 */
SYSTEM_STATUS CdmVGCDRMSession::CreateSession(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                              const uint8_t* initData,
                                              uint32_t initDataLength,
                                              const SYSTEMSTRING_Handle appDataHandle)
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_ERROR;
    uint32_t        index = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmVGCDRMSession::CreateSession");
    AVCU_CDM_DIAG_LOG_INFO(("CreateSession"));

    if (initData == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("initData(%p) invalid", initData));
    }
    else
    {
        void* temp_p = NULL;
        status = AVCU_CDM_API_STATUS_OK;

        m_cdmInstanceHandle = cdmInstanceHandle;

        /* allocate memory for state machine */
        temp_p = AVCU_CDM_MEM_malloc(sizeof(CdmDecrypterStateStart));
        if(temp_p != NULL)
        {
            m_StateList[CdmDecrypterStateId_Start] = new(temp_p) CdmDecrypterStateStart(this);
        }

        temp_p = NULL;
        temp_p = AVCU_CDM_MEM_malloc(sizeof(CdmDecrypterStateReady));
        if(temp_p != NULL)
        {
            m_StateList[CdmDecrypterStateId_Ready] = new(temp_p)  CdmDecrypterStateReady(this);
        }

        temp_p = NULL;
        temp_p = AVCU_CDM_MEM_malloc(sizeof(CdmDecrypterStatePending));
        if(temp_p != NULL)
        {
            m_StateList[CdmDecrypterStateId_Pending] = new(temp_p) CdmDecrypterStatePending(this);
        }

        temp_p = NULL;
        temp_p = AVCU_CDM_MEM_malloc(sizeof(CdmDecrypterStateError));
        if(temp_p != NULL)
        {
            m_StateList[CdmDecrypterStateId_Error] = new(temp_p) CdmDecrypterStateError(this);
        }

        temp_p = NULL;
        temp_p = AVCU_CDM_MEM_malloc(sizeof(CdmDecrypterStateClose));
        if(temp_p != NULL)
        {
            m_StateList[CdmDecrypterStateId_Close] = new(temp_p) CdmDecrypterStateClose(this);
        }

        for(index = CdmDecrypterStateId_Start; index < CdmDecrypterStateId_Last; index++)
        {
            if(m_StateList[index] == NULL)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("memory allocation for state id(%d) failed",index));
                status = AVCU_CDM_API_STATUS_ERROR;
                break;
            }
        }

        /* free m_StateList[] memory if any of the allocation fails */
        if(status != AVCU_CDM_API_STATUS_OK)
        {
            for(index = CdmDecrypterStateId_Start; index < CdmDecrypterStateId_Last; index++)
            {
                if(m_StateList[index] != NULL)
                {
                    m_StateList[index]->~CdmDecrypterState();
                    (void)AVCU_CDM_MEM_free((void*)m_StateList[index]);
                    m_StateList[index] = NULL;
                }
            }
            SetCurrentState(CdmDecrypterStateId_Last);
        }
        else
        {
            /* memory for SM allocated successfully */
            SetCurrentState(CdmDecrypterStateId_Start);

            // initData contains the asset id as a sequence of characters with no null terminator.
            // We want to add a null terminator as the VGC API expects this.
            m_VGCDRMData.m_initData = (uint8_t *) AVCU_CDM_MEM_calloc(1, initDataLength + 1);
            if (m_VGCDRMData.m_initData == NULL)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to allocate %u bytes for initData", initDataLength));
            }
            else
            {
                memcpy(m_VGCDRMData.m_initData, initData, initDataLength);
                m_VGCDRMData.m_initDataLength = initDataLength;
                m_VGCDRMData.m_appDataHandle = appDataHandle;
                m_VGCDRMData.m_licenseData = NULL;

                AVCU_CDM_DIAG_LOG_INFO(("m_appDataHandle(0x%x)", m_VGCDRMData.m_appDataHandle));
            }
        }
    }

    if (status != AVCU_CDM_API_STATUS_OK)
    {
        /* destroy all the system string handles here to prevent a leak in
         * case of error.*/
        if(appDataHandle != SYSTEMSTRING_NULL_HANDLE)
        {
            (void) SYSTEMSTRING_Destroy(appDataHandle);
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

/**
 * @brief Decode a system string in to a normal null-terminated C-string.
 *
 * @param [in]handle The SYSTEMSTRING to decode
 * @param [in]buffer The buffer in to which the resulting C-string should be written
 * @param [in,out]size As an input parameter this points to a variable set to the size of buffer.
 *                     Before exiting, this variable pointed to will be set to the length of the
 *                     decoded string including the null terminator.
 */
static SYSTEM_STATUS systemstring_2_cstring(SYSTEMSTRING_Handle handle, uint8_t* buffer, uint32_t *size)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    uint32_t actual_length = 0u;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("systemstring_2_cstring");

    if (SYSTEMSTRING_STATUS_OK != (status = SYSTEMSTRING_GetByteLength(handle, SYSTEMSTRING_ENCODING_UNCHANGED, &actual_length)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMSTRING_GetByteLength() failed, status = %08x", status));
    }
    else if (actual_length + 1 > (*size)) // + 1 to take in to account the null terminator we have to add
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Output buffer is not large enough to store %u bytes", actual_length));
    }
    else
    {
        (void)memset(buffer, 0, *size);

        if (SYSTEMSTRING_STATUS_OK != (status = SYSTEMSTRING_GetBytes(handle, SYSTEMSTRING_ENCODING_UNCHANGED, actual_length, size, buffer)))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMSTRING_GetBytes() failed, status = %08x", status));
        }
        else
        {
  
            status = AVCU_CDM_API_STATUS_OK;
        }

    }

    return status;
}

/*===========================================================================*/
VGC_DRM_STATUS CdmVGCDRMSession::vgc_drm_client_notify_callback(VGC_DRM_HANDLE obj_handle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    VGC_DRM_STATUS drm_status;
    CdmVGCDRMSession  *p_vgc_drm = NULL;

    drm_status = VGC_DRM_GetObjectClientData(obj_handle,(void**)&p_vgc_drm);

    return drm_status;
}

SYSTEM_STATUS CdmVGCDRMSession::CreateDecryptionObject()
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
    SYSTEM_STATUS call_status;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmVGCDRMSession::CreateDecryptionObject");

    VGC_DRM_HANDLE objectHandle;

    if (!SYSTEM_STATUS_IS_OK(call_status = VGC_DRM_CONTENT_CreateObject(&objectHandle)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_CONTENT_CreateObject failed, status 0x%x", call_status));
        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        g_object_handle_2_session[objectHandle] = this;
        m_VGCDRMData.m_decryptionObjectHandleValid = true;
        m_VGCDRMData.m_decryptionObjectHandle = objectHandle;

        if (!SYSTEM_STATUS_IS_OK(call_status = VGC_DRM_SetObjectClientData(objectHandle, this)))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_SetObjectClientData failed, status 0x%x", call_status));
            status = AVCU_CDM_API_STATUS_ERROR;
        }
        if (!SYSTEM_STATUS_IS_OK(call_status = VGC_DRM_SetObjectClientNotify(objectHandle, vgc_drm_client_notify_callback)))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_SetObjectClientNotify failed, status 0x%x", call_status));
            status = AVCU_CDM_API_STATUS_ERROR;
        }
        else if (!SYSTEM_STATUS_IS_OK(call_status = VGC_DRM_CONTENT_AssignLicenseByIdentifier(objectHandle, m_VGCDRMData.m_licenseData, m_VGCDRMData.m_licenseLength)))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_CONTENT_AssignLicenseByIdentifier failed, status 0x%x", call_status));
            status = AVCU_CDM_API_STATUS_ERROR;
        }
        else if (!SYSTEM_STATUS_IS_OK(call_status = VGC_DRM_CONTENT_SetOperationNotify(objectHandle, vgc_drm_content_operation_notify_callback)))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_CONTENT_SetOperationNotify failed, status 0x%x", call_status));
            status = AVCU_CDM_API_STATUS_ERROR;
        }
        else if (!SYSTEM_STATUS_IS_OK(call_status = VGC_DRM_CONTENT_SetOperation(objectHandle, VGC_DRM_CONTENT_OPERATION_DECRYPT)))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_CONTENT_SetOperation failed, status 0x%x", call_status));
            status = AVCU_CDM_API_STATUS_ERROR;
        }


        else if (!SYSTEM_STATUS_IS_OK(call_status = VGC_DRM_CONTENT_Prepare(objectHandle)))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_CONTENT_Prepare failed, status 0x%x", call_status));
            status = AVCU_CDM_API_STATUS_ERROR;
        }
        else
        {
            AVCU_CDM_DIAG_LOG_INFO(("Waiting for Operation Notify callback"));
            Utils::Lock::ScopedLock lock(m_contentOperationMutex);
            m_contentOperationCondition.wait(lock);

            if (m_contentOperationStatus == VGC_DRM_CONTENT_OPERATION_STATUS_OK)
            {
                uint32_t reserved_status;

                if (!SYSTEM_STATUS_IS_OK(call_status = VGC_DRM_CONTENT_GetStatus(objectHandle, &m_VGCDRMData.m_decryptionObjectStatusFlags, &reserved_status)))
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_CONTENT_GetStatus failed, status 0x%x", call_status));
                    status = AVCU_CDM_API_STATUS_ERROR;
                }
                else if (!SYSTEM_STATUS_IS_OK(call_status = VGC_DRM_CONTENT_GetDrmParameters(objectHandle, &m_VGCDRMData.m_decryptionObjectDrvParams, &m_VGCDRMData.m_decryptionObjectOpParams)))
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_CONTENT_GetStatus failed, status 0x%x", call_status));
                    status = AVCU_CDM_API_STATUS_ERROR;
                }
                else
                {
                    AVCU_CDM_DIAG_LOG_INFO(("p_drv_params.inplace_supported:     %d", m_VGCDRMData.m_decryptionObjectDrvParams.inplace_supported));
                    AVCU_CDM_DIAG_LOG_INFO(("p_drv_params.data_size_min:         %d", m_VGCDRMData.m_decryptionObjectDrvParams.data_size_min));
                    AVCU_CDM_DIAG_LOG_INFO(("p_drv_params.data_size_max:         %d", m_VGCDRMData.m_decryptionObjectDrvParams.data_size_max));
                    AVCU_CDM_DIAG_LOG_INFO(("p_drv_params.data_size_granularity: %d", m_VGCDRMData.m_decryptionObjectDrvParams.data_size_granularity));
                    AVCU_CDM_DIAG_LOG_INFO(("p_drv_params.alignment:             %d", m_VGCDRMData.m_decryptionObjectDrvParams.alignment));

                    AVCU_CDM_DIAG_LOG_INFO(("p_op_params.num_op_required:   %d", m_VGCDRMData.m_decryptionObjectOpParams.num_op_required));
                    AVCU_CDM_DIAG_LOG_INFO(("p_op_params.required_params:   %d", m_VGCDRMData.m_decryptionObjectOpParams.required_params));
                    AVCU_CDM_DIAG_LOG_INFO(("p_op_params.license_info_type: %d", m_VGCDRMData.m_decryptionObjectOpParams.license_info_type));
                    AVCU_CDM_DIAG_LOG_INFO(("p_op_params.iv_length:         %d", m_VGCDRMData.m_decryptionObjectOpParams.iv_length));
                    AVCU_CDM_DIAG_LOG_INFO(("p_op_params.padding_enabled:   %d", m_VGCDRMData.m_decryptionObjectOpParams.padding_enabled));

                    AVCU_CDM_DIAG_LOG_MIL(("Created decryption Content Object successfully"));
                    m_next_iv = new uint8_t[m_VGCDRMData.m_decryptionObjectOpParams.iv_length];
                    if (m_next_iv == NULL)
                    {
                        AVCU_CDM_DIAG_LOG_ERROR(("Memory allocation (%u bytes) for next_iv failed", m_VGCDRMData.m_decryptionObjectOpParams.iv_length));
                        status = AVCU_CDM_API_STATUS_ERROR;
                    }
                }
            }
            else
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Prepare failed, status 0x%x", m_contentOperationStatus));
                status = AVCU_CDM_API_STATUS_ERROR;
            }
        }
    }
    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CdmVGCDRMSession::DestroyDecryptionObject()
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
    SYSTEM_STATUS call_status;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmVGCDRMSession::DestroyDecryptionObject");


    if (!SYSTEM_STATUS_IS_OK(call_status = VGC_DRM_CONTENT_Free(m_VGCDRMData.m_decryptionObjectHandle)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_CONTENT_Free failed, status 0x%x", call_status));
        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("Waiting for Operation Notify callback"));
        Utils::Lock::ScopedLock lock(m_contentOperationMutex);
        m_contentOperationCondition.wait(lock);

        if (!SYSTEM_STATUS_IS_OK(call_status = VGC_DRM_CONTENT_DestroyObject(m_VGCDRMData.m_decryptionObjectHandle)))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_CONTENT_DestroyObject failed, status 0x%x", call_status));
            status = AVCU_CDM_API_STATUS_ERROR;
        }
    }
    if (m_VGCDRMData.m_decryptionObjectHandleValid)
    {
        g_object_handle_2_session.erase(m_VGCDRMData.m_decryptionObjectHandle);
        m_VGCDRMData.m_decryptionObjectHandleValid = false;
        m_VGCDRMData.m_decryptionObjectHandle = 0;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_EXCEPTION_Type CdmVGCDRMSession::vgcDrmOpStatusToSysException(uint32_t op_status)
{
    SYSTEM_EXCEPTION_Type exception;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmVGCDRMSession::vgcDrmOpStatusToSysException");

    if ((op_status == VGC_DRM_CONTENT_OPERATION_STATUS_AUTH_ERROR) || (op_status == VGC_DRM_CONTENT_OPERATION_STATUS_AUTH_ERROR_NEW_INFO))
    {
        AVCU_CDM_DIAG_LOG_INFO(("VGC DRM op_status: %#x translated to LICENSE_SERVICE_UNAVAILABLE excaption", op_status));

        exception = SYSTEM_EXCEPTION_TYPE_LICENSE_SERVICE_UNAVAILABLE;
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("VGC DRM op_status: %#x translated to HARDWARE_FAILURE excaption", op_status));

        exception = SYSTEM_EXCEPTION_TYPE_HARDWARE_FAILURE;
    }

    return exception;
}

VGC_DRM_STATUS CdmVGCDRMSession::handleContentOperationNotification(uint32_t operation_id,
                                                                    uint32_t op_status,
                                                                    uint32_t cookie,
                                                                    uint32_t dest_length,
                                                                    uint8_t* next_iv)
{
    VGC_DRM_STATUS status = VGC_DRM_STATUS_OK;
    SYSTEM_EXCEPTION_Type exception;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmVGCDRMSession::handleContentOperationNotification");

    AVCU_CDM_DIAG_LOG_INFO(("handleContentOperationNotification(%u, %u, %u, %u, %p)",
                             operation_id,
                             op_status,
                             cookie,
                             dest_length,
                             next_iv));

    if ((VGC_DRM_CONTENT_OPERATION_STATUS_OK != op_status)
        && (VGC_DRM_CONTENT_OPERATION_STATUS_NEW_INFO != op_status)
        && (VGC_DRM_CONTENT_OPERATION_STATUS_NEW_LICENSE != op_status)
        && (VGC_DRM_CONTENT_OPERATION_STATUS_OK_NEW_INFO != op_status)
        && (VGC_DRM_CONTENT_OPERATION_STATUS_CANCELLED_PROCESS_CHUNK != op_status))
    {
        exception = vgcDrmOpStatusToSysException(op_status);

        relayErrorNotificationToCdmInstance(exception, SYSTEMOBJECT_HANDLE_INVALID);  
    }

    switch (operation_id)
    {
        case VGC_DRM_CONTENT_OPERATION_ID_PREPARE:
        {
            m_contentOperationStatus = op_status;

            Utils::Lock::ScopedLock lock(m_contentOperationMutex);
            m_contentOperationCondition.signal();
            break;
        }

        case VGC_DRM_CONTENT_OPERATION_ID_PROCESS_CHUNK:
        {
            // Log a warning if the cookie does not match what we expect,
            // but carry on anyway.
            if (cookie != m_contentOperationCookie)
            {
                AVCU_CDM_DIAG_LOG_WARN(("cookie mismatch: %u != %u", cookie, m_contentOperationCookie));
            }

            m_contentOperationStatus = op_status;

            // Copy the next_iv as we need this for the next decryption
            // operation.
            if (next_iv != NULL)
            {
                memcpy(m_next_iv, next_iv, m_VGCDRMData.m_decryptionObjectOpParams.iv_length);
            }

            Utils::Lock::ScopedLock lock(m_contentOperationMutex);
            m_processChunkPending = false;
            m_contentOperationCondition.signal();
            break;
        }

        case VGC_DRM_CONTENT_OPERATION_ID_FREE:
        {
            Utils::Lock::ScopedLock lock(m_contentOperationMutex);
            m_contentOperationCondition.signal();
            break;
        }

        default:
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Unexpected operation_id: %d", operation_id));
            status = VGC_DRM_STATUS_FAIL;
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CdmVGCDRMSession::EncodeSessionDescriptorList(uint8_t * buffer,
                                                            uint32_t buffer_length,
                                                            uint8_t * asset_id,
                                                            uint32_t asset_id_length,
                                                            uint8_t * token_id,
                                                            uint32_t token_id_length,
                                                            uint32_t * descriptor_list_length)
{
    SYSTEM_STATUS status;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmVGCDRMSession::EncodeSessionDescriptorList");

    if (buffer == NULL || asset_id == NULL || token_id == NULL || descriptor_list_length == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid parameter: buffer=%p, asset_id=%p, token_id=%p, descriptor_list_length=%p",
                                 buffer,
                                 asset_id,
                                 token_id,
                                 descriptor_list_length));

        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        // Validate buffer length
        uint32_t required_buffer_length = DESCRIPTOR_HEADER_SIZE + SESSION_OPERATION_DESCRIPTOR_SIZE +
                                          DESCRIPTOR_HEADER_SIZE + SESSION_CONTENT_TYPE_DESCRIPTOR_SIZE +
                                          DESCRIPTOR_HEADER_SIZE + asset_id_length +
                                          DESCRIPTOR_HEADER_SIZE + token_id_length +
                                          DESCRIPTOR_HEADER_SIZE + SESSION_SSID_DESCRIPTOR_SIZE;

        if (required_buffer_length > buffer_length)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("buffer_length %u insufficient (asset_id_length=%u, token_id_length=%u, required_buffer_length=%u)",
                                     buffer_length,
                                     asset_id_length,
                                     token_id_length,
                                     required_buffer_length));

            status = AVCU_CDM_API_STATUS_ERROR;
        }
        else
        {
            *descriptor_list_length = 0;

            /* operation descriptor */
            uint8_t *descriptor = &buffer[0];

            descriptor[0] = VG_SESSION_OPERATION_DESC_TAG;
            descriptor[1] = SESSION_OPERATION_DESCRIPTOR_SIZE;
            descriptor[2] = VG_SESSION_OPERATION_LIVE;
            descriptor[3] = VG_SESSION_CONTENT_SOURCE_LINEAR;
            descriptor[4] = VG_SESSION_DRM_PROTECTION;
            descriptor[5] = VG_SESSION_CONTENT_TARGET_VIEWING;
            descriptor[6] = VG_SESSION_NO_PROTECTION;

            *descriptor_list_length += DESCRIPTOR_HEADER_SIZE + SESSION_OPERATION_DESCRIPTOR_SIZE;

            /* flags */
            descriptor = &buffer[0] + *descriptor_list_length;

            descriptor[0] = VG_SESSION_CONTENT_TYPE_DESC_TAG;
            descriptor[1] = SESSION_CONTENT_TYPE_DESCRIPTOR_SIZE;
            descriptor[2] = VG_SESSION_CONTENT_OTT_FLAG | VG_SESSION_CONTENT_VOD_FLAG;

            *descriptor_list_length += DESCRIPTOR_HEADER_SIZE + SESSION_CONTENT_TYPE_DESCRIPTOR_SIZE;

            /* asset_id */
            descriptor = &buffer[0] + *descriptor_list_length;

            descriptor[0] = VG_SESSION_ASSET_DESC_TAG;
            descriptor[1] = asset_id_length + 1;
            (void)memcpy(&descriptor[2], asset_id, asset_id_length);
            descriptor[asset_id_length + 2] = '\0';

            *descriptor_list_length += DESCRIPTOR_HEADER_SIZE + asset_id_length + 1;

            /* token */
            descriptor = &buffer[0] + *descriptor_list_length;

            descriptor[0] = VG_SESSION_LICENSE_AUTH_TOKEN_DESC_TAG;
            descriptor[1] = token_id_length;
            (void)memcpy(&descriptor[2], token_id, token_id_length);

            *descriptor_list_length += DESCRIPTOR_HEADER_SIZE + token_id_length;

            /* session_id */
            descriptor = &buffer[0] + *descriptor_list_length;

            descriptor[0] = VG_SESSION_SSID_DESC_TAG;
            descriptor[1] = SESSION_SSID_DESCRIPTOR_SIZE;
            descriptor[2] = VG_SESSION_SSID_TYPE;
            descriptor[3] = VG_SESSION_TYPE_DEFAULT;

            *descriptor_list_length += DESCRIPTOR_HEADER_SIZE + SESSION_SSID_DESCRIPTOR_SIZE;

            status = AVCU_CDM_API_STATUS_OK;
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

/* memory for the initDataHandle and appDataHandle has to be free by the caller if this fails */

SYSTEM_STATUS CdmVGCDRMSession::RequestLicense(uint8_t       ui8LDL,
                                               const AVCU_CDM_API_SessionCallback cdmSessionCallback,
                                               AVCU_CDM_API_EventType *pEventType,
                                               ACVU_CDM_RAW_DATA *pLicenseRequest)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    VG_STATUS vg_status;
    uint8_t  token_id[SESSION_LICENSE_AUTH_TOKEN_DESCRIPTOR_SIZE];
    uint32_t token_id_size = sizeof(token_id);
    uint32_t session_handle = 0u;
    uint32_t client_id = 0u;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmVGCDRMSession::RequestLicense");

    if( (cdmSessionCallback == NULL) || (pLicenseRequest == NULL) || (pEventType == NULL))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid params"));

        if (pEventType != NULL)
        {
            *pEventType = AVCU_CDM_API_EventType_KeyError;
        }
    }
    else
    {
        *pEventType = AVCU_CDM_API_EventType_KeyError;

        if (m_VGCDRMData.m_initDataLength > SESSION_ASSET_DESCRIPTOR_SIZE)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("initDataLength %u > SESSION_ASSET_DESCRIPTOR_SIZE", m_VGCDRMData.m_initDataLength));
        }
        else if (!SYSTEM_STATUS_IS_OK(systemstring_2_cstring(m_VGCDRMData.m_appDataHandle, token_id, &token_id_size)))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Failed to parse token ID"));
        }
        else if (!SYSTEM_STATUS_IS_OK(vg_status = VGC_SESSION_RegisterClient(vgc_session_cb, &client_id)))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("VGC_SESSION_RegisterClient failed, status = %08x", vg_status));
        }
        else
        {
            VG_UBYTE desc_list[MAX_DESC_LIST_LENGTH];
            VG_ULONG desc_list_length = 0u;

            if (SYSTEM_STATUS_IS_OK(status = EncodeSessionDescriptorList(desc_list,
                                                                         MAX_DESC_LIST_LENGTH,
                                                                         m_VGCDRMData.m_initData,
                                                                         m_VGCDRMData.m_initDataLength,
                                                                         token_id,
                                                                         token_id_size,
                                                                         &desc_list_length)))
            {
                g_client_2_session[client_id] = this;
                m_VGCDRMData.m_clientIdValid = true;
                m_VGCDRMData.m_clientId = client_id;

                if (!SYSTEM_STATUS_IS_OK(vg_status = VGC_SESSION_Open(client_id, desc_list_length, desc_list, &session_handle)))
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("VGC_SESSION_Open failed, status = %08x", vg_status));
                    status = AVCU_CDM_API_STATUS_ERROR;
                }
                else
                {
                    m_VGCDRMData.m_sessionHandleValid = true;
                    m_VGCDRMData.m_sessionHandle = session_handle;

                    Utils::Lock::ScopedLock lock(m_VgcMutex);

                    m_VgcCondition.wait(lock);

                    if (m_VGCDRMData.m_licenseData == NULL)
                    {
                        AVCU_CDM_DIAG_LOG_ERROR(("Failed to retrieve valid license ID"));
                        status = AVCU_CDM_API_STATUS_ERROR;
                    }
                    else
                    {
                        *pEventType = AVCU_CDM_API_EventType_KeyMessage;

                        // License is not sent back to caller as we don't need to send it
                        // back over the IPC.
                        pLicenseRequest->pData = NULL;
                        pLicenseRequest->size = 0;

                        m_VGCDRMData.m_cdmSessionCallback = cdmSessionCallback;

                        AVCU_CDM_DIAG_LOG_MIL(("License requested successfully, creating decryption Content Object"));
                        status = CreateDecryptionObject();
                    }
                }
            }
            else
            {
                AVCU_CDM_DIAG_LOG_ERROR(("EncodeSessionDescriptorList failed, status=%x", status));
            }
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

void CdmVGCDRMSession::handleVgcLicenseIdUpdate(uint32_t vgc_status, uint8_t *license_id, uint16_t license_id_length)
{
    Utils::Lock::ScopedLock lock(m_VgcMutex);

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmVGCDRMSession::handleVgcLicenseIdUpdate");

    if (vgc_status == VG_SESSION_OPERATION_STATUS_OK)
    {
        if (NULL == (m_VGCDRMData.m_licenseData = (uint8_t *) AVCU_CDM_MEM_malloc(license_id_length)))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Failed to allocate %u bytes", license_id_length));
        }
        else
        {
            memcpy(m_VGCDRMData.m_licenseData, license_id, license_id_length);
            m_VGCDRMData.m_licenseLength = license_id_length;
        }
    }

    m_VgcCondition.signal();
}

void CdmVGCDRMSession::handleVgcErrorNotification(uint32_t vgc_status, uint8_t *blob, uint16_t blob_length)
{
    SYSTEMOBJECT_HANDLE object_handle = SYSTEMOBJECT_HANDLE_INVALID;
    SYSTEM_STATUS status;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmVGCDRMSession::handleVgcErrorNotification");

    if (SYSTEMOBJECT_STATUS_OK != (status = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_DRMVI , &object_handle)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMOBJECT_Create() failed, status = %#x", status));
    }
    else
    {
        if (SYSTEMOBJECT_STATUS_OK != (status = SYSTEMOBJECT_SetByteArray(object_handle, SYSTEMOBJECT_DRMVI_PROPID_BA_DATA, blob, blob_length)))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMOBJECT_SetByteArray() failed, status = %#x, blob = %p, blob_length = %u", status, blob, blob_length));
        }
        else
        {
            relayErrorNotificationToCdmInstance(SYSTEM_EXCEPTION_TYPE_LICENSE_SERVICE_UNAVAILABLE, object_handle);
        }
        (void)SYSTEMOBJECT_Delete(object_handle);
    }
}


void CdmVGCDRMSession::relayErrorNotificationToCdmInstance(SYSTEM_EXCEPTION_Type exception, SYSTEMOBJECT_HANDLE object_handle)
{
    CdmInstance *cdmInstance;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmVGCDRMSession::relayErrorNotificationToCdmInstance");

    if (NULL == (cdmInstance = GetCdmInstance(m_cdmInstanceHandle)))
    {

        AVCU_CDM_DIAG_LOG_ERROR(("Failed to find CDM instance by the handle, m_cdmInstanceHandle = %u", m_cdmInstanceHandle));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("Sending error notification to the client, m_cdmInstanceHandle = %u, exception = %#x, object_handle = %#x",
                                m_cdmInstanceHandle,
                                exception,
                                object_handle));

        cdmInstance->HandleErrorNotification(exception, object_handle);
    }
}

/* memory for the license data handle has to be free by the handle if this fails */

SYSTEM_STATUS CdmVGCDRMSession::UpdateDecrypter(const uint8_t                *licenseData,
                                                uint32_t                     licenseLength,
                                                AVCU_CDM_API_SessionCallback cdmSessionCallback,
                                                AVCU_CDM_API_EventType       *pEventType,
                                                ACVU_CDM_RAW_DATA            *pSessionID,
                                                uint32_t                     *cdmStatus)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmVGCDRMSession::UpdateDecrypter");

    if( (licenseData == NULL) || (cdmSessionCallback == NULL) || (licenseLength == 0U) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid params"));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO((" licenseData '%s' licenseLength %u", licenseData, licenseLength));

        if(m_VGCDRMData.m_licenseData != NULL)
        {
            /* clear previous license */
            AVCU_CDM_DIAG_LOG_WARN(("Already allocated license data: 0x%x", m_VGCDRMData.m_licenseData));
            AVCU_CDM_MEM_free(m_VGCDRMData.m_licenseData);
            m_VGCDRMData.m_licenseData = NULL;
        }

        m_VGCDRMData.m_licenseData = (uint8_t*)AVCU_CDM_MEM_malloc(licenseLength);
        if( m_VGCDRMData.m_licenseData == NULL )
        {
            AVCU_CDM_DIAG_LOG_ERROR(("License data allcation failed"));
        }
        else
        {
            memset(m_VGCDRMData.m_licenseData, 0U, licenseLength);
            status = AVCU_CDM_API_STATUS_OK;
        }
    }

    if(status == AVCU_CDM_API_STATUS_OK)
    {
        memcpy(m_VGCDRMData.m_licenseData, licenseData, licenseLength);
        m_VGCDRMData.m_licenseLength = licenseLength;
        m_VGCDRMData.m_cdmSessionCallback = cdmSessionCallback;

        AVCU_CDM_DIAG_LOG_INFO(("Update decrypter is successful, new license length=0x%x",m_VGCDRMData.m_licenseLength));

        *pEventType = AVCU_CDM_API_EventType_KeyReady;
    }
    else
    {
        *pEventType = AVCU_CDM_API_EventType_KeyError;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

/* Set parameters required for processing the chunk */
SYSTEM_STATUS CdmVGCDRMSession::UpdateDecrypterDeviceInstance(uint32_t     deviceInstance)
{
    SYSTEM_STATUS                    status = AVCU_CDM_API_STATUS_ERROR;
    VGC_DRM_CONTENT_CHUNKS_PARAMS    params;
    VGC_DRM_STATUS                   drm_status = VGC_DRM_STATUS_OK;
    
    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmVGCDRMSession::UpdateDecrypterDeviceInstance");
   
    memset(&params, 0u, sizeof(VGC_DRM_CONTENT_CHUNKS_PARAMS));

    params.valid_mask = (VGC_DRM_CONTENT_VALID_CHUNK_PARAMS_SRC_DI
                         | VGC_DRM_CONTENT_VALID_CHUNK_PARAMS_DEST_DI);

    params.src_device_instance = deviceInstance;
    params.dest_device_instance = deviceInstance;
     
    /* Set the chunks properties */
    if(!SYSTEM_STATUS_IS_OK(drm_status = VGC_DRM_CONTENT_SetChunksProperties(m_VGCDRMData.m_decryptionObjectHandle,
                                                                             &params)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_CONTENT_SetChunksProperties() failed, status 0x%x", drm_status));
    }
    else
    {
        status = AVCU_CDM_API_STATUS_OK;
    }
    
    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
   
    return (status);
}

/* Set parameters required for processing the chunk */
SYSTEM_STATUS CdmVGCDRMSession::Decrypt(int sectionInfoFlag,
                                        uint8_t * buffer,
                                        uint32_t bufferLen,
                                        const uint8_t * keyId,
                                        uint32_t keyIdLen,
                                        uint8_t * iv)
{

    SYSTEM_STATUS                    status = AVCU_CDM_API_STATUS_ERROR;
    VGC_DRM_STATUS                   drm_status = VGC_DRM_STATUS_OK;
    VGC_DRM_CONTENT_CHUNKS_PARAMS    params;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmVGCDRMSession::Decrypt");

    if (buffer == NULL || bufferLen == 0 || keyId == NULL || keyIdLen == 0 || iv == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid params (%p, %u, %p, %u, %p)", buffer, bufferLen, keyId, keyIdLen, iv));
    }
    else
    {
        memset(&params, 0u, sizeof(VGC_DRM_CONTENT_CHUNKS_PARAMS));
        params.valid_mask |= VGC_DRM_CONTENT_VALID_CHUNK_PARAMS_FLAGS;

        if (sectionInfoFlag & ABR_MIDDLE_ENCRYPTED_SECTION)
        {
            params.chunk_flags = VGC_DRM_CONTENT_CHUNK_FLAG_NONE;
        }
        if (sectionInfoFlag & ABR_FIRST_ENCRYPTED_SECTION)
        {
            params.chunk_flags |= VGC_DRM_CONTENT_CHUNK_FLAG_FIRST;
        }
        if (sectionInfoFlag & ABR_LAST_ENCRYPTED_SECTION)
        {
            params.chunk_flags |= VGC_DRM_CONTENT_CHUNK_FLAG_LAST;
        }

        if (!SYSTEM_STATUS_IS_OK(drm_status = VGC_DRM_CONTENT_SetChunksProperties(m_VGCDRMData.m_decryptionObjectHandle,
                                                                                  &params)))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_CONTENT_SetChunksProperties() failed, status 0x%x", drm_status));
            status = AVCU_CDM_API_STATUS_ERROR;
        }
        else if (!SYSTEM_STATUS_IS_OK(drm_status = VGC_DRM_CONTENT_SetLicenseInfoByType(m_VGCDRMData.m_decryptionObjectHandle,
                                                                                        VGC_DRM_CONTENT_LIC_INFO_TYPE_PSSH_KEYID,
                                                                                        &keyId,
                                                                                        &keyIdLen,
                                                                                        1)))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_CONTENT_SetLicenseByType() failed, status 0x%x", drm_status));
            status = AVCU_CDM_API_STATUS_ERROR;
        }
        else
        {
            m_processChunkPending = true;
            if (!SYSTEM_STATUS_IS_OK(drm_status = VGC_DRM_CONTENT_ProcessChunk(m_VGCDRMData.m_decryptionObjectHandle,
                                                                               buffer,
                                                                               NULL,
                                                                               buffer,
                                                                               bufferLen,
                                                                               m_contentOperationCookie,
                                                                               iv)))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_CONTENT_ProcessChunk() failed, status 0x%x", drm_status));
                status = AVCU_CDM_API_STATUS_ERROR;
            }
            else
            {
                AVCU_CDM_DIAG_LOG_INFO(("Waiting for Operation Notify callback (cookie=%u)", m_contentOperationCookie));

                Utils::Lock::ScopedLock lock(m_contentOperationMutex);
                while (m_processChunkPending)
                {
                    m_contentOperationCondition.wait(lock);
                }

                m_contentOperationCookie++;

                if (m_contentOperationStatus == VGC_DRM_CONTENT_OPERATION_STATUS_OK)
                {
                    memcpy(iv, m_next_iv, m_VGCDRMData.m_decryptionObjectOpParams.iv_length);

                    status = AVCU_CDM_API_STATUS_OK;
                }
            }
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
   
    return (status);
}

SYSTEM_STATUS CdmPlayReadySession::ReCreateSession()
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmPlayReadySession::ReCreateSession");

    /* nothing to be done for now */

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

SYSTEM_STATUS CdmVGCDRMSession::CloseDecrypter()
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmVGCDRMSession::CloseDecrypter");

    if (m_VGCDRMData.m_decryptionObjectHandleValid)
    {
        if (!SYSTEM_STATUS_IS_OK(DestroyDecryptionObject()))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("DestroyDecryptionObject"));

            status = AVCU_CDM_API_STATUS_ERROR;
        }
    }

    if (m_VGCDRMData.m_sessionHandleValid)
    {
        if (!SYSTEM_STATUS_IS_OK(VGC_SESSION_Close(m_VGCDRMData.m_sessionHandle)))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("VGC_SESSION_Close failed"));

            status = AVCU_CDM_API_STATUS_ERROR;
        }
    }

    if (m_VGCDRMData.m_clientIdValid)
    {
        if (!SYSTEM_STATUS_IS_OK(VGC_SESSION_UnregisterClient(m_VGCDRMData.m_clientId)))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("VGC_SESSION_UnregisterClient failed"));

            status = AVCU_CDM_API_STATUS_ERROR;
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

SYSTEM_STATUS CdmVGCDRMSession::RemoveDecrypter()
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_OK;
    SYSTEM_STATUS   systemstring_status = SYSTEMSTRING_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmVGCDRMSession::RemoveDecrypter");

    if (m_VGCDRMData.m_clientIdValid)
    {
        g_client_2_session.erase(m_VGCDRMData.m_clientId);
    }

    /* destroy all the system handles here */
    if(m_VGCDRMData.m_initData != NULL)
    {
        AVCU_CDM_MEM_free((void*)m_VGCDRMData.m_initData);
        m_VGCDRMData.m_initData = NULL;
        m_VGCDRMData.m_initDataLength = 0U;
    }

    if(m_VGCDRMData.m_appDataHandle != SYSTEMSTRING_NULL_HANDLE)
    {
        systemstring_status |= SYSTEMSTRING_Destroy(m_VGCDRMData.m_appDataHandle);
        m_VGCDRMData.m_appDataHandle = SYSTEMSTRING_NULL_HANDLE;
    }

    if(m_VGCDRMData.m_licenseData != NULL)
    {
        (void)AVCU_CDM_MEM_free(m_VGCDRMData.m_licenseData);
        m_VGCDRMData.m_licenseData = NULL;
    }

    m_VGCDRMData.m_cdmSessionCallback = NULL;

    if(SYSTEMSTRING_STATUS_OK != systemstring_status)
    {
        status = AVCU_CDM_API_STATUS_ERROR;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

bool CdmVGCDRMSession::SessionExists(const uint8_t *initData,
                                     uint32_t initDataLength)
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmVGCDRMSession::SessionExists");
    bool ret = false;

    if(initData == NULL || initDataLength == 0)
    {
        /* do nothing */
    }
    else if((m_VGCDRMData.m_initDataLength == initDataLength) && (memcmp(m_VGCDRMData.m_initData, initData, initDataLength) == 0))
    {
        AVCU_CDM_DIAG_LOG_INFO(("initData: %p", initData));
        ret = true;
    }
    else
    {
        /* do nothing */
    }

    return ret;
}

void CdmVGCDRMSession::handleEvent(CdmDecrypterSessionEvent event, const uint8_t *pEventData, uint32_t eventDataLen)
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmVGCDRMSession::handleEvent");

    if (m_currentStateId == CdmDecrypterStateId_Last)
    {
        /* error case */
        AVCU_CDM_DIAG_LOG_ERROR(("event=0x%x, pEventData=%p, eventDataLen=%u, m_currentStateId=CdmDecrypterStateId_Last",
                                 event, pEventData, eventDataLen));
        AVCU_CDM_StateMachine_SendStatusToClient(pEventData, eventDataLen, AVCU_CDM_API_STATUS_ERROR);
    }
    else if (m_StateList[m_currentStateId]->m_cdmDecrypterSession == NULL)
    {
        /* error case */
        AVCU_CDM_DIAG_LOG_ERROR(("event=0x%x, pEventData=%p, eventDataLen=%u, m_currentStateId=%d, m_cdmDecrypterSession=%p",
                                 event, pEventData, eventDataLen, m_currentStateId, m_StateList[m_currentStateId]->m_cdmDecrypterSession));
        AVCU_CDM_StateMachine_SendStatusToClient(pEventData, eventDataLen, AVCU_CDM_API_STATUS_ERROR);
    }
    else
    {
        /* normal case */
        m_StateList[m_currentStateId]->handleStateEvent((CdmDecrypterSessionEvent)event, pEventData, eventDataLen);
    }
}

SYSTEM_STATUS CdmVGCDRMSession::GetDecryptionParams(AVCU_CDM_API_SESSION_DECRYPTION_PARAMS * decryptionParams)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmVGCDRMSession::GetDecryptionParams");

    if (decryptionParams == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("decryptionParams == NULL"));
    }
    else
    {
        decryptionParams->inPlaceSupported = m_VGCDRMData.m_decryptionObjectDrvParams.inplace_supported;
        decryptionParams->blockSizeMin = m_VGCDRMData.m_decryptionObjectDrvParams.data_size_min;
        decryptionParams->blockSizeMax = m_VGCDRMData.m_decryptionObjectDrvParams.data_size_max;
        decryptionParams->blockSizeStep = m_VGCDRMData.m_decryptionObjectDrvParams.data_size_granularity;
        decryptionParams->blockAddressAlignment = m_VGCDRMData.m_decryptionObjectDrvParams.alignment;
        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}


CdmVGCDRMSession::~CdmVGCDRMSession()
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmVGCDRMSession::~CdmVGCDRMSession");

    if(m_StateList[CdmDecrypterStateId_Start] != NULL)
    {
        m_StateList[CdmDecrypterStateId_Start]->~CdmDecrypterState();
        (void)AVCU_CDM_MEM_free((void*)m_StateList[CdmDecrypterStateId_Start]);
    }

    if(m_StateList[CdmDecrypterStateId_Ready] != NULL)
    {
        m_StateList[CdmDecrypterStateId_Ready]->~CdmDecrypterState();
        (void)AVCU_CDM_MEM_free((void*)m_StateList[CdmDecrypterStateId_Ready]);
    }

    if(m_StateList[CdmDecrypterStateId_Pending] != NULL)
    {
        m_StateList[CdmDecrypterStateId_Pending]->~CdmDecrypterState();
        (void)AVCU_CDM_MEM_free((void*)m_StateList[CdmDecrypterStateId_Pending]);
    }

    if(m_StateList[CdmDecrypterStateId_Error] != NULL)
    {
        m_StateList[CdmDecrypterStateId_Error]->~CdmDecrypterState();
        (void)AVCU_CDM_MEM_free((void*)m_StateList[CdmDecrypterStateId_Error]);
    }

    if(m_StateList[CdmDecrypterStateId_Close] != NULL)
    {
        m_StateList[CdmDecrypterStateId_Close]->~CdmDecrypterState();
        (void)AVCU_CDM_MEM_free((void*)m_StateList[CdmDecrypterStateId_Close]);
    }

    SYSTEM_STATUS call_status;
    if (!SYSTEM_STATUS_IS_OK(call_status = VGC_SESSION_Term()))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("VGC_SESSION_Term failed, status %x", call_status));
    }
    if (!SYSTEM_STATUS_IS_OK(call_status = VGC_DRM_CONTENT_Term()))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_CONTENT_Term failed, status %x", call_status));
    }
    if (!SYSTEM_STATUS_IS_OK(call_status = VGC_DRM_Term()))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_Term failed, status %x", call_status));
    }

    if (m_next_iv != NULL)
    {
        delete [] m_next_iv;
    }
    AVCU_CDM_DIAG_LOG_FN_EXIT(0);
}

