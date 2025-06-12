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
#include <assert.h>
#include <string.h>
#include <sys/types.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <contiguousmemory.h>
#include "diag_log.h"
#include <ipc_common.h>

/* AVCU_CDM */
#include "avcu_cdm_common.h"
#include "avcu_cdm_api.h"
#include "avcu_cdm_server_ipc.h"
#include "avcu_cdm_config.h"
#include "avcu_cdm_mem.h"
#include "avcu_cdm_ipc_common.h"
#include "avcu_cdm_json.h"
#include "avcu_cdm_keytable.h"
#include "avcu_cdm_test_server_api.h"
#include "avcu_test_common.h"

/*****************************************************************************\
  \Variables
\*****************************************************************************/
AVCU_TEST_DEFINE_LOGGING_ID

/* AVCU CDM segment ID for DIAG */
#define AVCU_CDM_DIAG_SEG_ID    AVCU_TEST_LoggingId


/** @brief Create a CDM instance. This is a synchronous API.
 *  @param[in]  avcuSessionHandle handle for AVCU session
 *  @param[out] pCdmInstanceHandle handle to the new CDM instance
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if failed
 *  @retval #AVCU_CDM_API_STATUS_NOT_SUPPORTED if the api is not supported.
 */
SYSTEM_STATUS   AVCU_CDM_Test_API_CreateInstance(uint32_t avcuSessionHandle, AVCU_CDM_API_InstanceCallback cb, AVCU_CDM_API_INSTANCE_HANDLE *pCdmInstanceHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Test_API_CreateInstance");

    if( (pCdmInstanceHandle == NULL) || (avcuSessionHandle == 0U))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_Test_API_CreateInstance(): Invalid params: pCdmInstanceHandle: 0x%x, avcuSessionHandle: 0x%x", pCdmInstanceHandle, avcuSessionHandle));
    }
    else
    {
        status = AVCU_CDM_Server_CreateInstance(avcuSessionHandle, NULL, pCdmInstanceHandle);
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

/** @brief Destroy a CDM instance. This is a synchronous API.
 *  @param[in] cdmInstanceHandle handle to the CDM instance to be destroyed
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if failed
 *  @retval #AVCU_CDM_API_STATUS_NOT_SUPPORTED if the api is not supported.
 */
SYSTEM_STATUS AVCU_CDM_Test_API_DestroyInstance(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Test_API_DestroyInstance");

    AVCU_CDM_DIAG_LOG_PARAMS(("AVCU_CDM_Test_API_DestroyInstance(): cdmInstanceHandle: 0x%x", cdmInstanceHandle));

    if(cdmInstanceHandle == 0U)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("cdmInstanceHandle is zero."));
    }
    else
    {
        status = AVCU_CDM_Server_DestroyInstance(cdmInstanceHandle);
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

/** @brief Create a decrypter for the CDM instance
 *  @param[in] cdmInstanceHandle handle to the CDM instance
 *  @param[in] mediaKeySystem - Media Key system
 *  @param[in] initData - Initialization data consists of container-specific data used for Key Request generation
 *  @param[in] initDataLen - Size of the initialization data
 *  @param[in] appData - Carries application-specific data with the Key Request
 *  @param[in] appDataLen - Size of the app data
 *  @param[out] pCdmDecrypterHandle handle to the CDM decrypter instance
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR/AVCU_CDM_API_STATUS_IO_ERROR/AVCU_CDM_API_STATUS_OS_FAILURE if failed
 */
SYSTEM_STATUS AVCU_CDM_Test_API_CreateDecrypterInstance(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                                    const uint8_t *mediaKeySystem,
                                                    const uint8_t *initData,
                                                    uint32_t    initDataLen,
                                                    const uint8_t *appData,
                                                    uint32_t    appDataLen,
                                                    AVCU_CDM_API_DECRYPTER_HANDLE *pCdmDecrypterHandle)
{
    SYSTEM_STATUS status                        = AVCU_CDM_API_STATUS_ERROR;
    uint32_t mediaKeyLen                        = 0U;
    AVCU_CDM_IPC_MESSAGE message={};

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Test_API_CreateDecrypterInstance");
    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Test_API_CreateDecrypterInstance(): cdmInstanceHandle: 0x%x, mediaKeySystem=%s, initData=0x%x, initDataLen=%d, appData=0x%x, appDataLen=%d, pCdmDecrypterHandle=0x%x",
                                cdmInstanceHandle, mediaKeySystem, initData, initDataLen, appData, appDataLen, pCdmDecrypterHandle));

    if(cdmInstanceHandle == 0U)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("cdmInstanceHandle is zero."));
    }
    else if((mediaKeySystem==NULL) || (initData==NULL) || (initDataLen==0U) || (pCdmDecrypterHandle == NULL)
        || (MESSAGE_BUFFER_LENGTH < (mediaKeyLen = strlen((const char *) mediaKeySystem)) )
        || (MESSAGE_BUFFER_LENGTH < initDataLen )
        || (MESSAGE_BUFFER_LENGTH < appDataLen )
        || ( (appData == NULL) && (appDataLen != 0U) )
        )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid arguments"));
    }
    else
    {
        message.type.msgToServer_type = AVCU_CDM_IPC_MSG_TO_SVR_CREATE_DECRYPTER_INSTANCE;
        message.payload.createDecrypterInfo.initDataBuff.pBuf = (uint8_t *) initData;
        message.payload.createDecrypterInfo.initDataBuff.szData = initDataLen;
        message.payload.createDecrypterInfo.appDataBuff.pBuf = (uint8_t *) appData;
        message.payload.createDecrypterInfo.appDataBuff.szData = appDataLen;
        message.payload.createDecrypterInfo.mediaKeySytemBuff.pBuf = (uint8_t *) mediaKeySystem;
        message.payload.createDecrypterInfo.mediaKeySytemBuff.szData = strlen((const char *) mediaKeySystem);

        status = AVCU_CDM_Server_CreateDecrypterInstance(cdmInstanceHandle,
                                                        (const uint8_t *)&message,
                                                        sizeof(AVCU_CDM_IPC_MESSAGE),
                                                        pCdmDecrypterHandle);
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

/**
 * @brief Generate a key request.
 *
 * CDM Decrypter shall request the Key system for a license using the Key Ids in the initData.
 *
 * @param[in] cdmDecrypterHandle  - CDM decrypter handle - Session/Decrypter handle for specific initData
 * @param[in] userData            - User Data
 * @param[in] sessionCallback     - A callback from CDM once it generates the Key Request and it handles
 *                                  KeyMessage, KeyReady and KeyError events
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR/AVCU_CDM_API_STATUS_IO_ERROR/AVCU_CDM_API_STATUS_OS_FAILURE if failed
 */
SYSTEM_STATUS AVCU_CDM_Test_API_GenerateKey(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                        const void *userData,
                                        AVCU_CDM_API_SessionCallback sessionCallback)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE message={};

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Test_API_GenerateKey");

    AVCU_CDM_DIAG_LOG_PARAMS(("AVCU_CDM_Test_API_GenerateKey(): CdmDecrypterHandle: 0x%x, sessionCallback=%p",
                                cdmDecrypterHandle, sessionCallback));

    if((cdmDecrypterHandle == 0U) || (sessionCallback==NULL))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid params"));
    }
    else
    {
        message.type.msgToServer_type = AVCU_CDM_IPC_MSG_TO_SVR_GENERATE_KEY;
        message.payload.generateKeyInfo.cdmDecrypterHandle = cdmDecrypterHandle;
        message.payload.generateKeyInfo.userData = (uint32_t *) userData;
        message.payload.generateKeyInfo.cdmSessionCallback = sessionCallback;

        AVCU_CDM_Server_GenerateKey( (const uint8_t *)&message, sizeof(AVCU_CDM_IPC_MESSAGE));

        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}


/**
 * @brief Update the key  received as a response to the key request.
 *
 * @param[in] cdmDecrypterHandle  - CDM decrypter handle - Session/Decrypter handle for specific initData
 * @param[in] userData            - User Data
 * @param[in] sessionCallback     - Callback to be called when response to AVCU_CDM_API_MediaKeyUpdate has been received
 * @param[in] licenseResponseData - License Response data (key, policy) to be used by CDM for decryption
 * @param[in] responseDataLen     - Size of the response data
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR/AVCU_CDM_API_STATUS_IO_ERROR/AVCU_CDM_API_STATUS_OS_FAILURE if failed
 */
SYSTEM_STATUS AVCU_CDM_Test_API_MediaKeyUpdate(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                            const void *userData,
                                            AVCU_CDM_API_SessionCallback sessionCallback,
                                            const uint8_t *licenseResponseData,
                                            uint32_t    responseDataLen)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE *pmessage = NULL;
    uint32_t    ipcMsgLen=0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Test_API_MediaKeyUpdate");

    AVCU_CDM_DIAG_LOG_PARAMS(("AVCU_CDM_Test_API_MediaKeyUpdate(): CdmDecrypterHandle: 0x%x, licenseResponseData: 0x%x, responseDataLen=: %d, licenseData: \"%.10s\"",
                                cdmDecrypterHandle, licenseResponseData, responseDataLen, (char *) licenseResponseData));

    if((cdmDecrypterHandle == 0U) || (sessionCallback==NULL) || (licenseResponseData==NULL) || (responseDataLen==0U)
        || (MESSAGE_BUFFER_LENGTH < responseDataLen ) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid arguments"));
    }
    else
    {
        ipcMsgLen = sizeof(AVCU_CDM_IPC_MESSAGE) + AVCU_CDM_WORD_ALIGNED_SZ(responseDataLen);

        pmessage = AVCU_CDM_MEM_calloc(1U, ipcMsgLen);
        if(pmessage == NULL)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Unable to allocate memory for sendig IPC pmessage: %d", ipcMsgLen));
        }
        else
        {
            pmessage->type.msgToServer_type = AVCU_CDM_IPC_MSG_TO_SVR_MEDIA_KEY_UPDATE;
            pmessage->payload.mediaKeyUpdateInfo.cdmDecrypterHandle = cdmDecrypterHandle;
            pmessage->payload.mediaKeyUpdateInfo.userData = (uint32_t *) userData;
            pmessage->payload.mediaKeyUpdateInfo.cdmSessionCallback = sessionCallback;

            AVCU_CDM_IpcInitVarData(&pmessage->payload.mediaKeyUpdateInfo.vszMem, ipcMsgLen);
            if(     AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcStoreVarData( /* licenseDataBuff */
                                                                licenseResponseData,
                                                                responseDataLen,
                                                                &pmessage->payload.mediaKeyUpdateInfo.licenseDataBuff,
                                                                &pmessage->payload.mediaKeyUpdateInfo.vszMem) )
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to store license data in IPC"));
            }
            else if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcMarkClosedVarData(&pmessage->payload.mediaKeyUpdateInfo.vszMem) ) /* mark it closed / reset idxVarDataBuf buffer to be read from peer side */
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to close var len IPC data"));
            }
            else if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcExtractVarData(
                                                                    &pmessage->payload.mediaKeyUpdateInfo.licenseDataBuff,
                                                                    &pmessage->payload.mediaKeyUpdateInfo.vszMem) )
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to retrieve MediaKeyUpdate data from IPC"));
            }
            else
            {
                AVCU_CDM_Server_MediaKeyUpdate((const uint8_t *)pmessage, ipcMsgLen);
                status = AVCU_CDM_API_STATUS_OK;
            }

            AVCU_CDM_MEM_free(pmessage);
            pmessage = NULL;
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}


/**
 * @brief Close the media key session.
 *
 * Any resources associated with this media key session is released. Any persistent data
 * should not be released or cleared.
 *
 * @param[in] cdmDecrypterHandle  - CDM decrypter handle - Session/Decrypter handle for specific initData
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR/AVCU_CDM_API_STATUS_IO_ERROR/AVCU_CDM_API_STATUS_OS_FAILURE if failed
 */
SYSTEM_STATUS AVCU_CDM_Test_API_MediaKeyClose(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE message = {};

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Test_API_MediaKeyClose");

    AVCU_CDM_DIAG_LOG_PARAMS(("AVCU_CDM_Test_API_MediaKeyClose(): CdmDecrypterHandle: 0x%x", cdmDecrypterHandle));

    message.type.msgToServer_type = AVCU_CDM_IPC_MSG_TO_SVR_MEDIA_KEY_CLOSE;
    message.payload.cdmDecrypterHandle = cdmDecrypterHandle;

    if(cdmDecrypterHandle == 0U)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("CdmDecrypterHandle is zero."));
    }
    else
    {
        AVCU_CDM_Server_MediaKeyClose( (const uint8_t *)&message, sizeof(AVCU_CDM_IPC_MESSAGE));
        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}


/**
 * @brief Remove the media key session.
 *
 * Any resources associated with this media key session is released. Any persistent data
 * shall now be removed.
 *
 * @param[in] cdmDecrypterHandle  - CDM decrypter handle - Session/Decrypter handle for specific initData
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR/AVCU_CDM_API_STATUS_IO_ERROR/AVCU_CDM_API_STATUS_OS_FAILURE if failed
 */
SYSTEM_STATUS AVCU_CDM_Test_API_MediaKeyRemove(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE message = {};

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Test_API_MediaKeyRemove");

    AVCU_CDM_DIAG_LOG_PARAMS(("AVCU_CDM_Test_API_MediaKeyRemove(): CdmDecrypterHandle: 0x%x", cdmDecrypterHandle));

    message.type.msgToServer_type = AVCU_CDM_IPC_MSG_TO_SVR_MEDIA_KEY_REMOVE;
    message.payload.cdmDecrypterHandle = cdmDecrypterHandle;

    if(cdmDecrypterHandle == 0U)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("CdmDecrypterHandle is zero."));
    }
    else
    {
        AVCU_CDM_Server_MediaKeyRemove( (const uint8_t *)&message, sizeof(AVCU_CDM_IPC_MESSAGE));
        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

