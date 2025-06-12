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
#include <errno.h>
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
#include "avcu_config.h"
#include "avcu_cdm_mem.h"
#include "avcu_cdm_ipc_common.h"
#include "avcu_cdm_json.h"
#include "avcu_cdm_keytable.h"

#define AVCU_CDM_DIAG_NAME   ("AVCU_CDM_S") /* @brief DIAG output name for AVCU_CDM_S */


/** AVCU_CDM segment ID for DIAG */
uint32_t                        gAvcuCdmSegmentId;
#define AVCU_CDM_DIAG_SEG_ID    gAvcuCdmSegmentId

/* Initialization indicator */
static uint32_t g_initCountCdmSvr = 0U;

#ifdef FEATURE_DASH_WIDEVINE_DRM
/*Parallel execution of  below AVCU CDM apis were causing multiple crashes in avcu_cdm_statemachine.
AVCU_CDM_API_GenerateKey()
AVCU_CDM_API_ProvisionResponseUpdate()
AVCU_CDM_API_MediaKeyUpdate()
AVCU_CDM_API_MediaKeyRemove()
AVCU_CDM_API_MediaKeyClose
Now these apis are protected using g_cdm_api_mutex to prevent crashes in state machine */
static SYSTEMUTIL_THR_Mutex_t g_cdm_api_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
#endif

static SYSTEM_STATUS initDiagSegments(void);
static SYSTEM_STATUS termDiagSegments(void);

SYSTEM_STATUS AVCU_CDM_API_Init(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    /* For cleanup if initialisation fails */
    enum
    {
        DONE_INIT_DIAGSEG,
        DONE_INIT_SYSSTRING,
        DONE_INIT_VGC_DRM,
        DONE_INIT_CDMCONFIG,
        DONE_INIT_MEM,
        DONE_INIT_SVRIPC,
        DONE_INIT_JSON,
        DONE_KEYTABLE_INIT
#ifdef FEATURE_DASH_WIDEVINE_DRM
        ,DONE_CDM_API_MUTEX_INIT
#endif
    };
    uint32_t done_init_bmask = 0;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_Init");

    DIAG_LOG_MIL(gAvcuCdmSegmentId, ("AVCU_CDM has been called for initialization"));

    /* Perform initialization only once */
    if(g_initCountCdmSvr == 0U)
    {
        STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
            initDiagSegments(),
            done_init_bmask, DONE_INIT_DIAGSEG,
            ("failed to init diag segments, status=%#x", status) );

        STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
            SYSTEMSTRING_Init(),
            done_init_bmask, DONE_INIT_SYSSTRING,
            ("SYSTEMSTRING_Init failed with status = 0x%x", status) );

#ifndef DISABLE_VGC_HARDENNG
        STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
            VGC_DRM_HARDENING_Init(),
            done_init_bmask, DONE_INIT_VGC_DRM,
            ("VGC_DRM_HARDENING_Init failed with status = 0x%x", status) );
#endif

        STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
            AVCU_CDM_CONFIG_Init(),
            done_init_bmask, DONE_INIT_CDMCONFIG,
            ("failed to load config parameters, status=%#x", status) );

        STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
            AVCU_CDM_MEM_Init(),
            done_init_bmask, DONE_INIT_MEM,
            ("failed to init AVCU_CDM memory pool, status=%#x", status) );

        /* Initialize server side IPC */
        STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
            AVCU_CDM_SVR_IPC_Init(),
            done_init_bmask, DONE_INIT_SVRIPC,
            ("failed to init AVCU CDM IPC, status=%#x", status) );

        STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
            AVCU_CDM_JSON_Init(),
            done_init_bmask, DONE_INIT_JSON,
            ("failed to init AVCU CDM JSON, status=%#x", status) );

        STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        AVCU_CDM_KeyTable_Init(),
        done_init_bmask, DONE_KEYTABLE_INIT,
        ("failed to init AVCU CDM Key Table, status=%#x", status) );

#ifdef FEATURE_DASH_WIDEVINE_DRM
        STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        AVCU_COMMON_MutexInit(&g_cdm_api_mutex),
        done_init_bmask, DONE_CDM_API_MUTEX_INIT,
        ("failed to init AVCU CDM Mutex, status=%#x", status) );
#endif


        if( !SYSTEM_STATUS_IS_OK(status) )
        {
#ifdef FEATURE_DASH_WIDEVINE_DRM
            TERM_IF_INITIALISED(done_init_bmask, DONE_CDM_API_MUTEX_INIT,
                     AVCU_COMMON_MutexDestroy(&g_cdm_api_mutex));
#endif

            TERM_IF_INITIALISED(done_init_bmask, DONE_KEYTABLE_INIT,
                    AVCU_CDM_KeyTable_Term());

            TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_JSON,
                    AVCU_CDM_JSON_Term());

            /* Cleanup on initialisation failure */
            TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_SVRIPC,
                AVCU_CDM_SVR_IPC_Term());

            TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_MEM,
                AVCU_CDM_MEM_Term());

            /* No cleanup for cdm config */
            /* TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_CDMCONFIG,
                void()); */

#ifndef DISABLE_VGC_HARDENNG
            TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_VGC_DRM,
                (void) VGC_DRM_HARDENING_Term() );
#endif

            TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_SYSSTRING,
                (void) SYSTEMSTRING_Term() );

            TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_DIAGSEG,
                termDiagSegments());

            status = AVCU_CDM_API_STATUS_OS_FAILURE;
        }

        DIAG_LOG_MIL(gAvcuCdmSegmentId, ("AVCU_CDM_API_Init completed, status = 0x%x", status));
    }

    if( SYSTEM_STATUS_IS_OK(status) )
    {
        g_initCountCdmSvr++;

        status = AVCU_CDM_API_STATUS_OK;
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_CDM_API_Term(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    /* for storing which termination routines failed, 0 means nothing failed */
    enum
    {
#ifdef FEATURE_DASH_WIDEVINE_DRM
        ERR_TERM_CDM_API_MUTEX,
#endif
        ERR_TERM_KEYTABLE,
        ERR_TERM_JSON,
        ERR_TERM_SVRIPC,
        ERR_TERM_MEM,
        ERR_TERM_VGCDRM,
        ERR_TERM_SYSSTRING,
        ERR_TERM_DIAGSEG
    };
    uint32_t err_term_bmask = 0;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_Term");

    DIAG_LOG_MIL(gAvcuCdmSegmentId, ("AVCU CDM has been called for termination"));

    if(g_initCountCdmSvr == 1)
    {
        g_initCountCdmSvr--;

        AVCU_CDM_DestroyFactoryInstance();

#ifdef FEATURE_DASH_WIDEVINE_DRM
        EXECFN_SETFAILBIT_REPORT_ERR(status,
            AVCU_COMMON_MutexDestroy(&g_cdm_api_mutex),
            err_term_bmask, ERR_TERM_CDM_API_MUTEX,
            ("failed to destroy AVCU CDM API MUTEX, status=%#x", status) );
#endif

        EXECFN_SETFAILBIT_REPORT_ERR(status,
            AVCU_CDM_KeyTable_Term(),
            err_term_bmask, ERR_TERM_KEYTABLE,
            ("failed to terminate AVCU CDM Key Table, status=%#x", status) );

        EXECFN_SETFAILBIT_REPORT_ERR(status,
            AVCU_CDM_JSON_Term(),
            err_term_bmask, ERR_TERM_JSON,
            ("failed to terminate AVCU CDM JSON, status=%#x", status) );

        EXECFN_SETFAILBIT_REPORT_ERR(status,
            AVCU_CDM_SVR_IPC_Term(),
            err_term_bmask, ERR_TERM_SVRIPC,
            ("failed to terminate AVCU CDM IPC, status=%#x", status) );

        EXECFN_SETFAILBIT_REPORT_ERR(status,
            AVCU_CDM_MEM_Term(),
            err_term_bmask, ERR_TERM_MEM,
            ("failed to close memory pool, status=%#x", status) );

#ifndef DISABLE_VGC_HARDENNG
        EXECFN_SETFAILBIT_REPORT_ERR(status,
            VGC_DRM_HARDENING_Term(),
            err_term_bmask, ERR_TERM_VGCDRM,
            ("VGC_DRM_HARDENING_Term failed with status = 0x%x", status) );
#endif
        EXECFN_SETFAILBIT_REPORT_ERR(status,
            SYSTEMSTRING_Term(),
            err_term_bmask, ERR_TERM_SYSSTRING,
            ("SYSTEMSTRING_Term failed with status = 0x%x", status) );

        EXECFN_SETFAILBIT_REPORT_ERR(status,
            termDiagSegments(),
            err_term_bmask, ERR_TERM_DIAGSEG,
            ("termDiagSegments failed with status = 0x%x", status) );


        if(err_term_bmask)
        {
            status = AVCU_CDM_API_STATUS_OS_FAILURE;
        }
        else
        {
            status = AVCU_CDM_API_STATUS_OK;
        }

        DIAG_LOG_MIL(gAvcuCdmSegmentId, ("AVCU_CDM_API_Term completed, status = 0x%x", status));
    }
    else if(g_initCountCdmSvr == 0)
    {
        /* term called without init */
        DIAG_LOG_ERROR(gAvcuCdmSegmentId, ("Error: AVCU_CDM_API_Term called before AVCU_CDM_API_Init"));
        status = AVCU_CDM_API_STATUS_OS_FAILURE;
    }
    else
    {
        /* wait for all clients to close */
        g_initCountCdmSvr--;
    }

    return status;
}

SYSTEM_STATUS AVCU_CDM_API_CreateInstance(uint32_t avcuSessionHandle,
                                            AVCU_CDM_API_INSTANCE_HANDLE *pCdmInstanceHandle,
                                            AVCU_CDM_API_InstanceCallback instanceCallback)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_CreateInstance");

    if( (pCdmInstanceHandle == NULL) || (avcuSessionHandle == 0U))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_API_CreateInstance(): Invalid params: pCdmInstanceHandle: 0x%x, avcuSessionHandle: 0x%x", pCdmInstanceHandle, avcuSessionHandle));
    }
    else
    {
#ifdef FEATURE_DASH_WIDEVINE_DRM
        if ( AVCU_COMMON_MutexLock(&g_cdm_api_mutex) == AVCU_API_STATUS_OK )
        {
#endif
            status = AVCU_CDM_Server_CreateInstance(avcuSessionHandle,instanceCallback, pCdmInstanceHandle);
            if(status != AVCU_CDM_API_STATUS_OK)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to create instance=0x%x", status));
            }
            else
            {
                AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_API_CreateInstance(): cdmInstanceHandle: 0x%x",*pCdmInstanceHandle));
            }
#ifdef FEATURE_DASH_WIDEVINE_DRM
            (void) AVCU_COMMON_MutexUnlock(&g_cdm_api_mutex);
        }
        else
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Failed to lock API to create instance=0x%x", status));
        }
#endif
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_API_DestroyInstance(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_DestroyInstance");

    AVCU_CDM_DIAG_LOG_PARAMS(("AVCU_CDM_API_DestroyInstance(): cdmInstanceHandle: 0x%x", cdmInstanceHandle));

    if(cdmInstanceHandle == 0U)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("cdmInstanceHandle is zero."));
    }
    else
    {
#ifdef FEATURE_DASH_WIDEVINE_DRM
        if ( AVCU_COMMON_MutexLock(&g_cdm_api_mutex) == AVCU_API_STATUS_OK )
        {
#endif
            status = AVCU_CDM_Server_DestroyInstance(cdmInstanceHandle);
            if(status != AVCU_CDM_API_STATUS_OK)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to destroy the CDM instance status=0x%x", status));
            }
            else
            {
                AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_API_DestroyInstance(): cdmInstanceHandle: 0x%x",cdmInstanceHandle));
            }
#ifdef FEATURE_DASH_WIDEVINE_DRM
            (void) AVCU_COMMON_MutexUnlock(&g_cdm_api_mutex);
        }
        else
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Failed to lock API to destroy instance=0x%x", status));
        }
#endif
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}



/**
 * @brief Get the AVCU_CDM instance associated with an AVCU session handle
 * @param[in] avcuSessionHandle the AVCU session handle to match an AVCU_CDM instance with
 * @retval AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL if the AVCU session handle is not matched
 * @retval A valid AVCU_CDM instance handle if the AVCU session handle is matched
 */
AVCU_CDM_API_INSTANCE_HANDLE AVCU_CDM_API_GetInstanceHandleForAvcuSession(uint32_t avcuSessionHandle)
{
    return AVCU_CDM_Server_GetInstanceHandleForAvcuSession(avcuSessionHandle);
}

/** @brief Decrypt data for the AVCU session
 *  @param[in]  avcuSessionHandle - AVCU session handle
 *  @param[in]  kid               - Key id for sample to be decrypted
 *  @param[in]  pCiphertext       - encrypted data
 *  @param[in]  CiphertextLen     - encrypted data length
 *  @param[in]  iv                - initialization vector for sample
 *  @param[out] pCleartext        - pointer clear text (decrypted data)
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if not found/failed
 */
SYSTEM_STATUS AVCU_CDM_API_DecryptData( uint32_t                    avcuSessionHandle,
                                        const ACVU_CDM_RAW_DATA     *kid,
                                        uint8_t               *pCiphertext,
                                        const uint32_t              CiphertextLen,
                                        const ACVU_CDM_RAW_DATA     *iv,
                                        uint8_t                     *pCleartext)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_DecryptData");

    if(     (avcuSessionHandle == 0U)
        ||  (kid == NULL) || (kid->pData == NULL) || (kid->size == 0)
        ||  (iv == NULL) || (iv->pData == NULL) || (iv->size == 0)
        ||  (pCleartext == NULL) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid params: %x, %x, %x, %x, %x, %x", avcuSessionHandle, kid, pCiphertext, CiphertextLen, iv, pCleartext));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("params: %x, %x, %s, %d, %x, %x, %x, %s, %d, %x", avcuSessionHandle, kid, kid->pData, kid->size, pCiphertext, CiphertextLen, iv, iv->pData, iv->size, pCleartext));
        status = AVCU_CDM_Server_DecryptData(avcuSessionHandle, kid, pCiphertext, CiphertextLen, iv, pCleartext);
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_API_DecryptSubSampleData( uint32_t                    avcuSessionHandle,
                                        const ACVU_CDM_RAW_DATA     *kid,
                                        uint8_t               *pCiphertext,
                                        const uint32_t              CiphertextLen,
                                        const ACVU_CDM_RAW_DATA     *iv,
                                        AVCU_CDM_API_SUBSAMPLE_INFO subsample_info,
                                        uint8_t                     *pCleartext)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_DecryptSubSampleData");

    if(     (avcuSessionHandle == 0U)
        ||  (pCleartext == NULL) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid params: %x, %x, %x, %x, %x, %x", avcuSessionHandle, kid, pCiphertext, CiphertextLen, iv, pCleartext));
    }
    else
    {
        status = AVCU_CDM_Server_DecryptSubsampleData(avcuSessionHandle, kid, pCiphertext, CiphertextLen, iv, pCleartext,subsample_info);
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_API_SetCacheDirectory(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                             SYSTEMLOCATOR_Handle cacheDirLocatorHandle)
{
    SYSTEM_STATUS status;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_SetCacheDirectory");

    status = AVCU_CDM_Server_SetCacheDirectory(cdmInstanceHandle, cacheDirLocatorHandle);

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

/** @brief Create a CDM decrypter  instance for the corresponding CDM instance. This is a synchronous API.
 *  @param[in] cdmInstanceHandle handle to the CDM instance
 *  @param[in] mediaKeySystem - Media Key system
 *  @param[in] initData - Initialization data consists of container-specific data used for Key Request generation
 *  @param[in] initDataLen - Size of the initialization data
 *  @param[in] appData - Carries application-specific data with the Key Request
 *  @param[in] appDataLen - Size of the app data
 *  @param[out] pCdmDecrypterHandle handle to the CDM decrypter instance
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if failed
 *  @retval #AVCU_CDM_API_STATUS_NOT_SUPPORTED if the api is not supported.
 */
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
    uint32_t mediaKeySystemLen = 0u;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_CreateDecrypterInstance");
    if (mediaKeySystem == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid input param, mediaKeySystem = NULL"));
    }
    else if (0u == (mediaKeySystemLen = strlen((const char *)mediaKeySystem)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid input param, mediaKeySystemLen = 0"));
    }
    else if ((initData == NULL) || (initDataLen == 0u))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid input param, initData = %p, initDataLen = %u", initData, initDataLen));
    }
    else if ((appData == NULL) || (appDataLen == 0u))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid input param, appData = %p, appDataLen = %u", appData, appDataLen));
    }
    else if(pCdmDecrypterHandle == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid output param, pCdmDecrypterHandle = NULL"));
    }
    else
    {
        AVCU_CDM_IPC_MESSAGE * ipcMsg;

        size_t ipcMsgLen = sizeof(AVCU_CDM_IPC_MESSAGE) + AVCU_CDM_WORD_ALIGNED_SZ(mediaKeySystemLen) + AVCU_CDM_WORD_ALIGNED_SZ(initDataLen) + AVCU_CDM_WORD_ALIGNED_SZ(appDataLen);

        ipcMsg = AVCU_CDM_MEM_calloc(1U, ipcMsgLen);
        if(ipcMsg == NULL)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Unable to allocate memory for sendig IPC pmessage: %d", ipcMsgLen));
        }
        else
        {
            ipcMsg->type.msgToServer_type = AVCU_CDM_IPC_MSG_TO_SVR_CREATE_DECRYPTER_INSTANCE;
            ipcMsg->payload.createDecrypterInfo.cdmInstance = cdmInstanceHandle;

            /* Note: Init order is important. Should be same on both Client and Server */
            AVCU_CDM_IpcInitVarData(&ipcMsg->payload.createDecrypterInfo.vszMem, ipcMsgLen);
            if (AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcStoreVarData( /* mediaKeySytemBuff - first item in buffer */
                                                                   mediaKeySystem,
                                                                   mediaKeySystemLen,
                                                                   &ipcMsg->payload.createDecrypterInfo.mediaKeySytemBuff,
                                                                   &ipcMsg->payload.createDecrypterInfo.vszMem))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to store MediaKey in IPC"));
            }
            else if (AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcStoreVarData( /* initDataBuff     - second item in buffer */
                                                                        initData,
                                                                        initDataLen,
                                                                        &ipcMsg->payload.createDecrypterInfo.initDataBuff,
                                                                        &ipcMsg->payload.createDecrypterInfo.vszMem))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to store InitData in IPC"));
            }
            else if (AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcStoreVarData( /* appDataBuff      - third item in buffer */
                                                                        appData,
                                                                        appDataLen,
                                                                        &ipcMsg->payload.createDecrypterInfo.appDataBuff,
                                                                        &ipcMsg->payload.createDecrypterInfo.vszMem))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to store AppData in IPC"));
            }
            else if (AVCU_CDM_API_STATUS_OK != AVCU_CDM_Server_CreateDecrypterInstance(cdmInstanceHandle, (uint8_t *) ipcMsg, ipcMsgLen, pCdmDecrypterHandle))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to create decrypter instance, cdmInstanceHandle = %u", cdmInstanceHandle));
            }
            else
            {
                status = AVCU_CDM_API_STATUS_OK;
            }

            if(NULL != ipcMsg)
            {
                AVCU_CDM_MEM_free(ipcMsg);
                ipcMsg = NULL;
            }
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

/**
 * @brief Generate a key request.
 *
 * CDM Decrypter shall request the Key system for a license using the Key Ids in the initData.
 *
 * @param[in] ui8LDL              - Limited Duration License - whether the license request is limitted or standard
 * @param[in] cdmDecrypterHandle  - CDM decrypter handle - Session/Decrypter handle for specific initData
 * @param[in] sessionCallback     - A callback from CDM once it generates the Key Request and it handles
 *                                  KeyMessage, KeyReady and KeyError events
 *  @param[in] initData - Initialization data consists of container-specific data used for Key Request generation
 *  @param[in] initDataLen - Size of the initialization data
 *  @param[in] appData - Carries application-specific data with the Key Request
 *  @param[in] appDataLen - Size of the app data
 *  @retval #PLAYER_API_STATUS_OK returned
 * @retval #PLAYER_API_STATUS_NOT_IMPLEMENTED
 * @retval #PLAYER_API_STATUS_FAILURE on a failure.
 */
SYSTEM_STATUS AVCU_CDM_API_GenerateKey(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                       uint8_t ui8LDL,
                                       const void *userData,
                                       AVCU_CDM_API_SessionCallback sessionCallback)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
#ifdef FEATURE_DASH_WIDEVINE_DRM
    int cdm_api_mutex_locked = 0;
#endif

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_GenerateKey");

    if (sessionCallback == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid input param, sessionCallback = NULL"));
    }
    else
    {
#ifdef FEATURE_DASH_WIDEVINE_DRM
        if ( AVCU_COMMON_MutexLock(&g_cdm_api_mutex) == AVCU_API_STATUS_OK )
            cdm_api_mutex_locked = 1;
#endif

        if (!SYSTEM_STATUS_IS_OK(status = AVCU_CDM_Server_GenerateKeyNonIpc(cdmDecrypterHandle, userData, sessionCallback)))
        {
            AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Server_GenerateKeyNonIpc() failed, status = %08x", status));
        }

#ifdef FEATURE_DASH_WIDEVINE_DRM
        if (cdm_api_mutex_locked == 1 )
            AVCU_COMMON_MutexUnlock(&g_cdm_api_mutex);
#endif

    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

/**
 * @brief Download key request.
 *
 * CDM Decrypter shall download the Key for a given URI.
 *
 * @param[in] cdmDecrypterHandle  - CDM decrypter handle - Session/Decrypter handle for specific initData
 * @param[in] sessionCallback     - A callback from CDM once it generates the Download Key Request and it handles
 *                                  KeyMessage, KeyReady and KeyError events
 * @retval #PLAYER_API_STATUS_OK returned
 * @retval #PLAYER_API_STATUS_NOT_IMPLEMENTED
 * @retval #PLAYER_API_STATUS_FAILURE on a failure.
 */
SYSTEM_STATUS AVCU_CDM_API_DownloadKey(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                       const void *userData,
                                       AVCU_CDM_API_SessionCallback sessionCallback,
                                       const uint8_t* keyUri)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_DownloadKey");

    if (sessionCallback == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid input param, sessionCallback = NULL"));
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(status = AVCU_CDM_Server_DownloadKeyNonIpc(cdmDecrypterHandle, userData, sessionCallback, keyUri)))
        {
            AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_API_DownloadKey() failed, status = %08x", status));
        }


    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS AVCU_CDM_API_UpdateServiceCert( AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                              AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                             AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo,
                                             uint32_t httpCode)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS stat = AVCU_API_STATUS_FAILURE;
    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_UpdateServiceCert");
#ifdef FEATURE_DASH_WIDEVINE_DRM
    int cdm_api_mutex_locked = 0;
#endif
    int rv = -1;
    char *service_cert_file_path = NULL;
    char *service_cert_dir_path = NULL;
    FILE *fp = NULL;
    AVCU_CDM_DIAG_LOG_PARAMS(("CAPI: AVCU_CDM_API_UpdateServiceCert(): CdmDecrypterHandle: 0x%x, serviceCertificateDataLen=: %d, serviceCertificateData: \"%.10s\"",
                                    cdmDecrypterHandle, serviceCertificateInfo->serviceCertificateData.size,  serviceCertificateInfo->serviceCertificateData.pData));
    if((cdmDecrypterHandle == 0U) || (MESSAGE_BUFFER_LENGTH < serviceCertificateInfo->serviceCertificateData.size ) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid arguments"));
    }
    else
    {
#ifdef FEATURE_DASH_WIDEVINE_DRM
        if ( AVCU_COMMON_MutexLock(&g_cdm_api_mutex) == AVCU_API_STATUS_OK )
            cdm_api_mutex_locked = 1;
#endif
        if (!SYSTEM_STATUS_IS_OK(status = AVCU_CDM_Server_UpdateServiceCert(
                                            cdmInstanceHandle,
                                            cdmDecrypterHandle,
                                            serviceCertificateInfo,
                                            httpCode)))
        {
            AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Server_UpdateServiceCert() failed, status = %08x", status));
        }
        else
        {
#ifdef FEATURE_DASH_WIDEVINE_DRM
            stat = AVCU_CONFIG_GetServiceCertDirPath(&service_cert_dir_path);
            AVCU_CDM_DIAG_LOG_INFO(("AVCU_CONFIG_GetServiceCertDirPath() stat = %d", stat));
            if(stat == AVCU_API_STATUS_OK)
            {
                rv= mkdir(service_cert_dir_path,0777);
                if((rv == -1) && (errno != EEXIST))
                {
                    stat = AVCU_API_STATUS_FAILURE;
                    AVCU_CDM_DIAG_LOG_INFO(("mkdir errono = [%s]",  strerror(errno)));
                }
            }
            if(stat == AVCU_API_STATUS_OK)
            {
                stat = AVCU_CONFIG_GetServiceCertFilePath(&service_cert_file_path);
                AVCU_CDM_DIAG_LOG_INFO(("AVCU_CONFIG_GetServiceCertFilePath() stat = %08x", stat));
                if(stat == AVCU_API_STATUS_OK)
                {
                    fp = fopen( service_cert_file_path , "w" );
                }
                if(fp != NULL)
                {
                    rv = fwrite((const void *)(serviceCertificateInfo->serviceCertificateData.pData) ,
                                    1 , serviceCertificateInfo->serviceCertificateData.size, fp );
                    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Server_UpdateServiceCert() fwrite, stat = %08x", rv));
                    rv = fclose(fp);
                    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Server_UpdateServiceCert() fclose, stat = %08x", rv));
                }
           }
#endif
        }
#ifdef FEATURE_DASH_WIDEVINE_DRM
        if (cdm_api_mutex_locked == 1 )
            AVCU_COMMON_MutexUnlock(&g_cdm_api_mutex);
#endif
    }
    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;

}


SYSTEM_STATUS AVCU_CDM_API_SetServiceCert(
                                          AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                          AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                          AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
#ifdef FEATURE_DASH_WIDEVINE_DRM
    int cdm_api_mutex_locked = 0;
#endif
    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_SetServiceCert");
    AVCU_CDM_DIAG_LOG_PARAMS(("CAPI: AVCU_CDM_API_SetServiceCert(): CdmDecrypterHandle: 0x%x, serviceCertificateDataLen=: %d, serviceCertificateData: \"%.10s\"",
                                    cdmDecrypterHandle, serviceCertificateInfo->serviceCertificateData.size,  serviceCertificateInfo->serviceCertificateData.pData));
    if((cdmDecrypterHandle == 0U) || (MESSAGE_BUFFER_LENGTH < serviceCertificateInfo->serviceCertificateData.size ) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid arguments"));
    }
    else
    {
#ifdef FEATURE_DASH_WIDEVINE_DRM
        if ( AVCU_COMMON_MutexLock(&g_cdm_api_mutex) == AVCU_API_STATUS_OK )
            cdm_api_mutex_locked = 1;
#endif
        if (!SYSTEM_STATUS_IS_OK(status = AVCU_CDM_Server_SetServiceCert(cdmInstanceHandle,cdmDecrypterHandle,serviceCertificateInfo)))
        {
            AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Server_SetServiceCert() failed, status = %08x", status));
        }
#ifdef FEATURE_DASH_WIDEVINE_DRM
        if (cdm_api_mutex_locked == 1 )
            AVCU_COMMON_MutexUnlock(&g_cdm_api_mutex);
#endif
    }
    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;

}

/**
 * @brief Update the povisioning response received as a response to the provisioning request.
 *
 * @param[in] cdmDecrypterHandle  - CDM decrypter handle - Session/Decrypter handle for specific initData
 * @param[in] userData            - User Data
 * @param[in] provisionResponseData - Provisioning Response data to be used by CDM for acquring license challenge
 * @param[in] sessionCallback     - A callback from CDM once it generates the Key Request and it handles
 *                                  KeyMessage, KeyReady and KeyError events
 * @param[in] responseDataLen - Size of the response data
 * @retval #AVCU_CDM_API_STATUS_OK returned
 * @retval #AVCU_CDM_API_STATUS_ERROR on a failure.
 */
SYSTEM_STATUS AVCU_CDM_API_ProvisionResponseUpdate(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                          const void *userData,
                                          AVCU_CDM_API_SessionCallback sessionCallback,
                                          const uint8_t *provisionResponseData,
                                          uint32_t    provisionResponseDataLen)
{
    SYSTEM_STATUS           status = AVCU_CDM_API_STATUS_ERROR;
#ifdef FEATURE_DASH_WIDEVINE_DRM
    int cdm_api_mutex_locked = 0;
#endif

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_ProvisionResponseUpdate");

    AVCU_CDM_DIAG_LOG_PARAMS(("CAPI: AVCU_CDM_API_ProvisionResponseUpdate(): CdmDecrypterHandle: 0x%x, provisionResponseData: 0x%x, provisionResponseDataLen=: %d, provisionResponseData: \"%.10s\"",
                                cdmDecrypterHandle, provisionResponseData, provisionResponseDataLen, (char *) provisionResponseData));

    if((cdmDecrypterHandle == 0U) || (sessionCallback==NULL) || (MESSAGE_BUFFER_LENGTH < provisionResponseDataLen ) || (provisionResponseData == NULL) || (provisionResponseDataLen == 0U))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid arguments"));
    }
    else
    {
#ifdef FEATURE_DASH_WIDEVINE_DRM
        if ( AVCU_COMMON_MutexLock(&g_cdm_api_mutex) == AVCU_API_STATUS_OK )
            cdm_api_mutex_locked = 1;
#endif

        if (!SYSTEM_STATUS_IS_OK(status = AVCU_CDM_Server_ProvisionResponseUpdateNonIpc(cdmDecrypterHandle,userData,sessionCallback,provisionResponseData,provisionResponseDataLen)))
        {
            AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Server_ProvisionResponseUpdateNonIpc() failed, status = %08x", status));
        }

#ifdef FEATURE_DASH_WIDEVINE_DRM
        if (cdm_api_mutex_locked == 1 )
            AVCU_COMMON_MutexUnlock(&g_cdm_api_mutex);
#endif

    }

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
    AVCU_CDM_IPC_MESSAGE *pmessage = NULL;
#ifdef FEATURE_DASH_WIDEVINE_DRM
    int cdm_api_mutex_locked = 0;
#endif

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_MediaKeyUpdate");

    AVCU_CDM_DIAG_LOG_PARAMS(("CAPI: AVCU_CDM_API_MediaKeyUpdate(): CdmDecrypterHandle: 0x%x, licenseResponseData: 0x%x, responseDataLen=: %d, licenseData: \"%.10s\"",
                                cdmDecrypterHandle, licenseResponseData, responseDataLen, (char *) licenseResponseData));

    /* If responseDataLen and licenseResponseData are invalid, the CDM should be updated for license acquisition error */
    if((cdmDecrypterHandle == 0U) || (sessionCallback==NULL) || (MESSAGE_BUFFER_LENGTH < responseDataLen ) || (licenseResponseData == NULL) || (responseDataLen == 0U))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid arguments"));
    }
    else
    {
#ifdef FEATURE_DASH_WIDEVINE_DRM
        if ( AVCU_COMMON_MutexLock(&g_cdm_api_mutex) == AVCU_API_STATUS_OK )
            cdm_api_mutex_locked = 1;
#endif

        if (!SYSTEM_STATUS_IS_OK(status = AVCU_CDM_Server_MediaKeyUpdateNonIpc(cdmDecrypterHandle,userData,sessionCallback,licenseResponseData,responseDataLen)))
        {
            AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Server_MediaKeyUpdateNonIpc() failed, status = %08x", status));
        }

#ifdef FEATURE_DASH_WIDEVINE_DRM
        if (cdm_api_mutex_locked == 1 )
            AVCU_COMMON_MutexUnlock(&g_cdm_api_mutex);
#endif

    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_API_MediaKeyRemove(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
        const void *userData,
        AVCU_CDM_API_SessionCallback sessionCallback)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
#ifdef FEATURE_DASH_WIDEVINE_DRM
    int cdm_api_mutex_locked = 0;
#endif

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_MediaKeyRemove");

#ifdef FEATURE_DASH_WIDEVINE_DRM
    if ( AVCU_COMMON_MutexLock(&g_cdm_api_mutex) == AVCU_API_STATUS_OK )
        cdm_api_mutex_locked = 1;
#endif

    if (!SYSTEM_STATUS_IS_OK(status = AVCU_CDM_Server_MediaKeyRemoveNonIpc(cdmDecrypterHandle)))
    {
        AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Server_MediaKeyRemoveNonIpc() failed, status = %08x", status));
    }

#ifdef FEATURE_DASH_WIDEVINE_DRM
    if (cdm_api_mutex_locked == 1 )
        AVCU_COMMON_MutexUnlock(&g_cdm_api_mutex);
#endif

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_API_MediaKeyClose(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
#ifdef FEATURE_DASH_WIDEVINE_DRM
    int cdm_api_mutex_locked = 0;
#endif

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_MediaKeyClose");

#ifdef FEATURE_DASH_WIDEVINE_DRM
    if ( AVCU_COMMON_MutexLock(&g_cdm_api_mutex) == AVCU_API_STATUS_OK )
        cdm_api_mutex_locked = 1;
#endif

    if (!SYSTEM_STATUS_IS_OK(status = AVCU_CDM_Server_MediaKeyCloseNonIpc(cdmDecrypterHandle)))
    {
        AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_Server_MediaKeyClose() failed, status = %08x", status));
    }

#ifdef FEATURE_DASH_WIDEVINE_DRM
    if (cdm_api_mutex_locked == 1 )
        AVCU_COMMON_MutexUnlock(&g_cdm_api_mutex);
#endif

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

/** @brief Update the decrypter with device instance for the given decrypter handle
 *  @param[in]  cdmDecrypterHandle - CDM decrypter handle
 *  @param[in]  deviceInstance     - Contigous memory device instance
 *  @retval #AVCU_CDM_API_STATUS_OK if Update the decrypter successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if failed
 */
SYSTEM_STATUS AVCU_CDM_API_UpdateDecrypterDeviceInstance(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                                         uint32_t                      deviceInstance)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_UpdateDecrypter");

    if(!SYSTEM_STATUS_IS_OK(status = AVCU_CDM_Server_UpdateDecrypterDeviceInstance(cdmDecrypterHandle, deviceInstance)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_Server_UpdateDecrypterDeviceInstance() failed, status = %08x", status));
    }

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
    SYSTEM_STATUS status;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_SessionDecrypt");

    if (!SYSTEM_STATUS_IS_OK(status = AVCU_CDM_Server_SessionDecrypt(cdmDecrypterHandle,
                                                                     sectionInfoFlag,
                                                                     buffer,
                                                                     bufferLen,
                                                                     keyId,
                                                                     keyIdLen,
                                                                     iv)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_Server_SessionDecrypt() failed, status = %x", status));
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_API_SessionGetDecryptionParams(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                                      AVCU_CDM_API_SESSION_DECRYPTION_PARAMS * decryption_params)
{
    SYSTEM_STATUS status;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_SessionDecrypt");

    if (!SYSTEM_STATUS_IS_OK(status = AVCU_CDM_Server_SessionGetDecryptionParams(cdmDecrypterHandle,
                                                                                 decryption_params)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_Server_SessionGetDecryptionParams() failed, status = %x", status));
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

/**
 * @brief Close CDM leftover for the context.
 * As OEM Crypto session is part of CDM and should not expose to AVCU session,
 * so OEM crypto session close call is kept in this function.
 * In future, what ever CDM cleanup needed for a context can be added here
 *
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS AVCU_CDM_API_CleanUpCDMLeftOver (void)
{
    return AVCU_CDM_SERVER_INTERNAL_CloseOEMCryptoSession();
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
SYSTEM_STATUS AVCU_CDM_API_CopyClearBuffer (
                    uint32_t stream_type, const uint8_t *InBuffer, size_t buffer_size, void *OutBuffer)
{
    return AVCU_CDM_SERVER_INTERNAL_CopyClearBuffer(stream_type, InBuffer, buffer_size, OutBuffer);
}

/* init DIAG segments */
static SYSTEM_STATUS initDiagSegments(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    /* For cleanup if initialisation fails */
    enum
    {
        DONE_INIT_DIAG,
        DONE_INIT_TRACESEG
    };
    uint32_t done_init_bmask = 0;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("initDiagSegments");

    /* Set gAvcuCdmSegmentId to 0, so that "???" is printed on logs if DIAG_Init fails */
    gAvcuCdmSegmentId = 0;

    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        DIAG_LOG_Init(),
        done_init_bmask, DONE_INIT_DIAG,
        ("DIAG_LOG_Init failed, status = 0x%x", status) );

    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        DIAG_LOG_RegisterTraceSegment(
            AVCU_CDM_DIAG_NAME, strlen(AVCU_CDM_DIAG_NAME),
                                NULL /* Irrelevant an RPC table */, &gAvcuCdmSegmentId),
        done_init_bmask, DONE_INIT_TRACESEG,
        ("failed to register AVCU CDM trace segment, status = 0x%x", status) );

    if( !SYSTEM_STATUS_IS_OK(status) )
    {
        /* Cleanup on initialisation failure */
        TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_TRACESEG,
            DIAG_LOG_UnregisterTraceSegment(gAvcuCdmSegmentId) );

        TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_DIAG,
            DIAG_LOG_Term() );

        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        status = AVCU_CDM_API_STATUS_OK;
    }

    return status;
}


/* term DIAG segments */
static SYSTEM_STATUS termDiagSegments(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    /* for storing which termination routines failed, 0 means nothing failed */
    enum
    {
        ERR_TERM_TRACESEG,
        ERR_TERM_DIAG
    };
    uint32_t err_term_bmask = 0;

    DIAG_DECLARE_FUNCTION("termDiagSegments");

    EXECFN_SETFAILBIT_REPORT_ERR(status,
        DIAG_LOG_UnregisterTraceSegment(gAvcuCdmSegmentId),
        err_term_bmask, ERR_TERM_TRACESEG,
        ("DIAG_LOG_UnregisterTraceSegment failed with status = 0x%x", status) );

    EXECFN_SETFAILBIT_REPORT_ERR(status,
        DIAG_LOG_Term(),
        err_term_bmask, ERR_TERM_DIAG,
        ("DIAG_LOG_Term failed with status = 0x%x", status) );

    if(err_term_bmask)
    {
        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        status = AVCU_CDM_API_STATUS_OK;
    }

    return status;
}

