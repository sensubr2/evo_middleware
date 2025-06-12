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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <contiguousmemory.h>
#include "diag_log.h"
#include <ipc_common.h>
#include "vgc_drm_hardening.h"

/* AVCU_CDM */
#include "avcu_cdm_common.h"
#include "avcu_cdm_api.h"
#include "avcu_cdm_server.h"
#include "avcu_cdm_server_ipc.h"
#include "avcu_cdm_config.h"
#include "avcu_cdm_mem.h"
#include "avcu_cdm_ipc_common.h"
#include "avcu_cdm_json.h"
#include "avcu_cdm_keytable.h"

#define AVCU_CDM_DIAG_NAME   ("AVCU_CDM_S") /* @brief DIAG output name for AVCU_CDM_S */


/** AVCU_CDM segment ID for DIAG */
uint32_t                        gAvcuCdmSegmentId;
#define AVCU_CDM_DIAG_SEG_ID    gAvcuCdmSegmentId


AVCU_CDM_API_INSTANCE_HANDLE AVCU_CDM_API_GetInstanceHandleForAvcuSession(uint32_t avcuSessionHandle)
{
    return 0;
}


SYSTEM_STATUS AVCU_CDM_API_DecryptData( uint32_t                    avcuSessionHandle,
                                        const ACVU_CDM_RAW_DATA     *kid,
                                        uint8_t                     *pCiphertext,
                                        const uint32_t              CiphertextLen,
                                        const ACVU_CDM_RAW_DATA     *iv,
                                        uint8_t                     *pCleartext)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_DecryptData");

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_API_DecryptSubSampleData( uint32_t           avcuSessionHandle,
                                        const ACVU_CDM_RAW_DATA     *kid,
                                        uint8_t                     *pCiphertext,
                                        const uint32_t              CiphertextLen,
                                        const ACVU_CDM_RAW_DATA     *iv,
                                        AVCU_CDM_API_SUBSAMPLE_INFO subsample_info,
                                        uint8_t                     *pCleartext)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    return status;
}

SYSTEM_STATUS AVCU_CDM_API_SetCacheDirectory(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                             SYSTEMLOCATOR_Handle cacheDirLocatorHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_SetCacheDirectory");

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}


#include <stdio.h>

SYSTEM_STATUS AVCU_CDM_API_CreateDecrypterInstance(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                                    const uint8_t *mediaKeySystem,
                                                    const uint8_t *initData,
                                                    uint32_t    initDataLen,
                                                    const uint8_t *appData,
                                                    uint32_t    appDataLen,
                                                    AVCU_CDM_API_DECRYPTER_HANDLE *pCdmDecrypterHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_CreateDecrypterInstance");

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS AVCU_CDM_API_GenerateKey(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                       uint8_t ui8LDL,
                                       const void *userData,
                                       AVCU_CDM_API_SessionCallback sessionCallback)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_GenerateKey");

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_API_UpdateServiceCert( AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                              AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                             AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo,
                                             uint32_t httpCode)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_UpdateServiceCert");

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_API_SetServiceCert(
                                          AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                          AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                          AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_SetServiceCert");

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;

}

SYSTEM_STATUS AVCU_CDM_API_ProvisionResponseUpdate(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                          const void *userData,
                                          AVCU_CDM_API_SessionCallback sessionCallback,
                                          const uint8_t *provisionResponseData,
                                          uint32_t    provisionResponseDataLen)
{
    SYSTEM_STATUS           status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_ProvisionResponseUpdate");

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_API_MediaKeyUpdate(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                            const void *userData,
                                            AVCU_CDM_API_SessionCallback sessionCallback,
                                            const uint8_t *licenseResponseData,
                                            uint32_t    responseDataLen)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_MediaKeyUpdate");

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_API_MediaKeyRemove(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
        const void *userData,
        AVCU_CDM_API_SessionCallback sessionCallback)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_MediaKeyRemove");

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_API_MediaKeyClose(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_MediaKeyClose");

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_API_UpdateDecrypterDeviceInstance(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                                         uint32_t                      deviceInstance)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_API_SessionDecrypt(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                          int sectionInfoFlag,
                                          uint8_t * buffer,
                                          uint32_t bufferLen,
                                          const uint8_t * keyId,
                                          uint32_t keyIdLen,
                                          uint8_t * iv)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_SessionDecrypt");

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_API_SessionGetDecryptionParams(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                                      AVCU_CDM_API_SESSION_DECRYPTION_PARAMS * decryption_params)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_SessionDecrypt");

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

AVCU_CDM_API_SessionCallback AVCU_CDM_Server_Get_SessionCallback(uint32_t avcuSessionHandle)
{
    AVCU_CDM_API_SessionCallback cdmSessionCallback = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_Get_SessionCallback");
    return cdmSessionCallback;
}

void * AVCU_CDM_Server_Get_SessionCallbackData(uint32_t avcuSessionHandle)
{
    void *sessionCbPrivData = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Server_Get_SessionCallbackData");
    return sessionCbPrivData;
}

SYSTEM_STATUS AVCU_CDM_CONFIG_API_GetNumberOfKeySystemsSupported(uint32_t* p_key_system_supported_count)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_CONFIG_API_GetNumberOfKeySystemsSupported");

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_CONFIG_API_GetKeySystemTypeByIndex(uint32_t KeySystemIndex, char **p_key_system_supported_type)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_CONFIG_API_GetKeySystemTypeByIndex");

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_CONFIG_API_GetKeySystemNameByIndex(uint32_t KeySystemIndex, char **p_key_system_supported_name)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_CONFIG_API_GetKeySystemNameByIndex");

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_API_DownloadKey(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                       const void *userData,
                                       AVCU_CDM_API_SessionCallback sessionCallback,
                                       const uint8_t* keyUri){
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_DownloadKey");

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_API_CleanUpCDMLeftOver (void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_CleanUpCDMLeftOver");

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

