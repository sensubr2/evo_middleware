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

/* Enable below to print memory used messages on most IPC messages */
/*#define AVCU_CDM_PERFORM_MEMPOOL_CHK */
/* project include files */
extern "C" {
#include <string.h>


#include "diag_log.h"
#include "memman_api.h"
#include "systemconfig.h"
#include "systemstring.h"
#include "systemtime.h"

#include "avcu_cdm_api.h"
#include "avcu_cdm_common.h"
#include "avcu_cdm_mem.h"
#include "avcu_cdm_server.h"
#include "avcu_cdm_json.h"
#include "avcu_cdm_keytable.h"
#include "vgc_drm_hardening.h"
#include "abrdiagnostics.h"
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <sys/timeb.h>
#include <sys/time.h>


/** AVCU CDM Server segment ID for DIAG */
extern  uint32_t                gAvcuCdmSegmentId;
#define AVCU_CDM_DIAG_SEG_ID    gAvcuCdmSegmentId
#define AES_128_DECRYPT_KEY_SIZE    16
#define AES_128_IV_SIZE             16
extern MEMMAN_API_MemoryPoolHandle *avcu_cdm_server_memory_pool;
extern AVCU_ABR_DIAGNOSTICS g_avcu_diagnostics;

static uint32_t f_totalAvgKeyFetchTimeCount = 0, f_totalAvgDecryptTimeCount = 0;
AVCU_CDM_DIAGNOSTICS g_clearKeyDiagnostics = {0};
}

//enable if want to dump decrypted TS
//#define DUMP_DECRYPTED_DATA

#include <new>
#include "avcu_cdm_clearkey.hpp"
#include "avcu_cdm_decrypter.hpp"
#include "avcu_cdm_statemachine.hpp"

using namespace CDMCPP;
struct timeval f_decrypt_start_timestamp = (struct timeval){0}, f_decrypt_end_timestamp = (struct timeval){0};

CdmClearKeySession::CdmClearKeySession()
{
    uint32_t index = 0U;

    m_clearKeyData.m_initData = NULL;
    m_clearKeyData.m_decryptKey = NULL;
    m_clearKeyData.m_initDataLength = 0U;
    m_clearKeyData.m_appDataHandle = SYSTEMSTRING_NULL_HANDLE;
    m_currentStateId = CdmDecrypterStateId_Last;
    m_clearKeyData.m_cdmSessionCallback = NULL;
    m_clearKeyData.m_ctx = NULL;

    for(index = CdmDecrypterStateId_Start; index < CdmDecrypterStateId_Last; index++)
    {
        m_StateList[index] = NULL;
    }

    return;
};

/* memory for the mediaKeySystemHandle, initDataHandle and appDataHandle has to be free by the caller AVCU_CDM_SVR_HandleMsg() if this fails */

SYSTEM_STATUS CdmClearKeySession::CreateSession(
                                                AVCU_CDM_API_INSTANCE_HANDLE    cdmInstanceHandle,
                                                const uint8_t                   *initData,
                                                uint32_t                        initDataLength,
                                                const SYSTEMSTRING_Handle       appDataHandle)
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_ERROR;
    uint32_t        index = 0U;
    CdmInstance     *pCdmInstance = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmClearKeySession::CreateSession");

    if( (initData == NULL) || (cdmInstanceHandle == 0U) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("initData(%p) invalid, or invalid cdmInstanceHandle: 0x%x", initData, cdmInstanceHandle));
    }
    /* Retrieve the CdmInstance from the cdmInstanceHandle */
    else if(NULL == (pCdmInstance = GetCdmInstance(cdmInstanceHandle)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("CdmInstance not found for handle (0x%x)", cdmInstanceHandle));
    }
    else
    {
        void* temp_p = NULL;
        status = AVCU_CDM_API_STATUS_OK;

        /* Remove kids from key mapping table only if kid entries have been added on GenerateKey */
        m_KidsAddedToKeyMappingTbl = false;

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

            /* Store CDM instance handle, that allows access to keytable */
            m_pCdmInstance = pCdmInstance;

            /* store string handles */
            m_clearKeyData.m_initData = (uint8_t *)AVCU_CDM_MEM_malloc(initDataLength);
            memcpy(m_clearKeyData.m_initData, initData, initDataLength);
            m_clearKeyData.m_initDataLength = initDataLength;

            AVCU_LockDiagnosticsMutex();
            g_avcu_diagnostics.drm_type = AVCU_API_DRM_TYPE_CLEARKEY;
            AVCU_UnlockDiagnosticsMutex();
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

SYSTEM_STATUS CdmClearKeySession::DownloadKey(const AVCU_CDM_API_SessionCallback cdmSessionCallback,AVCU_CDM_API_EventType * pEventType,const uint8_t * keyUri)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS  sysstatus = SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE;
    SYSTEMTIME_TIMEDATE systemtime = 0;
    uint32_t milliseconds = 0;

    if((cdmSessionCallback != NULL) && (pEventType != NULL) && (keyUri != NULL))
    {
        *pEventType = AVCU_CDM_API_EventType_DownloadKey;
        status = AVCU_CDM_API_STATUS_OK;
        sysstatus = SYSTEMTIME_GetTimeMillis(&systemtime,&milliseconds);
        if(SYSTEMTIME_STATUS_OK == sysstatus)
        {
            AVCU_LockDiagnosticsMutex();
            g_clearKeyDiagnostics.license_request_timestamp = ((systemtime*1000) + milliseconds);
            AVCU_UnlockDiagnosticsMutex();
        }
    }

    return status;
}

/* memory for the initDataHandle and appDataHandle has to be free by the caller if this fails */

SYSTEM_STATUS CdmClearKeySession::RequestLicense(
                                                uint8_t ui8LDL,
                                                const AVCU_CDM_API_SessionCallback  cdmSessionCallback,
                                                AVCU_CDM_API_EventType              *pEventType,
                                                ACVU_CDM_RAW_DATA                   *pLicenseRequest)
{
    SYSTEM_STATUS  status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_LICENSE_REQUEST licenseRequest = {};
    ACVU_CDM_RAW_DATA initData = {};
    SYSTEMUTIL_DLIST_List_t KeyTableList = m_pCdmInstance->getKeyTable();

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmClearKeySession::RequestLicense");

    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    if( (cdmSessionCallback == NULL) || (pLicenseRequest == NULL) || (pEventType == NULL) )
    {
        AVCU_CDM_DIAG_LOG_ERROR((" Invalid params "));
    }
    else
    {
        initData.size = m_clearKeyData.m_initDataLength;
        initData.pData = (uint8_t *) m_clearKeyData.m_initData;

        if (AVCU_CDM_API_STATUS_OK != AVCU_CDM_ParseInitData(&initData, &licenseRequest))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_ParseInitData Failed"));
        }
        else if (AVCU_CDM_API_STATUS_OK != AVCU_CDM_JSON_CreateLicenseRequest(KeyTableList, &licenseRequest, pLicenseRequest))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_JSON_CreateLicenseRequest Failed"));
        }
        else
        {
            if(pLicenseRequest->size == 0U)
            {
                    *pEventType = AVCU_CDM_API_EventType_KeyReady;
                    AVCU_CDM_DIAG_LOG_INFO((" No license request created as the event type is key ready, this means keys already exist in the key table "));
            }
            else
            {
                    AVCU_CDM_DIAG_LOG_INFO((" Actual Request Created '%s' len %u ", pLicenseRequest->pData, pLicenseRequest->size));
                    *pEventType = AVCU_CDM_API_EventType_KeyMessage;
            }

#ifdef AVCU_CDM_DBG_KEY_TABLE
            /* Print the key table */
            AVCU_CDM_KeyTable_PrintKeyTable(KeyTableList);
#endif

            m_clearKeyData.m_cdmSessionCallback = cdmSessionCallback;

            /* To allow removing kids from key mapping table when decrypter is removed */
            m_KidsAddedToKeyMappingTbl = true;

            status = AVCU_CDM_API_STATUS_OK;
        }
    }

    /* Set to known values on error */
    if(status != AVCU_CDM_API_STATUS_OK && pEventType != NULL)
    {
        *pEventType = AVCU_CDM_API_EventType_KeyError;
    }

    /* Free the memory allocated for parsing init data once we successfully created the license request object */
    if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_JSON_DestroyLicenseRequest(&licenseRequest))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_JSON_FreeLicenseRequestObject Failed"));
    }
    else
    {
        /* */
    }

    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);
    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

/*For Clearkey implementation without VGC we don't have KeyIDs and Keytable handling. Hence having a separate implementation*/
#ifndef CLEARKEY_WITH_VGC
SYSTEM_STATUS CdmClearKeySession::UpdateDecrypter(
                                                const uint8_t*                  licenseData,
                                                uint32_t                        licenseLength,
                                                AVCU_CDM_API_SessionCallback    cdmSessionCallback,
                                                AVCU_CDM_API_EventType          *pEventType,
                                                ACVU_CDM_RAW_DATA               *pSessionID,
                                                uint32_t                        *cdmStatus)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS  sysstatus = SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE;
    SYSTEMTIME_TIMEDATE systemtime = 0;
    uint32_t milliseconds = 0;
    uint32_t keyfetchtime = 0;
    char* token = NULL;
    int error_reason =0;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmClearKeySession::UpdateDecrypter");
    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);
    AVCU_CDM_DIAG_LOG_PARAMS(("UpdateDecrypter(): lic: %d, %p", licenseLength, licenseData));

     if((cdmSessionCallback == NULL) || (pEventType ==  NULL) || (licenseData == NULL) || (licenseLength == 0))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid params"));
    }
    else if(strncmp((char *)licenseData, ERROR_STRING_PREFIX,ERROR_STRING_PREFIX_LIMIT) == 0)
    {
        AVCU_LockDiagnosticsMutex();
        g_clearKeyDiagnostics.license_fetch_num_failures ++;
        token = strchr((char*)licenseData, ':');
        if(token != NULL)
        {
            error_reason = atoi(token+1);
            g_clearKeyDiagnostics.license_fetch_last_error = error_reason;
        }
        AVCU_UnlockDiagnosticsMutex();

        if(error_reason == LICENSE_REQUEST_CANCELLED_CODE)
        {
            *pEventType = AVCU_CDM_API_EventType_LicenseRequestCancelled;
            SetCurrentState(CdmDecrypterStateId_Error);
            AVCU_CDM_DIAG_LOG_INFO(("LICENSE req cancelled "));
            status = AVCU_CDM_API_STATUS_OK;
        }
        else
        {
            /* License acquisition error needs to be communicated back to client */
            *pEventType = AVCU_CDM_API_EventType_LicenseFetchError;
            AVCU_CDM_DIAG_LOG_ERROR(("Key Download failed with error %s",licenseData));
        }

        return status;
    }
    else
    {
        if(m_clearKeyData.m_decryptKey != NULL)
        {
            AVCU_CDM_MEM_free(m_clearKeyData.m_decryptKey);
        }
        m_clearKeyData.m_decryptKey = (uint8_t *)AVCU_CDM_MEM_malloc(licenseLength);
        if(m_clearKeyData.m_decryptKey != NULL)
        {
            memcpy(m_clearKeyData.m_decryptKey, licenseData, licenseLength);
            m_clearKeyData.m_decryptKeyLength = licenseLength;
            AVCU_CDM_DIAG_LOG_INFO(("Key Download Successful Length: %d", m_clearKeyData.m_decryptKeyLength));
            *pEventType = AVCU_CDM_API_EventType_KeyReady;
            status = AVCU_CDM_API_STATUS_OK;
        }
    }

    sysstatus = SYSTEMTIME_GetTimeMillis(&systemtime,&milliseconds);
    AVCU_LockDiagnosticsMutex();
    if(SYSTEMTIME_STATUS_OK == sysstatus)
    {
        g_clearKeyDiagnostics.license_response_timestamp = ((systemtime*1000) + milliseconds);
    }

    keyfetchtime = (g_clearKeyDiagnostics.license_response_timestamp - g_clearKeyDiagnostics.license_request_timestamp);

    /* NOTE: keyFetchTimeAvg = ((PrevKeyFetchTimeAvg * NumOfValuesUsedForAverage)+currentKeyFetchTime)/(NumOfValuesUsedForAverage+1)
       For the 1st playback "PrevKeyFetchTimeAvg and NumOfValuesUsedForAverage will be 0"
     */
    g_clearKeyDiagnostics.license_fetch_time_avg = \
        ((g_clearKeyDiagnostics.license_fetch_time_avg * f_totalAvgKeyFetchTimeCount)+keyfetchtime)/(f_totalAvgKeyFetchTimeCount+1);
    f_totalAvgKeyFetchTimeCount ++;
    AVCU_UnlockDiagnosticsMutex();

    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);
    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

#else
/* memory for the license data handle has to be free by the handle if this fails */

SYSTEM_STATUS CdmClearKeySession::UpdateDecrypter(
                                                const uint8_t*                  licenseData,
                                                uint32_t                        licenseLength,
                                                AVCU_CDM_API_SessionCallback    cdmSessionCallback,
                                                AVCU_CDM_API_EventType          *pEventType,
                                                ACVU_CDM_RAW_DATA              *pSessionID,
                                                uint32_t                                     *cdmStatus)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS call_status = AVCU_CDM_API_STATUS_ERROR;
    ACVU_CDM_RAW_DATA licenseResponseRaw = {};
    AVCU_CDM_LICENSE_RESPONSE licenseResponse;
    uint32_t index;
    ACVU_CDM_RAW_DATA kid = {};
    ACVU_CDM_RAW_DATA key = {};

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmClearKeySession::UpdateDecrypter");
    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_PARAMS(("UpdateDecrypter(): lic: %d, %p", licenseLength, licenseData));

    licenseResponseRaw.size = licenseLength;

    if( (licenseData == NULL) ||
        (cdmSessionCallback == NULL) || (licenseLength == 0U) ||
        (pEventType ==  NULL) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid params"));
    }
    else if((licenseResponseRaw.pData = (uint8_t *) AVCU_CDM_MEM_malloc(licenseResponseRaw.size)) == NULL)
    {
         AVCU_CDM_DIAG_LOG_ERROR(("Allocation failed for licenseResponseRaw"));
    }
    else if(memcpy((void*)licenseResponseRaw.pData, (const void*)licenseData, licenseLength) != licenseResponseRaw.pData)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("memcpy failed"));
    }
    /* Parse the License response which is in JSON format to get the KIDs and KEYs */
    else if(AVCU_CDM_API_STATUS_OK != (call_status = AVCU_CDM_JSON_ParseLicenseResponse(&licenseResponseRaw, &licenseResponse)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_JSON_ParseLicenseResponse failed call_status (0x%x)", call_status));
    }
    else
    {
        uint8_t *pPaddedKeyId = NULL;
        uint8_t *pPaddedKey = NULL;
        uint32_t origLen = 0U;
        uint32_t paddedLen = 0U;
        SYSTEMUTIL_DLIST_List_t KeyTableList = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

        KeyTableList = m_pCdmInstance->getKeyTable();

        /* KID already present in the key mapping table, but KEY may not be present.
         * Now, set the KEY as APP has sent it to us.
         */
        for(index = 0; index < licenseResponse.numKids; index++)
        {
            status = AVCU_CDM_API_STATUS_ERROR;

            if(!SYSTEM_STATUS_IS_OK(AVCU_CDM_GetAlignedSizeForBase64((uint8_t *)licenseResponse.kids[index], &origLen, &paddedLen)))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_GetAlignedSizeForBase64 failed"));
            }
            else if(!SYSTEM_STATUS_IS_OK(AVCU_CDM_AllocPadding((uint8_t *)licenseResponse.kids[index], origLen, (paddedLen - origLen), &pPaddedKeyId)))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_AllocPadding failed for KID"));
            }
            else if(!SYSTEM_STATUS_IS_OK(AVCU_CDM_GetAlignedSizeForBase64((uint8_t *)licenseResponse.keys[index], &origLen, &paddedLen)))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_GetAlignedSizeForBase64 failed"));
            }
            else if(!SYSTEM_STATUS_IS_OK(AVCU_CDM_AllocPadding((uint8_t *)licenseResponse.keys[index], origLen, (paddedLen - origLen), &pPaddedKey)))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_AllocPadding failed for Key"));
            }
            else if(!SYSTEM_STATUS_IS_OK(AVCU_CDM_GetByteArrayFromBase64((const char *)pPaddedKeyId, &kid)))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_GetByteArrayFromBase64 failed KID = '%s'", licenseResponse.kids[index]));
                break;
            }
            else if(!SYSTEM_STATUS_IS_OK(AVCU_CDM_GetByteArrayFromBase64((const char *)pPaddedKey, &key)))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_GetByteArrayFromBase64 failed KEY = '%s'", licenseResponse.keys[index]));
                break;
            }
            else if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_KeyTable_UpdateKey(KeyTableList, &kid, &key) )
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_KeyTable_UpdateKey failed KID = '%s', index: %d", licenseResponse.kids[index], index));
                break;
            }
            else
            {
                AVCU_CDM_DIAG_LOG_INFO(("index = %d, KID = '%s' has been added into CDM Key mapping table", index, licenseResponse.kids[index]));
                status = AVCU_CDM_API_STATUS_OK;
            }

            /* Cleanup memory */
            if(pPaddedKeyId)
            {
                AVCU_CDM_FreePadding(pPaddedKeyId);
            }

            if(pPaddedKey)
            {
                AVCU_CDM_FreePadding(pPaddedKey);
            }

            /* Free Kid and Key temporary byte arrays */
            AVCU_CDM_FreeByteArray(kid.pData);
            AVCU_CDM_FreeByteArray(key.pData);

            memset(&kid, 0U, sizeof(ACVU_CDM_RAW_DATA));
            memset(&key, 0U, sizeof(ACVU_CDM_RAW_DATA));
        }

        /* Free up the temporary memory allocated for licenseResponse */
        AVCU_CDM_JSON_DestroyLicenseResponse(&licenseResponse);

#ifdef AVCU_CDM_DBG_KEY_TABLE
        /* Print the key table */
        AVCU_CDM_KeyTable_PrintKeyTable(KeyTableList);
#endif
    }

    if(AVCU_CDM_API_STATUS_OK == status)
    {
        AVCU_CDM_DIAG_LOG_INFO(("Update decrypter is successful"));
        m_clearKeyData.m_cdmSessionCallback = cdmSessionCallback;
        *pEventType = AVCU_CDM_API_EventType_KeyReady;
    }
    else if(pEventType != NULL)
    {
        *pEventType = AVCU_CDM_API_EventType_KeyError;
    }
    else
    {
        /**/
    }

    if(licenseResponseRaw.pData != NULL)
    {
        (void)AVCU_CDM_MEM_free((void*)licenseResponseRaw.pData);
    }

    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}
#endif

SYSTEM_STATUS CdmClearKeySession:: SetServiceCertificate(
                                                            AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo,
                                                            AVCU_CDM_API_SERVICE_CERT_RESPONSE_DATA *response_data)
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmClearKeySession::SetServiceCertificate");

    /* nothing to be done for now */

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

SYSTEM_STATUS CdmClearKeySession:: UpdateServiceCertificate(
                                                            AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo,
                                                            uint32_t httpCode,
                                                            AVCU_CDM_API_SERVICE_CERT_RESPONSE_DATA *response_data)
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmClearKeySession::UpdateServiceCertificate");

    /* nothing to be done for now */

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

SYSTEM_STATUS CdmClearKeySession::UpdateProvisioningResponse(
                            const uint8_t*                  provisioningResponseData,
                            uint32_t                        provisioningResponseLength,
                            AVCU_CDM_API_SessionCallback    cdmSessionCallback,
                            AVCU_CDM_API_EventType          *pEventType,
                            ACVU_CDM_RAW_DATA              *pLicenseRequest,
                            uint32_t                                     *cdmStatus)
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmClearKeySession::UpdateProvisioningResponse");

    /* nothing to be done for now */

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}
SYSTEM_STATUS CdmClearKeySession::ReCreateSession()
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmClearKeySession::ReCreateSession");

    /* nothing to be done for now */

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

SYSTEM_STATUS CdmClearKeySession::CloseDecrypter()
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmClearKeySession::CloseDecrypter");

    /* nothing to be done for now */

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

SYSTEM_STATUS CdmClearKeySession::TriggerSessionResponseCb(
                            AVCU_CDM_API_EventType eventType,
                            uint8_t *cdmResponseMsg,
                            uint32_t cdmResponseMsgSize)
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmClearKeySession::SendCDMResponse");

    /* nothing to be done for now */

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

SYSTEM_STATUS CdmClearKeySession::RemoveDecrypter(void)
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_OK;
    SYSTEM_STATUS   systemstring_status = SYSTEMSTRING_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmClearKeySession::RemoveDecrypter");
    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    if(m_clearKeyData.m_decryptKey != NULL)
    {
        AVCU_CDM_MEM_free(m_clearKeyData.m_decryptKey);
        m_clearKeyData.m_decryptKey = NULL;
    }

    /* Remove kids from key mapping table only if kid entries have been added on GenerateKey */
    if(m_KidsAddedToKeyMappingTbl == true)
    {
        /* Mark it as false, as we are removing the entries */
        m_KidsAddedToKeyMappingTbl = false;

        /* Remove kids for the decrypter from key table (or atleast reduce ref_cnt) */
        status = RemoveKidsFromKeyTable();
    }

    /* destroy all the system handles here */
    if(m_clearKeyData.m_initData != NULL)
    {
        AVCU_CDM_MEM_free((void*)m_clearKeyData.m_initData);
        m_clearKeyData.m_initData = NULL;
        m_clearKeyData.m_initDataLength = 0U;
    }

    m_clearKeyData.m_cdmSessionCallback = NULL;

    if(SYSTEMSTRING_STATUS_OK != systemstring_status)
    {
        status = AVCU_CDM_API_STATUS_ERROR;
    }
    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);

    return (status);
}

SYSTEM_STATUS CdmClearKeySession::RemoveKidsFromKeyTable(void)
{
    SYSTEM_STATUS               status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_LICENSE_REQUEST    licenseRequest = {};
    ACVU_CDM_RAW_DATA           initData = {};
    uint32_t                    idx = 0U;
    SYSTEMUTIL_DLIST_List_t     KeyTableList = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmClearKeySession::RemoveKidsFromKeyTable");

    initData.size = m_clearKeyData.m_initDataLength;
    initData.pData = (uint8_t *) m_clearKeyData.m_initData;

    if (AVCU_CDM_API_STATUS_OK != AVCU_CDM_ParseInitData(&initData, &licenseRequest))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_ParseInitData Failed"));
    }
    else if(m_pCdmInstance == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("m_pCdmInstance is NULL"));
    }
    else if( (KeyTableList = m_pCdmInstance->getKeyTable()) == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("getKeyTable is invalid"));
    }
    else
    {
        initData.size = m_clearKeyData.m_initDataLength;
        initData.pData = (uint8_t *) m_clearKeyData.m_initData;
        status = AVCU_CDM_API_STATUS_OK;

        for(idx=0U; (idx<licenseRequest.numKids) && (status == AVCU_CDM_API_STATUS_OK); ++idx)
        {
            uint8_t *pPaddedKeyId = NULL;
            uint32_t origLen = 0U;
            uint32_t paddedLen = 0U;
            ACVU_CDM_RAW_DATA kid = {};
            uint32_t vgc_drm_key_handle = VGC_DRM_INVALID_OBJECT_HANDLE;

            status = AVCU_CDM_API_STATUS_ERROR;

            if(!SYSTEM_STATUS_IS_OK(AVCU_CDM_GetAlignedSizeForBase64((uint8_t *)licenseRequest.kids[idx], &origLen, &paddedLen)))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_GetAlignedSizeForBase64 failed"));
            }
            else if(!SYSTEM_STATUS_IS_OK(AVCU_CDM_AllocPadding((uint8_t *)licenseRequest.kids[idx], origLen, (paddedLen - origLen), &pPaddedKeyId)))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_AllocPadding failed for KID"));
            }
            else if(!SYSTEM_STATUS_IS_OK(AVCU_CDM_GetByteArrayFromBase64((const char *)pPaddedKeyId, &kid)))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_GetByteArrayFromBase64 failed KID = '%s'", licenseRequest.kids[idx]));
            }
            /* Remove entry from (kid, key) mapping table if ref cnt is 1 */
            else if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_KeyTable_Remove(KeyTableList, &kid, &vgc_drm_key_handle) )
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_KeyTable_Remove failed KID = '%s'", licenseRequest.kids[idx]));
            }
            else
            {
                /* Unset key if kid has been deleted from key table entry */
                if(vgc_drm_key_handle != VGC_DRM_INVALID_OBJECT_HANDLE)
                {
                    AVCU_CDM_KeyTable_Entry KeyTblEntryKeyToUnset = {};

                    KeyTblEntryKeyToUnset.kid = kid;
                    KeyTblEntryKeyToUnset.vgc_drm_key_handle = vgc_drm_key_handle;

                    status = m_pCdmInstance->UnsetKeyInVgcDrm(&KeyTblEntryKeyToUnset);
                }
                else
                {
                    status = AVCU_CDM_API_STATUS_OK;
                }
            }

            /* Cleanup memory */
            if(pPaddedKeyId)
            {
                AVCU_CDM_FreePadding(pPaddedKeyId);
            }
        }

#ifdef AVCU_CDM_DBG_KEY_TABLE
        /* Print the key table */
        AVCU_CDM_KeyTable_PrintKeyTable(KeyTableList);
#endif
    }

    /* Free the memory allocated for parsing init data once we successfully created the license request object */
    if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_JSON_DestroyLicenseRequest(&licenseRequest))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_JSON_FreeLicenseRequestObject Failed"));
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

bool CdmClearKeySession::SessionExists(const uint8_t *initData,uint32_t initDataLength)
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmClearKeySession::SessionExists");
    bool ret = false;

    if(initData == NULL || initDataLength == 0)
    {
        /* do nothing */
    }
    else if((m_clearKeyData.m_initDataLength == initDataLength) && (memcmp(m_clearKeyData.m_initData, initData, initDataLength) == 0))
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

void CdmClearKeySession::handleEvent(CdmDecrypterSessionEvent event, const uint8_t *pEventData, uint32_t eventDataLen)
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmClearKeySession::handleEvent");

    if((m_currentStateId == CdmDecrypterStateId_Last) || (m_StateList[m_currentStateId]->m_cdmDecrypterSession == NULL))
    {
        /* error case */
        AVCU_CDM_DIAG_LOG_ERROR(("handleEvent(): event=0x%x, pEventData = 0x%x eventDataLen=%d, m_currentStateId: 0x%x, m_cdmDecrypterSession: 0x%x",
            event, pEventData, eventDataLen, m_currentStateId, m_StateList[m_currentStateId]->m_cdmDecrypterSession));
        AVCU_CDM_StateMachine_SendStatusToClient(pEventData, eventDataLen, AVCU_CDM_API_STATUS_ERROR);
    }
    else
    {
        /* normal case */
        m_StateList[m_currentStateId]->handleStateEvent((CdmDecrypterSessionEvent)event, pEventData, eventDataLen);
    }
}

CdmClearKeySession::~CdmClearKeySession()
{
    RemoveDecrypter();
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

    //clears all information from a cipher context and free up any allocated memory associate with it,including ctx itself.
    //This function should be called after all operations using a cipher are complete so sensitive information does not remain in memory.
    if(m_clearKeyData.m_ctx !=NULL){
        AVCU_CDM_DIAG_LOG_MIL(("Free EVPContext"));
        EVP_CIPHER_CTX_free(m_clearKeyData.m_ctx);
    }
}

SYSTEM_STATUS CdmClearKeySession::Decrypt( const ACVU_CDM_RAW_DATA *kid,
                                        const uint8_t           *pCiphertext,
                                        const uint32_t          ciphertextLen,
                                        const ACVU_CDM_RAW_DATA *pInitVector,
                                        uint8_t                 *pCleartext){
    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmClearKeySession::Decrypt");
    SYSTEM_STATUS return_status = AVCU_CDM_API_STATUS_ERROR;
    EVP_CIPHER_CTX *ctx = m_clearKeyData.m_ctx;
    double decrypt_time;

    int decryptedDataLen = 0;
    int outputSize = 0;

    //openSSL integration
    AVCU_CDM_DIAG_LOG_INFO(("kid: key_uri = [%s] - size = [%d] state = [%d]", (char *)kid->pData, kid->size,GetCurrentState()));

    if(GetCurrentState() == CdmDecrypterStateId_Close)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("CdmDecrypterStateId:: CdmDecrypterStateId_Close"));
        return (return_status);
    }

    /* Wait for decryption till the license is updated */
    while(GetCurrentState() != CdmDecrypterStateId_Ready)
    {
        if((GetCurrentState() == CdmDecrypterStateId_Close) ||
            (GetCurrentState() == CdmDecrypterStateId_Error))
        {
            return_status = AVCU_CDM_API_STATUS_KEY_DOWNLOAD_FAILED;
            AVCU_CDM_DIAG_LOG_ERROR(("License Error - key Download Failed"));
            return (return_status);
        }
        /* Sleep for 10 mseconds rather than 1 second to avoid playback start delay */
        AVCU_CDM_DIAG_LOG_WARN(("!CdmDecrypterStateId_Ready - sleep"));
        usleep(10000);
    }

    if(GetCurrentState() == CdmDecrypterStateId_Ready)
    {
        AVCU_CDM_DIAG_LOG_INFO(("Key size: %d IV Size: %d ", m_clearKeyData.m_decryptKeyLength, pInitVector->size));
        /*As of now we are only using AES 128 decryption. The Key and IV should be each 16 bytes for successful decryption*/
        if(m_clearKeyData.m_decryptKeyLength != AES_128_DECRYPT_KEY_SIZE || pInitVector->size != AES_128_IV_SIZE)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Either Key or IV is not 16 bytes. Decryption will not succeed"));
        }
        else
        {
            AVCU_CDM_DIAG_LOG_INFO(("State Ready"));
            if(ctx == NULL){
               ctx = EVP_CIPHER_CTX_new();
               m_clearKeyData.m_ctx = ctx;
               AVCU_CDM_DIAG_LOG_INFO(("EVPContext create new context"));
            }else{
               AVCU_CDM_DIAG_LOG_INFO(("Re-use already created EVPContext"));
            }

            if (!ctx)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("EVPContextfailed"));
            }
            else
            {
                AVCU_CDM_DIAG_LOG_INFO(("EVPContext success"));
                /*Initiliaze the decrypt with AES 128 CBC*/
                gettimeofday(&f_decrypt_start_timestamp, 0);

                //int EVP_DecryptInit_ex(EVP_CIPHER_CTX *ctx, const EVP_CIPHER *cipher,ENGINE *impl, const unsigned char *key,const unsigned char *iv);
                if (!EVP_DecryptInit_ex(ctx, EVP_aes_128_cbc(), NULL, (unsigned char *)m_clearKeyData.m_decryptKey, (unsigned char *)pInitVector->pData))
                {
                    EVP_CIPHER_CTX_cleanup(ctx);
                    AVCU_CDM_DIAG_LOG_ERROR(("Unable To Initialize Decryption"));
                }
                else
                {
                    AVCU_CDM_DIAG_LOG_INFO(("EVP_DecryptInit_ex successful"));

                    EVP_CIPHER_CTX_set_padding(ctx, 0);

                    AVCU_CDM_DIAG_LOG_INFO(("EVP_CIPHER_CTX_set_padding successful"));

                    //int EVP_DecryptUpdate(EVP_CIPHER_CTX *ctx, unsigned char *out, int *outl,const unsigned char *in, int inl);
                    if ((!EVP_DecryptUpdate(ctx, pCleartext, &outputSize, (unsigned char *)pCiphertext, ciphertextLen)) ||
                        (outputSize == 0))
                    {
                        EVP_CIPHER_CTX_cleanup(ctx);
                        AVCU_CDM_DIAG_LOG_ERROR(("EVP_DecryptUpdate ciphertextLen= %lu and decryptedDataLen= %lu",ciphertextLen,outputSize));
                    }
                    else
                    {
                        decryptedDataLen = outputSize;
                        AVCU_CDM_DIAG_LOG_MIL(("EVP_DecryptUpdate ciphertextLen= %lu and decryptedDataLen= %lu",ciphertextLen,decryptedDataLen));

                        //int EVP_DecryptFinal_ex(EVP_CIPHER_CTX *ctx, unsigned char *outm, int *outl);
                        if (!EVP_DecryptFinal_ex(ctx, pCleartext + outputSize, &outputSize))

                        {
                            EVP_CIPHER_CTX_cleanup(ctx);
                            AVCU_CDM_DIAG_LOG_ERROR(("EVP_DecryptFinal_ex ciphertextLen= %lu and decryptedDataLen= %lu",ciphertextLen,outputSize));
                        }
                        else
                        {
                            gettimeofday(&f_decrypt_end_timestamp, 0);

                            decrypt_time = (f_decrypt_end_timestamp.tv_sec - f_decrypt_start_timestamp.tv_sec) * 1000.0f + (f_decrypt_end_timestamp.tv_usec - f_decrypt_start_timestamp.tv_usec) / 1000.0f;

                            AVCU_LockDiagnosticsMutex();

                            /* NOTE: Decryption average time formula used:
                               DecryptTimeAvg = ((PrevDecryptTimeAvg * NumOfValuesUsedForAverage)+currentDecryptTime)/(NumOfValuesUsedForAverage+1)

                               For the 1st correct decryption "PrevDecryptTimeAvg == NumOfValuesUsedForAverage == 0"
                             */
                            g_clearKeyDiagnostics.decryption_time_average = \
                                ((g_clearKeyDiagnostics.decryption_time_average * f_totalAvgDecryptTimeCount)+decrypt_time)/(f_totalAvgDecryptTimeCount+1);

                            AVCU_UnlockDiagnosticsMutex();
                            f_totalAvgDecryptTimeCount ++;
                            f_decrypt_start_timestamp = f_decrypt_end_timestamp = (struct timeval){0};

                            decryptedDataLen += outputSize;
                            AVCU_CDM_DIAG_LOG_INFO(("Decryption took %f milliseconds with length %lu", g_clearKeyDiagnostics.decryption_time_average,decryptedDataLen));

#ifdef DUMP_DECRYPTED_DATA //dump decrypted data
                            FILE *fdTSWriteBuffer;
                            fdTSWriteBuffer = fopen("/NDS/bin/decrypted.ts", "ab");
                            if (!fdTSWriteBuffer)
                            {
                                AVCU_CDM_DIAG_LOG_MIL(("====decrypter file not found===="));
                            }
                            else
                            {
                                fwrite (pCleartext, decryptedDataLen, 1, fdTSWriteBuffer);
                                fclose(fdTSWriteBuffer);
                                AVCU_CDM_DIAG_LOG_MIL(("====decryptedBuffer written success %d ====",(decryptedDataLen)));
                            }
#endif
                            EVP_CIPHER_CTX_cleanup(ctx);
                            AVCU_CDM_DIAG_LOG_INFO(("EVP_CIPHER_CTX_cleanup successful"));
                            return_status = AVCU_CDM_API_STATUS_OK;
                        }
                    }
                }
            }
        }
    }
    else
    {
        AVCU_CDM_DIAG_LOG_ERROR(("not expected state =%d ",GetCurrentState()));
    }
    AVCU_CDM_DIAG_LOG_FN_EXIT(return_status);
    return return_status;
}
