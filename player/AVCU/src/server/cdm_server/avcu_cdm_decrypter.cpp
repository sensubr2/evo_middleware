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

/* project include files */
#include "avcu_cdm_decrypter.hpp"


#ifdef FEATURE_DASH_WIDEVINE_DRM
#include "avcu_cdm_widevine.hpp"
#endif

extern "C" {
#include "diag_log.h"
#include "memman_api.h"
#include "systemconfig.h"
#include "systemstring.h"

#include <string.h>
#include "avcu_cdm_config.h"
#include "avcu_cdm_server_ipc.h"
#include "avcu_cdm_api.h"
#include "avcu_cdm_common.h"
#include "avcu_cdm_keytable.h"
#include "vgc_drm.h"
#include "vgc_drm_hardening.h"
#include "avcu_cdm_mem.h"
#include "avcu_ipc_common.h"
#include "apicagen.h"
#include "vg_dsam.h"

#ifdef FEATURE_NETFLIX_PLAYREADY_DRM
#include <stdio.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include "cdmi_imp.h"
#include <stdlib.h>
#endif

/** AVCU CDM Server segment ID for DIAG */
extern  uint32_t                gAvcuCdmSegmentId;

#define AVCU_CDM_DIAG_SEG_ID    gAvcuCdmSegmentId

#define AVCU_CDM_CONTENT_PARAMS_VERSION 1U

/* TODO: Netflix use only one CDM instance. If it use more than one,
 * the eblow two global variables has to be removed */
#ifdef FEATURE_NETFLIX_PLAYREADY_DRM
static DRM_APP_CONTEXT *gm_poAppContext = NULL;
static DRM_CONST_STRING    m_dstrCDMDrmStoreName;
extern DRM_CONST_STRING g_dstrDrmPath;
DRM_APP_CONTEXT* AVCU_UTIL_DRM_GetAppContext ( void)
{
    return gm_poAppContext;
}
#endif
}

using namespace CDMCPP;

extern SYSTEM_STATUS getPlayReadyDrmDirectory(char *drm_directory, uint32_t drm_directory_maxlen);
extern SYSTEM_STATUS createPlayReadyDrmDirectory(const char *drm_directory, AVCU_CDM_PathAccessMode drm_dir_access_mode);
extern SYSTEM_STATUS getPlayReadyDrmStoragePath(char *storage_path, uint32_t storage_path_maxlen);
extern CdmInstance * g_cdm_instance_handle[MAX_NUMBER_OF_CDM_INSTANCES];
static SYSTEM_STATUS fillContentParams(VGC_DRM_HARDENING_CONTENT_PARAMS *content_params,
                                                                uint32_t version,
                                                                uint32_t src_device_instance,
                                                                uint32_t dest_device_instance);

static SYSTEM_STATUS getMediaKeySystemType(const SYSTEMSTRING_Handle mediaKeySystemHandle, CdmMediaKeySystemType *pMediaKeySystemType);

static SYSTEM_STATUS fillContentParams(VGC_DRM_HARDENING_CONTENT_PARAMS *content_params,
                                                                uint32_t version,
                                                                uint32_t src_device_instance,
                                                                uint32_t dest_device_instance)
{
    content_params->version = version;
    content_params->src_device_instance = src_device_instance;
    content_params->dest_device_instance = dest_device_instance;

    return AVCU_CDM_API_STATUS_OK;
}
/* getMediaKeySystemType map the media key system (SYSTEMSTRING_Handle type) into CdmMediaKeySystemType Enum */
static SYSTEM_STATUS getMediaKeySystemType(const SYSTEMSTRING_Handle mediaKeySystemHandle, CdmMediaKeySystemType *pMediaKeySystemType)
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_ERROR;
    uint8_t mediaKeySystemName[AVCU_CDM_MAX_NAME_LEN] = {0U};
    uint32_t mediaKeySystemLen = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("getMediaKeySystemType");

    if((mediaKeySystemHandle == SYSTEMSTRING_NULL_HANDLE) || (pMediaKeySystemType == NULL))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("mediaKeySystemHandle(0x%x) pMediaKeySystemType(0x%x) invalid", mediaKeySystemHandle, pMediaKeySystemType));
    }
    /* Check if media key system is supported */
    else if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_GetBytes(mediaKeySystemHandle,
                                                              SYSTEMSTRING_ENCODING_ISO_8859_1,
                                                              AVCU_CDM_MAX_NAME_LEN,
                                                              &mediaKeySystemLen,
                                                              mediaKeySystemName))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("mediaKeySystemHandle(0x%x) invalid", mediaKeySystemHandle));
    }
    else if ((strlen(MEDIA_KEY_SYSTEM_CLEARKEY_NAME) == mediaKeySystemLen) &&
             (0 == strncmp((const char*)mediaKeySystemName, MEDIA_KEY_SYSTEM_CLEARKEY_NAME, mediaKeySystemLen)))
    {
        status = AVCU_CDM_API_STATUS_OK;
        *pMediaKeySystemType = CdmMediaKeySystemType_ClearKey;
    }
    else if ((strlen(MEDIA_KEY_SYSTEM_PLAYREADY_NAME) == mediaKeySystemLen) &&
             (0 == strncmp((const char*)mediaKeySystemName, MEDIA_KEY_SYSTEM_PLAYREADY_NAME, mediaKeySystemLen)))
    {
        status = AVCU_CDM_API_STATUS_OK;
        *pMediaKeySystemType = CdmMediaKeySystemType_PlayReady;
    }
    else if ((strlen(MEDIA_KEY_SYSTEM_VGCDRM_NAME) == mediaKeySystemLen) &&
             (0 == strncmp((const char*)mediaKeySystemName, MEDIA_KEY_SYSTEM_VGCDRM_NAME, mediaKeySystemLen)))
    {
        status = AVCU_CDM_API_STATUS_OK;
        *pMediaKeySystemType = CdmMediaKeySystemType_VGCDRM;
    }
    else if ((strlen(MEDIA_KEY_SYSTEM_NETFLIX_PLAYREADY_NAME) == mediaKeySystemLen) &&
             (0 == strncmp((const char*)mediaKeySystemName, MEDIA_KEY_SYSTEM_NETFLIX_PLAYREADY_NAME, mediaKeySystemLen)))
    {
        status = AVCU_CDM_API_STATUS_OK;
        *pMediaKeySystemType = CdmMediaKeySystemType_Netflix_PlayReady;
    }
    else if ((strlen(MEDIA_KEY_SYSTEM_WIDEVINE_NAME) == mediaKeySystemLen) &&
             (0 == strncmp((const char*)mediaKeySystemName, MEDIA_KEY_SYSTEM_WIDEVINE_NAME, mediaKeySystemLen)))
    {
        status = AVCU_CDM_API_STATUS_OK;
        *pMediaKeySystemType = CdmMediaKeySystemType_WideVine;
    }
    else
    {
        AVCU_CDM_DIAG_LOG_ERROR(("mediaKeySystemName(%s) unknown", mediaKeySystemName));
    }

    if ((status != AVCU_CDM_API_STATUS_OK) && (pMediaKeySystemType))
    {
        *pMediaKeySystemType = CdmMediaKeySystemType_Invalid;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

static SYSTEM_STATUS mapVgcDrmService(const CdmMediaKeySystemType mediaKeySystemType, VGC_DRM_HARDENING_SERVICE *pVgcDrmService)
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("mapVgcDrmService");

    if(pVgcDrmService != NULL)
    {
        switch(mediaKeySystemType)
        {
            case CdmMediaKeySystemType_ClearKey:
                *pVgcDrmService = VGC_DRM_HRDN_SERVICE_CLEARKEY;
                break;
            case CdmMediaKeySystemType_PlayReady:
                *pVgcDrmService = VGC_DRM_HRDN_SERVICE_PLAYREADY;
                break;
            default:
                *pVgcDrmService = VGC_DRM_HRDN_SERVICE_INVALID;
                break;
        }
    }
    else
    {
        AVCU_CDM_DIAG_LOG_ERROR(("pVgcDrmService is NULL"));
        status = AVCU_CDM_API_STATUS_ERROR;
    }
    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

CdmInstance::CdmInstance(uint32_t avcuSessionHandle, CdmInstanceCallback cb, void *cbPrivData, AVCU_API_SESSION_TYPE avcuSessionType)
{
    uint32_t index = 0U;
    m_cdmDecrypterFactoryInstance = NULL;
    m_cdmDecrypterSessionCount = 0U;
    m_mediaKeySystemType = CdmMediaKeySystemType_Invalid;
    m_cdmVgcDrmObjectState = cdmVgcDrmObjectState_Undef;
    m_vgcDrmObject = VGC_DRM_INVALID_OBJECT_HANDLE;
    m_cdmKeyTable = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    m_cdmInstanceCb = cb;
    m_cdmInstanceCbPrivData = cbPrivData;
    m_avcuSessionHandle = avcuSessionHandle;
    m_vgcNumKeysSet = 0U;
    m_decryptionTimestamp = 0U;
    m_DrmPlatformInitialized = false;
    m_avcuSessionType = avcuSessionType;
    m_cacheFsAccessor = NULL;
    m_cacheDirHandle = SYSTEMLOCATOR_ILLEGAL_HANDLE;
#ifdef FEATURE_NETFLIX_PLAYREADY_DRM
    m_poAppContext = NULL;
    m_pbOpaqueBuffer = NULL;
    m_pbRevocationBuffer = NULL;
    m_drmStoragePath = NULL;
    m_dstrCDMDrmStoreName.pwszString = NULL;
    g_dstrDrmPath.pwszString = NULL;
#endif

    for(index = 0U; index < MAX_CDM_DECRYPTER_SESSION; index++)
    {
        m_cdmDecrypterSessionObj[index] = 0U;
    }
}

SYSTEM_STATUS CdmInstance::CreateCdmDecrypterInstance()
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmInstance::CreateCdmDecrypterInstance");

    m_cdmDecrypterFactoryInstance = (CdmDecrypterFactory *)CdmDecrypterFactory::GetCdmDecrypterFactoryInstance();

    if(m_cdmDecrypterFactoryInstance == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("GetCdmDecrypterFactoryInstance failed...\n"));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("cdmDecrypterFactoryInstance = 0x%x \n",m_cdmDecrypterFactoryInstance));
        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CdmInstance::CreateVgcDrmObject()
{
    SYSTEM_STATUS return_status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS call_status;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmInstance::CreateVgcDrmObject");

    if(cdmVgcDrmObjectState_Undef != m_cdmVgcDrmObjectState)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("VGC DRM Hardening object can be created only once, m_cdmVgcDrmObjectState (%d)", m_cdmVgcDrmObjectState));
    }
#ifndef DISABLE_VGC_HARDENNG
    else if(VGC_DRM_STATUS_OK != (call_status = VGC_DRM_HARDENING_CreateObject(&m_vgcDrmObject)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_HARDENING_CreateObject failed, call_status (0x%X)", call_status));
    }
#endif
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("VGC DRM Hardening object created"));

        m_cdmVgcDrmObjectState = cdmVgcDrmObjectState_Created;
        return_status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(return_status);
    return return_status;
}

SYSTEM_STATUS CdmInstance::DestroyVgcDrmObject()
{
    SYSTEM_STATUS return_status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS call_status;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmInstance::DestroyVgcDrmObject");

#ifdef FEATURE_NETFLIX_PLAYREADY_DRM
    if (cdmVgcDrmObjectState_Prepared == m_cdmVgcDrmObjectState)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("PlayReadyDRMUninitialize_Netflix Called"));

        PlayReadyDRMUninitialize_Netflix ();

        if(DRM_SUCCESS != Drm_Platform_Uninitialize())
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Drm_Platform_Uninitialize failed"));
        }
        else
        {
            AVCU_CDM_DIAG_LOG_INFO(("Drm_Platform_Uninitialize succeed"));
        }
    }
#endif /* FEATURE_NETFLIX_PLAYREADY_DRM */

#ifndef DISABLE_VGC_HARDENNG
    /* moved down, because drm object is required during Drm_Platform_Uninitialize() */
    if(VGC_DRM_INVALID_OBJECT_HANDLE == m_vgcDrmObject)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("VGC DRM Hardening object does not exist"));
    }
    else if(VGC_DRM_STATUS_OK == (call_status = VGC_DRM_HARDENING_DestroyObject(m_vgcDrmObject)))
    {
        AVCU_CDM_DIAG_LOG_INFO(("VGC DRM Hardening object destroyed"));
        return_status = AVCU_CDM_API_STATUS_OK;
    }
    else
    {
        AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_HARDENING_DestroyObject failed, call_status (0x%X)", call_status));
    }
#else
    return_status = AVCU_CDM_API_STATUS_OK;
#endif

    m_mediaKeySystemType = CdmMediaKeySystemType_Invalid;
    m_cdmVgcDrmObjectState = cdmVgcDrmObjectState_Undef;
    m_vgcDrmObject = VGC_DRM_INVALID_OBJECT_HANDLE;

    AVCU_CDM_DIAG_LOG_FN_EXIT(return_status);
    return return_status;
}

SYSTEM_STATUS CdmInstance::SetAvcuSessionHandle(uint32_t avcuSessionHandle)
{
    SYSTEM_STATUS return_status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS call_status;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmInstance::SetAvcuSessionHandle");

    m_avcuSessionHandle = avcuSessionHandle;

#ifndef DISABLE_VGC_HARDENNG
    if(avcuSessionHandle == AVCU_API_SESSION_HANDLE_ILLEGAL)
    {
        AVCU_CDM_DIAG_LOG_INFO(("Reset AVCU Session into AVCU_API_SESSION_HANDLE_ILLEGAL"));
        /* Setting VGC DRM content properties not required here */
        return_status = AVCU_CDM_API_STATUS_OK;
    }
    else if(AVCU_CDM_API_STATUS_OK != (call_status = SetVgcDrmContentProperties(m_vgcDrmObject)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("SetVgcDrmContentProperties failed, call_status (0x%X)", call_status));
    }
    else
#endif
    {
        AVCU_CDM_DIAG_LOG_INFO(("Set AVCU Session successfully"));
        return_status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(return_status);
    return return_status;
}
 SYSTEM_STATUS CdmInstance::SetSessionCallback( void *cbPrivData,
                                       AVCU_CDM_API_SessionCallback sessionCallback)
{
    m_sessionCallback = sessionCallback;
    m_sessionCbPrivData = cbPrivData;
    return AVCU_CDM_API_STATUS_OK;
}

void CdmInstance::GetSessionCallback( AVCU_CDM_API_SessionCallback *sessionCallback)
{
    *sessionCallback = m_sessionCallback;
}
void CdmInstance::GetSessionCallbackData( void **sessionCbPrivData)
{
    *sessionCbPrivData = m_sessionCbPrivData;
}

SYSTEM_STATUS CdmInstance::CreateKeyTable()
{
    SYSTEM_STATUS return_status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS call_status;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmInstance::CreateKeyTable");

    if(SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE != m_cdmKeyTable)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU CDM Key Table exists"));
    }
    else if(AVCU_CDM_API_STATUS_OK != (call_status = AVCU_CDM_KeyTable_Create(&m_cdmKeyTable)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_KeyTable_Create failed, call_status (0x%X)", call_status));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("AVCU CDM Key Table created"));

        return_status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(return_status);
    return return_status;
}

SYSTEM_STATUS CdmInstance::DestroyKeyTable()
{
    SYSTEM_STATUS return_status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS call_status;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmInstance::DestroyKeyTable");

    if(SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE == m_cdmKeyTable)
    {
        /* Can come here when CreateKeyTable() is not called, and CdmInstance is destroyed */
        AVCU_CDM_DIAG_LOG_WARN(("AVCU CDM Key Table does not exist"));
        return_status = AVCU_CDM_API_STATUS_OK;
    }
    else if(AVCU_CDM_API_STATUS_OK != (call_status = AVCU_CDM_KeyTable_Destroy(m_cdmKeyTable)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_KeyTable_Destroy failed, call_status (0x%X)", call_status));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("AVCU CDM Key Table destroyed"));
        return_status = AVCU_CDM_API_STATUS_OK;
    }

    /* Set it to invalid as we cannot use this key table anymore */
    m_cdmKeyTable = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

    AVCU_CDM_DIAG_LOG_FN_EXIT(return_status);
    return return_status;
}

SYSTEM_STATUS CdmInstance::InitCDMDecrypterSessionMutex()
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmInstance::InitCDMDecrypterSessionMutex");
    if ( AVCU_API_STATUS_OK != AVCU_COMMON_MutexInit(&m_cdmDecrypterSessionMutex))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("m_cdmDecrypterSessionMutex Init failed"));
        return AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        return AVCU_CDM_API_STATUS_OK;
    }
}

SYSTEM_STATUS CdmInstance::LockCDMDecrypterSessionMutex()
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmInstance::LockCDMDecrypterSessionMutex");
    if ( AVCU_API_STATUS_OK != AVCU_COMMON_MutexLock(&m_cdmDecrypterSessionMutex))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("m_cdmDecrypterSessionMutex Lock failed"));
        return AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        return AVCU_CDM_API_STATUS_OK;
    }
}

SYSTEM_STATUS CdmInstance::UnLockCDMDecrypterSessionMutex()
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmInstance::UnLockCDMDecrypterSessionMutex");
    if ( AVCU_API_STATUS_OK != AVCU_COMMON_MutexUnlock(&m_cdmDecrypterSessionMutex))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("m_cdmDecrypterSessionMutex Unlock failed"));
        return AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        return AVCU_CDM_API_STATUS_OK;
    }
}

SYSTEM_STATUS CdmInstance::DestroyCDMDecrypterSessionMutex()
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmInstance::DestroyCDMDecrypterSessionMutex");
    if ( AVCU_API_STATUS_OK != AVCU_COMMON_MutexDestroy(&m_cdmDecrypterSessionMutex))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("m_cdmDecrypterSessionMutex Destroy failed"));
        return AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        return AVCU_CDM_API_STATUS_OK;
    }
}

#ifdef FEATURE_NETFLIX_PLAYREADY_DRM
static DRM_API DRM_RESULT DRM_CALL DRM_UTL_ConvertCharArrayToDRMConstString(
   __in const DRM_CHAR  *pchData,
   __out DRM_CONST_STRING *pdstrDrmString)
{
    DRM_RESULT dr       = DRM_SUCCESS;
    DRM_WCHAR *rgwchTemp;
    DRM_SHORT sChIndex = 0;
    DRM_SHORT sSize;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("DRM_UTL_ConvertCharArrayToDRMConstString");

    ChkArg( pchData != NULL );
    ChkArg( pdstrDrmString != NULL );

    sSize = SIZEOF(DRM_WCHAR) * (strlen(pchData) + 1);
    ChkMem(rgwchTemp = (DRM_WCHAR *)AVCU_CDM_MEM_malloc(sSize));

    ZEROMEM(rgwchTemp, sSize);

    for(sChIndex = 0; sChIndex < strlen(pchData); sChIndex++)
    {
        rgwchTemp[sChIndex] = WCHAR_CAST(pchData[sChIndex]);
    }

    rgwchTemp[sChIndex] = WCHAR_CAST('\0');

    DSTR_FROM_PB(pdstrDrmString, rgwchTemp, sSize);

ErrorExit :
    return dr;
}

SYSTEM_STATUS CdmInstance::PlayReadyDRMInitialize_Netflix(void)
{
    SYSTEM_STATUS return_status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS call_status;
    DRM_RESULT dr = DRM_SUCCESS, dStatus;
    char *m_drmPath = NULL;
    int cdm_session_locked = 0;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmInstance::PlayReadyDRMInitialize_Netflix");

    if(NULL == (m_drmStoragePath = (char *)AVCU_CDM_MEM_malloc(sizeof(char) * AVCU_CDM_PLAYREADY_DRM_STORAGE_FILENAME_MAX_LEN)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Memory allocation for PlayReady DRM storage path failed"));
    }
    else if(NULL == (m_drmPath = (char *)AVCU_CDM_MEM_malloc(sizeof(char) * AVCU_CDM_PLAYREADY_DRM_STORAGE_PATH_MAX_LEN)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Memory allocation for PlayReady DRM path failed"));
    }
    else if(AVCU_CDM_API_STATUS_OK != (call_status = getPlayReadyDrmDirectory(m_drmPath, AVCU_CDM_PLAYREADY_DRM_STORAGE_FILENAME_MAX_LEN)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Retrieve PlayReady DRM storage path failed  (0x%x)", call_status));
    }
    else if(AVCU_CDM_API_STATUS_OK != (call_status = createPlayReadyDrmDirectory(m_drmPath, AVCU_CDM_PathAccessMode_Owner_ReadWriteExecute | AVCU_CDM_PathAccessMode_Group_ReadWriteExecute)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Create PlayReady DRM storage path failed  (0x%x)", call_status));
    }
    else if(memcpy(m_drmStoragePath, m_drmPath, strlen(m_drmPath)+1) == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("COPY drm directory path failed"));
    }
    else if(AVCU_CDM_API_STATUS_OK != (call_status = getPlayReadyDrmStoragePath(m_drmStoragePath, AVCU_CDM_PLAYREADY_DRM_STORAGE_FILENAME_MAX_LEN)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Retrieve PlayReady DRM storage path failed  (0x%x)", call_status));
    }
    else
    {
        int fpDRMStorage;

        ChkMem(m_pbOpaqueBuffer = (uint8_t *)AVCU_CDM_MEM_malloc(MINIMUM_APPCONTEXT_OPAQUE_BUFFER_SIZE));
        ChkMem(m_poAppContext = AVCU_CDM_MEM_malloc(SIZEOF(DRM_APP_CONTEXT)));
        ChkDR(DRM_UTL_ConvertCharArrayToDRMConstString(m_drmPath, &g_dstrDrmPath));
        g_dstrDrmPath.cchString = strlen(m_drmPath);
        ChkDR(DRM_UTL_ConvertCharArrayToDRMConstString(m_drmStoragePath, &m_dstrCDMDrmStoreName));

        // Create the DRM Storage file
        fpDRMStorage = open(m_drmStoragePath, (O_WRONLY | O_CREAT), (S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP));

        ChkBOOL(fpDRMStorage != -1, DRM_E_FAIL);
        close(fpDRMStorage);

        if ( AVCU_COMMON_MutexLock(&m_cdmDecrypterSessionMutex) == AVCU_API_STATUS_OK )
            cdm_session_locked = 1;

        // Initialize DRM app context.
        if(DRM_SUCCESS != (dStatus = Drm_Initialize((DRM_APP_CONTEXT *)m_poAppContext,
                             NULL,
                             (DRM_BYTE *)m_pbOpaqueBuffer,
                             MINIMUM_APPCONTEXT_OPAQUE_BUFFER_SIZE,
                             &m_dstrCDMDrmStoreName)))
        {

            AVCU_CDM_DIAG_LOG_ERROR(("Drm_Initialize failed (0x%X)", dStatus));
            (void)remove(m_drmStoragePath);
        }
        else
        {
            AVCU_CDM_DIAG_LOG_INFO(("Drm_Initialize succeed %d", dStatus));

            if (DRM_REVOCATION_IsRevocationSupported())
            {
                ChkMem(m_pbRevocationBuffer = (uint8_t*)AVCU_CDM_MEM_malloc(REVOCATION_BUFFER_SIZE));

                AVCU_CDM_DIAG_LOG_INFO(("Drm_Revocation_SetBuffer Enter\n"));

                ChkDR(Drm_Revocation_SetBuffer((DRM_APP_CONTEXT *)m_poAppContext,
                                               (DRM_BYTE *)m_pbRevocationBuffer,
                                               REVOCATION_BUFFER_SIZE));

                AVCU_CDM_DIAG_LOG_INFO(("Drm_Revocation_SetBuffer Exit dr = 0x%x\n", dr));

            }

            gm_poAppContext = (DRM_APP_CONTEXT *)m_poAppContext;
            return_status = AVCU_CDM_API_STATUS_OK;
        }
    }

ErrorExit:

    if (cdm_session_locked == 1 )
        AVCU_COMMON_MutexUnlock(&m_cdmDecrypterSessionMutex);

    if (DRM_FAILED(dr))
    {
        AVCU_CDM_DIAG_LOG_INFO(("Failed dr = 0x%x\n", dr));
        if (m_pbOpaqueBuffer != NULL )
        {
            AVCU_CDM_MEM_free((void *)m_pbOpaqueBuffer);
            m_pbOpaqueBuffer = NULL;
        }

        if (m_pbRevocationBuffer != NULL )
        {
            AVCU_CDM_MEM_free((void *)m_pbRevocationBuffer);
            m_pbRevocationBuffer = NULL;
        }

        if(NULL != m_dstrCDMDrmStoreName.pwszString)
        {
            AVCU_CDM_MEM_free((void *)m_dstrCDMDrmStoreName.pwszString);
            m_dstrCDMDrmStoreName.cchString = 0;
        }

        if(NULL != g_dstrDrmPath.pwszString)
        {
            AVCU_CDM_MEM_free((void *)g_dstrDrmPath.pwszString);
            g_dstrDrmPath.cchString = 0;
        }

        if(NULL != m_drmStoragePath)
        {
            (void)AVCU_CDM_MEM_free(m_drmStoragePath);
            m_drmStoragePath = NULL;
        }

    }

    if(NULL != m_drmPath)
    {
        (void)AVCU_CDM_MEM_free(m_drmPath);
        m_drmPath = NULL;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(return_status);
    return return_status;
}

void CdmInstance::PlayReadyDRMUninitialize_Netflix(void)
{
    int cdm_session_locked = 0;
    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmInstance::PlayReadyDRMUninitialize_Netflix");
    if ( AVCU_COMMON_MutexLock(&m_cdmDecrypterSessionMutex) == AVCU_API_STATUS_OK )
        cdm_session_locked = 1;

    if (m_poAppContext != NULL )
    {
        DRM_RESULT err;
        err = Drm_Reader_Commit((DRM_APP_CONTEXT *)m_poAppContext, NULL, NULL);
        if (DRM_FAILED(err))
        {
            // nothing that we can do about. Just log
            AVCU_CDM_DIAG_LOG_WARN(("Drm_Reader_Commit 0x%08lx", err));
        }

        err = Drm_StoreMgmt_CleanupStore((DRM_APP_CONTEXT *)m_poAppContext,
                DRM_STORE_CLEANUP_DELETE_EXPIRED_LICENSES |
                DRM_STORE_CLEANUP_DELETE_REMOVAL_DATE_LICENSES,
                NULL, 0, NULL);

        if(DRM_FAILED(err))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Drm_StoreMgmt_CleanupStore 0x%08lx", err));
        }

        Drm_Uninitialize((DRM_APP_CONTEXT *)m_poAppContext);

        AVCU_CDM_MEM_free(m_poAppContext);
        m_poAppContext = NULL;
        gm_poAppContext = NULL;
    }

    if (cdm_session_locked == 1 )
        AVCU_COMMON_MutexUnlock(&m_cdmDecrypterSessionMutex);

    if (m_pbOpaqueBuffer != NULL )
    {
        AVCU_CDM_MEM_free((void *)m_pbOpaqueBuffer);
        m_pbOpaqueBuffer = NULL;
    }

    if (m_pbRevocationBuffer != NULL )
    {
        AVCU_CDM_MEM_free((void *)m_pbRevocationBuffer);
        m_pbRevocationBuffer = NULL;
    }

    if(NULL != m_dstrCDMDrmStoreName.pwszString)
    {
        AVCU_CDM_MEM_free((void *)m_dstrCDMDrmStoreName.pwszString);
        m_dstrCDMDrmStoreName.cchString = 0;
    }

    if(NULL != g_dstrDrmPath.pwszString)
    {
        AVCU_CDM_MEM_free((void *)g_dstrDrmPath.pwszString);
        g_dstrDrmPath.cchString = 0;
    }

    if(NULL != m_drmStoragePath)
    {
        (void)remove(m_drmStoragePath);
        (void)AVCU_CDM_MEM_free(m_drmStoragePath);
        m_drmStoragePath = NULL;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(AVCU_CDM_API_STATUS_OK);
}

SYSTEM_STATUS CdmInstance::CDM_HandleSecureStop_Services(const uint8_t *pEventData, uint32_t eventDataLen)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE *pSessionMsg = (AVCU_CDM_IPC_MESSAGE*)pEventData;
    AVCU_CDM_IPC_MESSAGE *reply_msg = NULL;
    uint32_t ipcMsgLen = 0U;
    DRM_RESULT dStatus;
    DRM_BOOL secureStopStatus = 0;
    uint32_t miscValue = 0;
    DRM_BYTE *rawData = NULL;
    DRM_WORD rawSize = 0;
    int cdm_session_locked = 0;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CDM_HandleSecureStop_Services");

#ifdef CDM_ENABLE_SECURE_STOP

    if ( AVCU_COMMON_MutexLock(&m_cdmDecrypterSessionMutex) == AVCU_API_STATUS_OK )
        cdm_session_locked = 1;

    switch (pSessionMsg->payload.secureStopService.secureStopservicetype)
    {
        case AVCU_CDM_API_SECURE_STOP_ServiceType_DRM_TURN_SECURE_STOP:
            {
                uint32_t turnSecureStop;
                turnSecureStop = pSessionMsg->payload.secureStopService.securestopstatus;
                dStatus =  Drm_TurnSecureStop (turnSecureStop);

                if(dStatus != DRM_SUCCESS)
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("Drm_TurnSecureStop failed, call_status (0x%X)", dStatus));
                }
                else
                {
                    AVCU_CDM_DIAG_LOG_INFO(("Drm_TurnSecureStop successfully"));
                    status = AVCU_CDM_API_STATUS_OK;
                }
            }
            break;

        case AVCU_CDM_API_SECURE_STOP_ServiceType_DRM_IS_SUPPORT_SERCURE_STOP:
            secureStopStatus =  Drm_SupportSecureStop ();

            status = AVCU_CDM_API_STATUS_OK;
            AVCU_CDM_DIAG_LOG_INFO(("Drm_SupportSecureStop %d", secureStopStatus));
            miscValue = secureStopStatus;
            break;

        case AVCU_CDM_API_SECURE_STOP_ServiceType_DRM_RESET_SECURE_STOPS:
            secureStopStatus =  Drm_SupportSecureStop ();
            if (secureStopStatus == TRUE && m_poAppContext != NULL )
            {
                DRM_WORD numdeleted = 0;
                dStatus =  Drm_ResetSecureStops ((DRM_APP_CONTEXT *)m_poAppContext, &numdeleted);

                if(dStatus != DRM_SUCCESS)
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("Drm_ResetSecureStops failed, call_status (0x%X)", dStatus));
                }
                else
                {
                    AVCU_CDM_DIAG_LOG_INFO(("Drm_ResetSecureStops successfully"));
                    miscValue = numdeleted;
                    status = AVCU_CDM_API_STATUS_OK;
                }
            }
            else
            {
                status = AVCU_CDM_API_STATUS_OK;
            }
            break;

        case AVCU_CDM_API_SECURE_STOP_ServiceType_DRM_COMMIT_SECURE_STOP:
            secureStopStatus =  Drm_SupportSecureStop ();
            if (secureStopStatus == TRUE )
            {
                if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcExtractVarData(&pSessionMsg->payload.secureStopService.sessionIDBuff, &pSessionMsg->payload.secureStopService.vszMem))
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("Failed to retrieve sessionIDBuffObj from IPC"));
                }
                else if (pSessionMsg->payload.secureStopService.sessionIDBuff.pBuf != NULL )
                {
                    DRM_BYTE sessionIds[TEE_SESSION_ID_LEN];
                    memcpy (sessionIds, pSessionMsg->payload.secureStopService.sessionIDBuff.pBuf, pSessionMsg->payload.secureStopService.sessionIDBuff.szData );
                    dStatus =  Drm_CommitSecureStop ((DRM_APP_CONTEXT *)m_poAppContext, (DRM_BYTE *)pSessionMsg->payload.secureStopService.sessionIDBuff.pBuf);

                    miscValue = (uint32_t) dStatus;
                    if(dStatus != DRM_SUCCESS)
                    {
                        AVCU_CDM_DIAG_LOG_ERROR(("Drm_CommitSecureStop failed, call_status (0x%X)", dStatus));
                    }
                    else
                    {
                        AVCU_CDM_DIAG_LOG_INFO(("Drm_CommitSecureStop successfully"));
                        status = AVCU_CDM_API_STATUS_OK;
                    }
                }
                else
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("Drm_CommitSecureStop SessionID is empty"));
                }
            }
            else
            {
                status = AVCU_CDM_API_STATUS_OK;
            }
            break;

        case AVCU_CDM_API_SECURE_STOP_ServiceType_DRM_GET_SECURE_STOP:
            if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcExtractVarData(&pSessionMsg->payload.secureStopService.sessionIDBuff, &pSessionMsg->payload.secureStopService.vszMem))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to retrieve sessionIDBuffObj from IPC"));
            }
            else if ( pSessionMsg->payload.secureStopService.sessionIDBuff.pBuf != NULL)
            {
                DRM_BYTE dummy;
                DRM_BYTE sessionIds[TEE_SESSION_ID_LEN];

                memcpy (sessionIds, pSessionMsg->payload.secureStopService.sessionIDBuff.pBuf, pSessionMsg->payload.secureStopService.sessionIDBuff.szData );


                dStatus =  Drm_GetSecureStop((DRM_APP_CONTEXT *)m_poAppContext, (DRM_BYTE *)pSessionMsg->payload.secureStopService.sessionIDBuff.pBuf, &dummy, &rawSize);

                if (dStatus == DRM_E_BUFFERTOOSMALL && rawSize > 0)
                {
                    rawData = (DRM_BYTE *)AVCU_CDM_MEM_malloc(rawSize);

                    if (rawData != NULL )
                    {
                        dStatus =  Drm_GetSecureStop((DRM_APP_CONTEXT *)m_poAppContext, (DRM_BYTE *)pSessionMsg->payload.secureStopService.sessionIDBuff.pBuf, rawData, &rawSize);
                        if(dStatus != DRM_SUCCESS)
                        {
                            AVCU_CDM_DIAG_LOG_ERROR(("Drm_GetSecureStop failed, call_status (0x%X)", dStatus));
                        }
                        else
                        {
                            AVCU_CDM_DIAG_LOG_INFO(("Drm_GetSecureStop successfully rawSize = %d", rawSize));
                            status = AVCU_CDM_API_STATUS_OK;
                        }
                    }
                    else
                    {
                        AVCU_CDM_DIAG_LOG_ERROR(("Drm_GetSecureStop failed, Unable allocate memory for rawdata size %d", rawSize));
                    }
                }
                else
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("Drm_GetSecureStop failed to get rawsize %d, call_status (0x%X)", rawSize, dStatus));
                }
            }
            break;

        case AVCU_CDM_API_SECURE_STOP_ServiceType_DRM_GET_SECURE_STOP_IDs:
            {
                DRM_DWORD count = 0;
                DRM_BYTE sessionIds[TEE_MAX_NUM_SECURE_STOPS][TEE_SESSION_ID_LEN];
                rawSize = TEE_MAX_NUM_SECURE_STOPS * TEE_SESSION_ID_LEN;
                rawData = (DRM_BYTE *)AVCU_CDM_MEM_malloc(rawSize);
                if (rawData != NULL )
                {
                    dStatus =  Drm_GetSecureStopIds((DRM_APP_CONTEXT *)m_poAppContext, sessionIds, &count);
                    if(dStatus != DRM_SUCCESS)
                    {
                        AVCU_CDM_DIAG_LOG_ERROR(("Drm_GetSecureStopIds failed, call_status (0x%X)", dStatus));
                    }
                    else
                    {
                        AVCU_CDM_DIAG_LOG_INFO(("Drm_GetSecureStopIds successfully"));
                        memcpy (rawData, sessionIds, rawSize );
                        miscValue = count;
                        status = AVCU_CDM_API_STATUS_OK;
                    }
                }
                else
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("Drm_GetSecureStopIds failed, Unable allocate memory for secure stop session ID size %d", rawSize));
                }
            }
            break;

        case AVCU_CDM_API_SECURE_STOP_ServiceType_DRM_GET_DRM_STORE_HASH:
            rawSize = SHA256_DIGEST_SIZE_IN_BYTES;
            rawData = (DRM_BYTE *)AVCU_CDM_MEM_malloc(rawSize);
            if (rawData != NULL )
            {
                dStatus =  Drm_GetSecureStoreHash(&m_dstrCDMDrmStoreName, rawData);
                miscValue = (uint32_t) dStatus;
                if(dStatus != DRM_SUCCESS)
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("Drm_GetSecureStoreHash failed, call_status (0x%X)", dStatus));
                }
                else
                {
                    AVCU_CDM_DIAG_LOG_INFO(("Drm_GetSecureStoreHash successfull"));
                    status = AVCU_CDM_API_STATUS_OK;
                }
            }
            else
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Drm_GetSecureStoreHash failed, Unable allocate memory for rawdata size %d", rawSize));
            }
            break;

        case AVCU_CDM_API_SECURE_STOP_ServiceType_DRM_GET_KEY_STORE_HASH:
            rawSize = SHA256_DIGEST_SIZE_IN_BYTES;
            rawData = (DRM_BYTE *)AVCU_CDM_MEM_malloc(rawSize);
            if (rawData != NULL )
            {
                dStatus =  Drm_GetKeyStoreHash(rawData);
                miscValue = (uint32_t) dStatus;
                if(dStatus != DRM_SUCCESS)
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("Drm_GetKeyStoreHash failed, call_status (0x%X)", dStatus));
                }
                else
                {
                    AVCU_CDM_DIAG_LOG_INFO(("Drm_GetKeyStoreHash successfull"));
                    status = AVCU_CDM_API_STATUS_OK;
                }
            }
            else
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Drm_GetKeyStoreHash failed, Unable allocate memory for rawdata size %d", rawSize));
            }
            break;

        case AVCU_CDM_API_SECURE_STOP_ServiceType_DRM_DELETE_DRM_STORE:
            dStatus = Drm_DeleteSecureStore(&m_dstrCDMDrmStoreName);
            miscValue = (uint32_t) dStatus;
            status = AVCU_CDM_API_STATUS_OK;
            if(dStatus != DRM_SUCCESS)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Drm_DeleteSecureStore failed, call_status (0x%X)", dStatus));
            }
            else
            {
                AVCU_CDM_DIAG_LOG_INFO(("Drm_DeleteSecureStore successfull"));
            }
            break;

        case AVCU_CDM_API_SECURE_STOP_ServiceType_DRM_DELETE_KEY_STORE:
            dStatus = Drm_DeleteKeyStore();
            miscValue = (uint32_t) dStatus;
            status = AVCU_CDM_API_STATUS_OK;
            if(dStatus != DRM_SUCCESS)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Drm_DeleteKeyStore failed, call_status (0x%X)", dStatus));
            }
            else
            {
                AVCU_CDM_DIAG_LOG_INFO(("Drm_DeleteKeyStore successfull"));
            }
            break;

        default:
            status = AVCU_CDM_API_STATUS_OK;
            break;
    }

    if (cdm_session_locked == 1 )
        AVCU_COMMON_MutexUnlock(&m_cdmDecrypterSessionMutex);

#endif /* CDM_ENABLE_SECURE_STOP */

    AVCU_CDM_DIAG_LOG_INFO(("CDM_HandleSecureStop_Services(): CdmDecrypterHandle: 0x%x, client id = 0x%x, status=0x%x %s",
                            pSessionMsg->payload.secureStopServiceReply.cdmDecrypterHandle,
                            pSessionMsg->clientId, status,
                            (SYSTEM_STATUS_IS_OK(status) ? "successful" : "failed") ));


    /* IPC Stuff for dyn mem */
    if (rawData != NULL )
    {
        ipcMsgLen = sizeof(AVCU_CDM_IPC_MESSAGE) + AVCU_CDM_WORD_ALIGNED_SZ(rawSize);
        reply_msg = (AVCU_CDM_IPC_MESSAGE *) AVCU_CDM_SVR_MEM_Calloc(1U, ipcMsgLen);

        AVCU_CDM_DIAG_LOG_INFO(("Enter AVCU_CDM_IpcStoreVarData\n"));

        AVCU_CDM_IpcInitVarData(&reply_msg->payload.secureStopServiceReply.vszMem, ipcMsgLen);
        if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcStoreVarData( rawData,   /* sessionID or sercure stop ID */
                                                                rawSize,
                                                                &reply_msg->payload.secureStopServiceReply.sessionIDBuff,
                                                                &reply_msg->payload.secureStopServiceReply.vszMem))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Failed to store sessionIDobj in IPC"));
            status = AVCU_CDM_API_STATUS_ERROR;
        }
        else if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcMarkClosedVarData( /* mark it closed / reset idxVarDataBuf buffer to be read from peer side */
                                                                    &reply_msg->payload.secureStopServiceReply.vszMem))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Failed to close var len IPC"));
            status = AVCU_CDM_API_STATUS_ERROR;
        }
        else
        {

            AVCU_CDM_DIAG_LOG_INFO(("Exit AVCU_CDM_IpcStoreVarData & AVCU_CDM_IpcMarkClosedVarData\n"));
            /* all passed till here */
        }
    }
    else
    {
        ipcMsgLen = sizeof(AVCU_CDM_IPC_MESSAGE);
        reply_msg = (AVCU_CDM_IPC_MESSAGE *) AVCU_CDM_SVR_MEM_Calloc(1U, ipcMsgLen);
        if (reply_msg!= NULL )
        {
            reply_msg->payload.secureStopServiceReply.sessionIDBuff.szData = 0;
        }
    }

    if (reply_msg != NULL )
    {
        reply_msg->status = status;
        reply_msg->payload.secureStopServiceReply.miscValue = miscValue;
        reply_msg->payload.secureStopServiceReply.securestopCallback = pSessionMsg->payload.secureStopService.securestopCallback;
        reply_msg->payload.secureStopServiceReply.cdmDecrypterHandle = pSessionMsg->payload.secureStopService.cdmDecrypterHandle;
        reply_msg->payload.secureStopServiceReply.secureStopservicetype = pSessionMsg->payload.secureStopService.secureStopservicetype;
        reply_msg->payload.secureStopServiceReply.userData = pSessionMsg->payload.secureStopService.userData;
        if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_SVR_SendMsgToClient(pSessionMsg->clientId, AVCU_CDM_IPC_MSG_TO_CLI_SECURE_STOP_SERVICE, reply_msg, ipcMsgLen))
        {
            /* overwrite status only if it was successful and IPC had failed */
            status = AVCU_CDM_API_STATUS_OS_FAILURE;
            AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_SVR_SendMsgToClient failed"));
        }
    }
    else
    {
        status = AVCU_CDM_API_STATUS_OS_FAILURE;
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_SVR_SendMsgToClient failed"));
    }

    /* free the memory allocated to copy the secure ID's */
    if (rawData != NULL )
    {
        AVCU_CDM_MEM_free((void*)rawData);
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

#endif /* FEATURE_NETFLIX_PLAYREADY_DRM */

SYSTEM_STATUS CdmInstance::GetCdmDecrypterSession(const AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                                    const SYSTEMSTRING_Handle mediaKeySystemHandle,
                                                    const uint8_t* initData,
                                                    uint32_t initDataLength,
                                                    const SYSTEMSTRING_Handle appDataHandle,
                                                    AVCU_CDM_API_DECRYPTER_HANDLE *pDecrypterHandle)
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS   call_status;
    uint32_t        index = 0U;
    bool            found = false;
    AVCU_CDM_API_DECRYPTER_HANDLE decrypterHandle = 0U;
    CdmDecrypterSession *cdmDecrypterInstance = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmInstance::GetCdmDecrypterSession");

    /* find a place to store decrypter handle first */
    if(m_cdmDecrypterSessionCount >= MAX_CDM_DECRYPTER_SESSION)
    {
        /* error print , max sessions reached */
        AVCU_CDM_DIAG_LOG_ERROR(("Max num of sessions(%d) reached, current num of sessions=%d.\n",MAX_CDM_DECRYPTER_SESSION, m_cdmDecrypterSessionCount));
    }
    else if(AVCU_CDM_API_STATUS_OK != (call_status = getMediaKeySystemType(mediaKeySystemHandle, &m_mediaKeySystemType)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("getMediaKeySystemType failed (0x%X)\n",call_status));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("getMediaKeySystemType %d\n", m_mediaKeySystemType));
        /* we should have a space for storing new decrypter. find the index where we can store it. */
        for(index = 0U; index < MAX_CDM_DECRYPTER_SESSION; index++)
        {
            if(m_cdmDecrypterSessionObj[index] == 0U)
            {
                break;
            }

#ifndef FEATURE_NETFLIX_PLAYREADY_DRM  /* For Netflix, new session is required for same init/header data*/
            (void)GetCdmDecrypterSessionInstance(m_cdmDecrypterSessionObj[index], &cdmDecrypterInstance);
            if(cdmDecrypterInstance &&  cdmDecrypterInstance->SessionExists(initData, initDataLength))
            {
                found = true;
                AVCU_CDM_DIAG_LOG_WARN(("Existing decrypter found which has same initdata: 0x%x", cdmDecrypterInstance));
                break;
            }
#endif
        }

        if(index >= MAX_CDM_DECRYPTER_SESSION)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("No space to store DecrypterSessionObj"));
        }
        else
        {
            if(found)
            {
                /* we have already a session running */
                AVCU_CDM_DIAG_LOG_INFO(("Session Exists decrypter handle 0x%x and instance %p", m_cdmDecrypterSessionObj[index], cdmDecrypterInstance));
                decrypterHandle = m_cdmDecrypterSessionObj[index];
                status = AVCU_CDM_API_STATUS_OK;
            }
            else if(AVCU_CDM_API_STATUS_OK != CreateCdmDecrypterInstance())
            {
                AVCU_CDM_DIAG_LOG_ERROR(("CreateCdmDecrypterInstance Failed"));
            }
#ifndef FEATURE_NETFLIX_PLAYREADY_DRM
#ifndef DISABLE_VGC_HARDENNG
            else if(AVCU_CDM_API_STATUS_OK != (call_status = PrepareVgcDrmService(m_vgcDrmObject)))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Prepare VGC DRM Service failed (0x%X)", call_status));
            }
#endif
#endif /* !FEATURE_NETFLIX_PLAYREADY_DRM */
            else if(AVCU_CDM_API_STATUS_OK != m_cdmDecrypterFactoryInstance->GetCdmDecrypterFactorySession(cdmInstanceHandle,
                        m_mediaKeySystemType,
                        initData,
                        initDataLength,
                        appDataHandle,
                        &decrypterHandle))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Error creating CDM decrypter session for cdmInstanceHandle: 0x%x", cdmInstanceHandle));
            }
            else
            {
                /* all okay. can store the decrypter handle now */
                status = AVCU_CDM_API_STATUS_OK;

                m_cdmDecrypterSessionObj[index] = decrypterHandle;
                m_cdmDecrypterSessionCount++;
            }
        }
    }

    *pDecrypterHandle = decrypterHandle;

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

SYSTEM_STATUS CdmInstance::SetCacheDirHandle(SYSTEMLOCATOR_Handle cacheDirLocatorHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmInstance::SetCacheDirHandle");

    if ((m_cacheDirHandle != SYSTEMLOCATOR_ILLEGAL_HANDLE) || (m_cacheFsAccessor != NULL))
    {
        AVCU_CDM_DIAG_LOG_WARN(("Cache directory has already been set"));
    }
    else
    {
        uint8_t cache_dir[AVCU_IPC_MAX_FILE_PATH_SIZE];

        if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_GetStringProperty(cacheDirLocatorHandle, SYSTEMLOCATOR_PROPID_S_FILE, AVCU_IPC_MAX_FILE_PATH_SIZE, cache_dir))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Failed to retrieve cache directory path"));
        }
        else
        {
            void *temp_p = NULL;

            if( (temp_p = AVCU_CDM_MEM_malloc(sizeof(AbrWrapper::CacheFileSystemAccessorImpl))) == NULL)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to allocate memory for cache file accessor"));
            }
            else if((m_cacheFsAccessor = new(temp_p) AbrWrapper::CacheFileSystemAccessorImpl((char *)cache_dir)) == NULL)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Creation of file accessor failed"));

                AVCU_CDM_MEM_free(temp_p);
            }
            else
            {
                m_cacheDirHandle = cacheDirLocatorHandle;

                status = AVCU_CDM_API_STATUS_OK;
            }
        }
    }

    return status;
}

SYSTEMLOCATOR_Handle CdmInstance::GetCacheDirHandle()
{
    return m_cacheDirHandle;
}

AbrWrapper::CacheFileSystemAccessor *CdmInstance::GetCacheFsAccessor()
{
    return m_cacheFsAccessor;
}

SYSTEM_STATUS CdmInstance::DeleteCdmDecrypterSession(AVCU_CDM_API_DECRYPTER_HANDLE decrypterHandle)
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_ERROR;
    uint32_t        index = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmInstance::DeleteCdmDecrypterSession");

    if( (decrypterHandle == 0U) || (m_cdmDecrypterFactoryInstance == NULL) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("CdmDecrypterHandle: 0x%x, 0x%x invalid", decrypterHandle, m_cdmDecrypterFactoryInstance));
    }
    else
    {
        status = m_cdmDecrypterFactoryInstance->DeleteCdmDecrypterFactorySession(decrypterHandle);

        if(status != AVCU_CDM_API_STATUS_OK )
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Error destroying decrypter session CdmDecrypterHandle: 0x%x", decrypterHandle));
        }

        /* continue clearing up even on decrypter delete failure */
        for(index = 0U; index < MAX_CDM_DECRYPTER_SESSION; index++)
        {
            if(m_cdmDecrypterSessionObj[index] == decrypterHandle)
            {
                /* decrypter found */
                break;
            }
        }

        if(index == MAX_CDM_DECRYPTER_SESSION)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("CdmDecrypterHandle: 0x%x not found", decrypterHandle));
            status = AVCU_CDM_API_STATUS_ERROR;
        }
        else
        {
            m_cdmDecrypterSessionObj[index] = 0;
            m_cdmDecrypterSessionCount--;
            AVCU_CDM_DIAG_LOG_INFO(("CdmDecrypterHandle: 0x%x destroyed"));
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

SYSTEM_STATUS CdmInstance::DeleteAllCdmDecrypterSessions(void)
{
    uint32_t        index = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmInstance::DeleteAllCdmDecrypterSessions");

    if(m_cdmDecrypterFactoryInstance != NULL)
    {
        for(index = 0U; index < MAX_CDM_DECRYPTER_SESSION; index++)
        {
            if(m_cdmDecrypterSessionObj[index] != 0)
            {
                /* destroy the decrypter handle */
                AVCU_CDM_DIAG_LOG_INFO(("DeleteAllCdmDecrypterSessions(): Deleting CdmDecrypterHandle: 0x%x at index %d", m_cdmDecrypterSessionObj[index], index));
                if( AVCU_CDM_API_STATUS_OK != m_cdmDecrypterFactoryInstance->DeleteCdmDecrypterFactorySession(m_cdmDecrypterSessionObj[index]) )
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("DeleteAllCdmDecrypterSessions(): DeleteCdmDecrypterFactorySession failed: CdmDecrypterHandle: 0x%x", m_cdmDecrypterSessionObj[index]));
                }
                m_cdmDecrypterSessionObj[index] = 0U;
            }
        }

        m_cdmDecrypterSessionCount = 0;
    }

    return AVCU_CDM_API_STATUS_OK;
}

/** @brief Call VGCDRM to set the intermediate buffer details (Device instance of continugous memory in which encrypted/decrypted content is stored)
 * This continuous memory will be act as data in place (data is read, encrypted or decrypted and written back)
 *  @param[in]  obj_handle - VGC DRM Object in which content properties will be set
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if not AVCU session found/VGCDRM failed
 */
SYSTEM_STATUS CdmInstance::SetVgcDrmIntermediateBuffer(VGC_DRM_HANDLE obj_handle)
{
    SYSTEM_STATUS return_status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS call_status;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmInstance::SetVgcDrmIntermediateBuffer");

#ifdef FEATURE_DASH_WIDEVINE_DRM

    AVCU_API_ENCRYPTED_CMD_DEVICE_INFO device_info;;
    VGC_DRM_HARDENING_INTERMEDIATE_BUFFER p_intermediate_buffer;


    if(AVCU_API_STATUS_OK != (call_status = AVCU_API_GetEncryptedCMDeviceInfo(m_avcuSessionHandle, &device_info)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_API_GetCMDeviceInstance failed, call_status (0x%X)", call_status));
    }
    else
    {
        p_intermediate_buffer.version = AVCU_CDM_CONTENT_PARAMS_VERSION;
        p_intermediate_buffer.v1.version = AVCU_CDM_CONTENT_PARAMS_VERSION;
        p_intermediate_buffer.v1.device_instance = device_info.encryptedDeviceInstance;
        p_intermediate_buffer.v1.p_buffer = device_info.encryptedCmRegion;
        p_intermediate_buffer.v1.size = device_info.encryptedRegionSize;
        if(VGC_DRM_STATUS_OK != (call_status = VGC_DRM_HARDENING_SetIntermediateBuffer(obj_handle, &p_intermediate_buffer)))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_HARDENING_SetIntermediateBuffer failed, call_status (0x%X)", call_status));
        }
        else
        {
            AVCU_CDM_DIAG_LOG_INFO(("VGC_DRM_HARDENING_SetIntermediateBuffer set successfully, version: %d, device_instance: 0x%X, device size: 0x%X",
                                                                p_intermediate_buffer.version,
                                                                p_intermediate_buffer.v1.device_instance,
                                                                p_intermediate_buffer.v1.size));
            return_status = AVCU_CDM_API_STATUS_OK;
        }
    }
#endif

    AVCU_CDM_DIAG_LOG_FN_EXIT(return_status);
    return return_status;
}

SYSTEM_STATUS CdmInstance::PrepareVgcDrmService ()
{
    SYSTEM_STATUS return_status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS call_status;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmInstance::PrepareVgcDrmService");
#ifdef FEATURE_NETFLIX_PLAYREADY_DRM
    if(VGC_DRM_STATUS_OK != (call_status = VGC_DRM_HARDENING_SetService(m_vgcDrmObject, VGC_DRM_HRDN_SERVICE_PLAYREADY)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_HARDENING_SetService failed, call_status (0x%X)", call_status));
    }
    else if(VGC_DRM_STATUS_OK != (call_status = VGC_DRM_HARDENING_PrepareService(m_vgcDrmObject)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_HARDENING_PrepareService failed, call_status (0x%X)", call_status));
    }
    else if(DRM_SUCCESS != (call_status = Drm_Platform_Initialize()))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Drm_Platform_Initialize failed, call_status (0x%X)", call_status));
    }
    else if (AVCU_CDM_API_STATUS_OK != (call_status = PlayReadyDRMInitialize_Netflix()))
    {
        AVCU_CDM_DIAG_LOG_INFO(("PlayReadyDRMInitialize_Netflix failed, call_status (0x%X)", call_status));
    }
    else
    {
        m_DrmPlatformInitialized = true;
        m_cdmVgcDrmObjectState = cdmVgcDrmObjectState_Prepared;
        return_status = AVCU_CDM_API_STATUS_OK;
    }
#endif
    AVCU_CDM_DIAG_LOG_FN_EXIT(return_status);
    return return_status;
}

SYSTEM_STATUS CdmInstance::PrepareVgcDrmService(VGC_DRM_HANDLE obj_handle)
{
    SYSTEM_STATUS return_status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS call_status;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmInstance::PrepareVgcDrmService");

    /* configures a VGDRM hardening resource only once per hardening object. */
    if(cdmVgcDrmObjectState_Created != m_cdmVgcDrmObjectState)
    {
        /* Configuring VGDRM hardening object only when object is prepared and not configured before */
        AVCU_CDM_DIAG_LOG_WARN(("m_cdmVgcDrmObjectState is not expected, m_cdmVgcDrmObjectState (%d)", m_cdmVgcDrmObjectState));
        return_status = AVCU_CDM_API_STATUS_OK;
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("Media key system type is: %d", m_mediaKeySystemType));

        switch(m_mediaKeySystemType)
        {
            case CdmMediaKeySystemType_ClearKey:
#ifndef DISABLE_VGC_HARDENNG
                if(VGC_DRM_STATUS_OK != (call_status = VGC_DRM_HARDENING_SetService(obj_handle, VGC_DRM_HRDN_SERVICE_CLEARKEY)))
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_HARDENING_SetService failed, call_status (0x%X)", call_status));
                }
                else if(VGC_DRM_STATUS_OK != (call_status = VGC_DRM_HARDENING_PrepareService(obj_handle)))
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_HARDENING_PrepareService failed, call_status (0x%X)", call_status));
                }
                else
#endif
                {
                            AVCU_CDM_DIAG_LOG_INFO(("VGC DRM Service prepared for VGC_DRM_HRDN_SERVICE_CLEARKEY"));
                    m_cdmVgcDrmObjectState = cdmVgcDrmObjectState_Prepared;
                    return_status = AVCU_CDM_API_STATUS_OK;
                }
                break;
            case CdmMediaKeySystemType_PlayReady:
            case CdmMediaKeySystemType_Netflix_PlayReady:
#ifdef FEATURE_NETFLIX_PLAYREADY_DRM /* create and prepare service is in CDM Instance creation */
                if (m_DrmPlatformInitialized == false)
                {
                    if(VGC_DRM_STATUS_OK != (call_status = VGC_DRM_HARDENING_SetService(obj_handle, VGC_DRM_HRDN_SERVICE_PLAYREADY)))
                    {
                        AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_HARDENING_SetService failed, call_status (0x%X)", call_status));
                    }
                    else if(VGC_DRM_STATUS_OK != (call_status = VGC_DRM_HARDENING_PrepareService(obj_handle)))
                    {
                        AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_HARDENING_PrepareService failed, call_status (0x%X)", call_status));
                    }
                    else if(DRM_SUCCESS != (call_status = Drm_Platform_Initialize()))
                    {
                        AVCU_CDM_DIAG_LOG_ERROR(("Drm_Platform_Initialize failed, call_status (0x%X)", call_status));
                    }
                    else if (AVCU_CDM_API_STATUS_OK != (call_status = PlayReadyDRMInitialize_Netflix()))
                    {
                        AVCU_CDM_DIAG_LOG_INFO(("PlayReadyDRMInitialize_Netflix failed, call_status (0x%X)", call_status));
                    }
                    else
                    {
                        m_DrmPlatformInitialized = true;
                        m_cdmVgcDrmObjectState = cdmVgcDrmObjectState_Prepared;
                        return_status = AVCU_CDM_API_STATUS_OK;
                    }
                }
#else
                AVCU_CDM_DIAG_LOG_INFO(("VGC DRM Hardening prepare service not required for mediaKeySystemType %d", m_mediaKeySystemType));
                return_status = AVCU_CDM_API_STATUS_OK;
#endif
                break;

                case CdmMediaKeySystemType_WideVine:
#ifdef FEATURE_DASH_WIDEVINE_DRM
                if (m_DrmPlatformInitialized == false)
                {
                    if(OK!=VGDRM_Support_CheckWidevineDRMHardeningService())
                    {
                        /* VGDRM's WV HARDENING service is NOT running.
                         * Start service in background. And mark this failure.
                         * cert.bin in Flash might have been deleted. So delete RAM backup.
                         */
                        AVCU_CDM_DIAG_LOG_ERROR(("hardening services absent"));
                        CDM_RemoveWVProvisonCertificateBackup();
                    }
                    if(VGC_DRM_STATUS_OK != (call_status = VGC_DRM_HARDENING_SetService(obj_handle, VGC_DRM_HRDN_SERVICE_WIDEVINE)))
                    {
                        AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_HARDENING_SetService failed, call_status (0x%X)", call_status));
                    }
                    else if(VGC_DRM_STATUS_OK != (call_status = VGC_DRM_HARDENING_PrepareService(obj_handle)))
                    {
                        AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_HARDENING_PrepareService failed, call_status (0x%X)", call_status));
                    }
                    else if((m_avcuSessionType != AVCU_API_SESSION_TYPE_DOWNLOAD) &&
                            (AVCU_CDM_API_STATUS_OK != (call_status = SetVgcDrmIntermediateBuffer(obj_handle))))
                    {
                        AVCU_CDM_DIAG_LOG_ERROR(("SetVgcDrmIntermediateBuffer failed, call_status (0x%X)", call_status));
                    }
                    else
                    {
                        m_DrmPlatformInitialized = true;
                        m_cdmVgcDrmObjectState = cdmVgcDrmObjectState_Prepared;
                        return_status = AVCU_CDM_API_STATUS_OK;
                    }
                }
#else
                AVCU_CDM_DIAG_LOG_INFO(("VGC DRM Hardening prepare service not required for mediaKeySystemType %d", m_mediaKeySystemType));
                return_status = AVCU_CDM_API_STATUS_OK;
#endif
                break;

            case CdmMediaKeySystemType_VGCDRM:
                AVCU_CDM_DIAG_LOG_INFO(("VGC DRM Hardening prepare service not required for mediaKeySystemType %d", m_mediaKeySystemType));
                return_status = AVCU_CDM_API_STATUS_OK;
                break;
            default:
                AVCU_CDM_DIAG_LOG_ERROR(("Invalid mediaKeySystemType %d", m_mediaKeySystemType));
                break;
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(return_status);
    return return_status;
}
/** @brief Call VGCDRM to set the content properties (Device instance of continugous memory in which encrypted/decrypted content is stored)
 * This continuous memory will be act as data in place (data is read, encrypted or decrypted and written back)
 *  @param[in]  obj_handle - VGC DRM Object in which content properties will be set
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if not AVCU session found/VGCDRM failed
 */

SYSTEM_STATUS CdmInstance::SetVgcDrmContentProperties(VGC_DRM_HANDLE obj_handle)
{
    SYSTEM_STATUS return_status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS call_status;

    VGC_DRM_HARDENING_CONTENT_PARAMS content_params = {0};
    uint32_t device_instance = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmInstance::SetVgcDrmContentProperties");

    if(AVCU_API_STATUS_OK != (call_status = AVCU_API_GetEncryptedCMDeviceInstance(m_avcuSessionHandle, &device_instance)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_API_GetCMDeviceInstance failed, call_status (0x%X)", call_status));
    }
    else if(AVCU_CDM_API_STATUS_OK != (call_status = fillContentParams(&content_params, AVCU_CDM_CONTENT_PARAMS_VERSION, device_instance, device_instance)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("fillContentParams failed, call_status (0x%X)", call_status));
    }
#ifndef DISABLE_VGC_HARDENNG
    else if(VGC_DRM_STATUS_OK != (call_status = VGC_DRM_HARDENING_SetContentProperties(obj_handle, &content_params)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("VGC_DRM_HARDENING_SetContentProperties failed, call_status (0x%X)", call_status));
    }
#endif
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("VGC DRM Content Properties set successfully, version: %d, src_device_instance: 0x%X, dest_device_instance: 0x%X",
                                                            content_params.version,
                                                            content_params.src_device_instance,
                                                            content_params.dest_device_instance));
        return_status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(return_status);
    return return_status;
}

/** @brief Call VGCDRM to unset a key, and update key table entry
 *  @param[in]  pKeyTblEntryKeyToSet - key table entry having key to be set in VGCDRM
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully (key already set, or new key set)
 *  @retval #AVCU_CDM_API_STATUS_ERROR if not found/failed
 */
SYSTEM_STATUS CdmInstance::UnsetKeyInVgcDrm(AVCU_CDM_KeyTable_Entry *pKeyTblEntryKeyToUnset)
{
    SYSTEM_STATUS status     = AVCU_CDM_API_STATUS_ERROR;
    VGC_DRM_STATUS statusVgc = VGC_DRM_STATUS_FAIL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmInstance::UnsetKeyInVgcDrm");

    AVCU_CDM_DIAG_LOG_INFO_PRINT_HEX("kid: ", pKeyTblEntryKeyToUnset->kid.pData, pKeyTblEntryKeyToUnset->kid.size);

#ifndef DISABLE_VGC_HARDENNG
    if(VGC_DRM_STATUS_OK != (statusVgc = VGC_DRM_HARDENING_UnsetClearKey(m_vgcDrmObject,
                                pKeyTblEntryKeyToUnset->vgc_drm_key_handle)) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("VGC failed while unsetting kid: %p, VH: 0x%x, status: 0x%x",
                                pKeyTblEntryKeyToUnset->kid,
                                pKeyTblEntryKeyToUnset->vgc_drm_key_handle,
                                statusVgc));
    }
    else
#endif
    if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_KeyTable_UpdateVgcDrmKeyHandle(
                                pKeyTblEntryKeyToUnset, VGC_DRM_INVALID_OBJECT_HANDLE) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Keytbl: Unable to clear VH for kid: %p", pKeyTblEntryKeyToUnset->kid));
    }
    else
    {
        /* Unset LRU key successful */
        AVCU_CDM_DIAG_LOG_INFO(("UnsetKey successful, kid: %p", pKeyTblEntryKeyToUnset->kid));
        m_vgcNumKeysSet--;

        /* set it back to OK so that code to set key can proceed */
        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);

    return status;
}



/** @brief Call VGCDRM to set a key, get key handle, and update key table entry
 *  @param[in]  pKeyTblEntryKeyToSet - key table entry having key to be set in VGCDRM
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully (key already set, or new key set)
 *  @retval #AVCU_CDM_API_STATUS_ERROR if not found/failed
 */
SYSTEM_STATUS CdmInstance::SetKeyInVgcDrm(AVCU_CDM_KeyTable_Entry *pKeyTblEntryKeyToSet)
{
    SYSTEM_STATUS  status                   = AVCU_CDM_API_STATUS_ERROR;
    VGC_DRM_STATUS statusVgc                = VGC_DRM_STATUS_FAIL;
    uint32_t       vgcdrmKeyHandleToSet     = VGC_DRM_INVALID_OBJECT_HANDLE;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmInstance::SetKeyInVgcDrm");

    AVCU_CDM_DIAG_LOG_INFO_PRINT_HEX("kid: ", pKeyTblEntryKeyToSet->kid.pData, pKeyTblEntryKeyToSet->kid.size);
    AVCU_CDM_DIAG_LOG_INFO_PRINT_HEX("key: ", pKeyTblEntryKeyToSet->key.pData, pKeyTblEntryKeyToSet->key.size);

    vgcdrmKeyHandleToSet = pKeyTblEntryKeyToSet->vgc_drm_key_handle;

#ifndef DISABLE_VGC_HARDENNG
    if(VGC_DRM_STATUS_OK != (statusVgc = VGC_DRM_HARDENING_SetClearKey(  /* add new key to vgdrm */
                                m_vgcDrmObject,
                                VGC_DRM_ALGORITHM_TYPE_AES_CTR,
                                (const uint8_t *) pKeyTblEntryKeyToSet->key.pData,
                                &vgcdrmKeyHandleToSet)) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("VGC failed while setting new kid: %p, key: (%.25s)",
                                pKeyTblEntryKeyToSet->kid, pKeyTblEntryKeyToSet->key));
    }
    else
#endif
    if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_KeyTable_UpdateVgcDrmKeyHandle(pKeyTblEntryKeyToSet, vgcdrmKeyHandleToSet) ) /* Clear key handle from key table */
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Keytbl: Unable to update VH for kid: %p, VH: 0x%x",
                                pKeyTblEntryKeyToSet->kid, vgcdrmKeyHandleToSet));
    }
    else
    {
        /* set key was successful */
        AVCU_CDM_DIAG_LOG_INFO(("SetKey successful, kid: %p", pKeyTblEntryKeyToSet->kid));
        m_vgcNumKeysSet++;

        /* set it back to OK so that code to decrypt can proceed */
        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);

    return status;
}


/** @brief Ensure that key is set in VGCDRM and unset old key if space is not available in VGCDRM
 *  @param[in]  pKeyTblEntryToSetInVgc - key table entry having key to be set in VGCDRM
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully (key already set, or new key set)
 *  @retval #AVCU_CDM_API_STATUS_ERROR if not found/failed
 */
SYSTEM_STATUS CdmInstance::EnsureKeyIsSetInVgcDrm(AVCU_CDM_KeyTable_Entry *pKeyTblEntryToSetInVgc)
{
    SYSTEM_STATUS status                            = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_KeyTable_Entry *pKeyTblEntryLruToUnset = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmInstance::EnsureKeyIsSetInVgcDrm");

    /* Check if we already have VGC key handle, otherwise we would need to get a new key handle from VGC */
    if(VGC_DRM_INVALID_OBJECT_HANDLE == pKeyTblEntryToSetInVgc->vgc_drm_key_handle)
    {
        /* Key is not set in VGCDRM, so set it now */

        /* But first, we need to check if VGC can give us a new key handle,
         * or its limit has been reached, and we need to unset a key
         */
        if(m_vgcNumKeysSet >= VGC_DRM_HARDENING_MAX_CLEAR_KEYS)
        {
            /* VGC limit has been reached, so we need to unset a key before we can set the new key */

            /* Find the key which can be removed */
            if( (AVCU_CDM_API_STATUS_OK != AVCU_CDM_KeyTable_FindLruEntry(getKeyTable(), &pKeyTblEntryLruToUnset))
                || (pKeyTblEntryLruToUnset == NULL) )
            {
                AVCU_CDM_DIAG_LOG_ERROR(("KeyTbl: Unable to find Lru key to be unset"));
            }
            else if(AVCU_CDM_API_STATUS_OK != UnsetKeyInVgcDrm(pKeyTblEntryLruToUnset))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("UnsetKeyInVgcDrm() failed"));
            }
            else
            {
                /* unset key was successful */
                status = AVCU_CDM_API_STATUS_OK;
            }
        }
        else
        {
            /* unset key was not required */
            status = AVCU_CDM_API_STATUS_OK;
        }

        if(AVCU_CDM_API_STATUS_OK == status)
        {
            /* unset key was successful or not required, so now proceed with setkey */
            status = SetKeyInVgcDrm(pKeyTblEntryToSetInVgc);
        }
    }
    else
    {
        /* set key was not required */
        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);

    return status;
}


/** @brief Call VGC to decrypt data.
 *  @param[in]  pKeyTblEntryToDecrypt - key table entry having key and vgdrm handle
 *  @param[in]  pCiphertext           - encrypted data
 *  @param[in]  ciphertextLen         - encrypted data length
 *  @param[in]  iv                    - initialization vector for sample
 *  @param[out] pCleartext            - pointer clear text (decrypted data)
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if not found/failed
 *
 *  Note: Input parameters already checked in AVCU_CDM_API_DecryptData(), so not checked again
 */
SYSTEM_STATUS CdmInstance::DecryptDataVgcDrm(AVCU_CDM_KeyTable_Entry    *pKeyTblEntryToDecrypt,
                                            const uint8_t               *pCiphertext,
                                            const uint32_t              ciphertextLen,
                                            const ACVU_CDM_RAW_DATA     *iv,
                                            uint8_t                     *pCleartext)
{
    SYSTEM_STATUS  status     = AVCU_CDM_API_STATUS_ERROR;
    VGC_DRM_STATUS statusVgc = VGC_DRM_STATUS_FAIL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmInstance::DecryptDataVgcDrm");

    /* Keep a relative track of time where timestamp indicates when decrypt was called */
    m_decryptionTimestamp++;

    /* Update timestamp for decryption irrespective of decryption failing.
     * We want to know which key is getting used for decryption.
     */
    AVCU_CDM_KEYTABLE_UPDATE_TIMESTAMP(pKeyTblEntryToDecrypt, m_decryptionTimestamp);

#ifndef DISABLE_VGC_HARDENNG
    if(VGC_DRM_STATUS_OK != (statusVgc = VGC_DRM_HARDENING_HardwareDecrypt(
                                m_vgcDrmObject,
                                pKeyTblEntryToDecrypt->vgc_drm_key_handle,
                                pCiphertext,
                                ciphertextLen,
                                iv->pData,
                                pCleartext)) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("VGC HardwareDecrypt failed for kid: %p, VH: 0x%x, status: 0x%x",
                                pKeyTblEntryToDecrypt->kid,
                                pKeyTblEntryToDecrypt->vgc_drm_key_handle,
                                statusVgc));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("VGC HardwareDecrypt successful for kid: %p", pKeyTblEntryToDecrypt->kid));
        status = AVCU_CDM_API_STATUS_OK;
    }
#endif
    AVCU_CDM_DIAG_LOG_FN_EXIT(status);

    return status;
}



/** @brief Decrypt data for the key
 *  @param[in]  kid           - key for decryption
 *  @param[in]  pCiphertext   - encrypted data
 *  @param[in]  ciphertextLen - encrypted data length
 *  @param[in]  iv            - initialization vector for sample
 *  @param[out] pCleartext    - pointer clear text (decrypted data)
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if not found/failed
 *
 *  Note: Input parameters already checked in AVCU_CDM_API_DecryptData(), so not checked again
 */
SYSTEM_STATUS CdmInstance::DecryptData( const ACVU_CDM_RAW_DATA *kid,
                                        uint8_t           *pCiphertext,
                                        const uint32_t          ciphertextLen,
                                        const ACVU_CDM_RAW_DATA *iv,
                                        uint8_t                 *pCleartext)
{
    SYSTEM_STATUS           status                 = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_KeyTable_Entry *pKeyTblEntryToDecrypt = NULL;
    SYSTEMUTIL_DLIST_List_t dlist                  = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmInstance::DecryptData");

    AVCU_CDM_DIAG_LOG_INFO_PRINT_HEX("kid: ", kid->pData, kid->size);

    /* Input validation & state checks */
    if(m_vgcDrmObject == VGC_DRM_INVALID_OBJECT_HANDLE)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("VgcDrmObject cannot be NULL"));
    }
    else if(m_cdmVgcDrmObjectState != cdmVgcDrmObjectState_Prepared)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("VgcDrmObject not in correct state, Vgcstate: %d", m_cdmVgcDrmObjectState));
    }
    else if( SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE == (dlist = getKeyTable()) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("KeyTbl is empty"));
    }
    else if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_KeyTable_Get(dlist, kid, &pKeyTblEntryToDecrypt, NULL) ) /* find kid */
    {
        AVCU_CDM_DIAG_LOG_ERROR(("KeyTable_Get failed, kid: %p", kid));
    }
    else if(pKeyTblEntryToDecrypt == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Key not found in the KeyTable, kid: %p", kid));
    }
#ifdef AVCU_CDM_DBG_KEY_TABLE
    else if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_KeyTable_PrintKeyTable(dlist) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("KeyTable Print failed, kid: %p", kid));
    }
#endif
    else if(AVCU_CDM_API_STATUS_OK != EnsureKeyIsSetInVgcDrm(pKeyTblEntryToDecrypt) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("EnsureKeyIsSetInVgcDrm() failed, kid: %p", kid));
    }
    else if(AVCU_CDM_API_STATUS_OK != DecryptDataVgcDrm(pKeyTblEntryToDecrypt, pCiphertext,
                                                        ciphertextLen, iv, pCleartext) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("DecryptDataVgcDrm() failed, kid: %p)", kid));
    }
    else
    {
        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

void CdmInstance::HandleErrorNotification(SYSTEM_EXCEPTION_Type exception, SYSTEMOBJECT_HANDLE objectHandle)
{
    if (m_cdmInstanceCb != NULL)
    {
        m_cdmInstanceCb(this, exception, objectHandle, m_cdmInstanceCbPrivData);
    }
}

SYSTEM_STATUS CdmInstance::GetCdmDecrypterSession(const ACVU_CDM_RAW_DATA *kid, CdmDecrypterSession **pCdmDecrypterSessionInstance)
{
    SYSTEM_STATUS   return_status = AVCU_CDM_API_STATUS_ERROR;
    uint32_t        index = 0U;
    CdmDecrypterSession *cdmDecrypterInstance = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmInstance::GetCdmDecrypterSession");

    AVCU_CDM_DIAG_LOG_INFO_PRINT_HEX("kid: ", kid->pData, kid->size);

    /* Loop through all available CDM Decrypters to find out which supports the given KID */
    for(index = 0U; index < MAX_CDM_DECRYPTER_SESSION; index++)
    {
        cdmDecrypterInstance = NULL;
        if(m_cdmDecrypterSessionObj[index] == 0U)
        {
            /* Do nothing, continue the loop through */
        }
        /* Retrieve CDM Decrypter Instance from the decrypter handle */
        else if(AVCU_CDM_API_STATUS_OK != (GetCdmDecrypterSessionInstance(m_cdmDecrypterSessionObj[index], &cdmDecrypterInstance)))
        {
            /* Do nothing, continue the loop through */
        }
        else if((NULL != cdmDecrypterInstance)
#ifndef FEATURE_DASH_WIDEVINE_DRM
            && (cdmDecrypterInstance->IsKIDSupported(kid))
#elif defined(SUPPORT_CDM_v15)
            && (cdmDecrypterInstance->IsKIDSupported(kid))
#endif
                )
        {
                /* Found the CDM decryter session which supports the given KID */
                AVCU_CDM_DIAG_LOG_INFO(("Found the CDM decryter session %#x which supports the given KID", cdmDecrypterInstance ));
                *pCdmDecrypterSessionInstance = cdmDecrypterInstance;
                return_status = AVCU_CDM_API_STATUS_OK;
                break;
        }
        else
        {
            /* Do nothing, continue the loop through */
        }
    }

    if(index >= MAX_CDM_DECRYPTER_SESSION)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("No Decrypter session associated with the given KID"));
        return_status = AVCU_CDM_API_STATUS_KEY_NOT_SUPPORTED;
    }
    else
    {
        /* Making MISRA happy */
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS CdmInstance::GetCdmDecrypterSession(CdmDecrypterSession **pCdmDecrypterSessionInstance)
{
    SYSTEM_STATUS   return_status = AVCU_CDM_API_STATUS_ERROR;
    uint32_t        index = 0U;
    CdmDecrypterSession *cdmDecrypterInstance = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmInstance::GetCdmDecrypterSession");

    /* Loop through find out any decrypter session is available or not */
    for(index = 0U; index < MAX_CDM_DECRYPTER_SESSION; index++)
    {
        cdmDecrypterInstance = NULL;
        if(m_cdmDecrypterSessionObj[index] == 0U)
        {
            /* Do nothing, continue the loop through */
        }
        /* Retrieve CDM Decrypter Instance from the decrypter handle */
        else if((AVCU_CDM_API_STATUS_OK == (GetCdmDecrypterSessionInstance(m_cdmDecrypterSessionObj[index], &cdmDecrypterInstance)))
            && (NULL != cdmDecrypterInstance))
        {
            /* Found the CDM decryter session */
            AVCU_CDM_DIAG_LOG_INFO(("Found the CDM decryter session %#x", cdmDecrypterInstance ));
            *pCdmDecrypterSessionInstance = cdmDecrypterInstance;
            return_status = AVCU_CDM_API_STATUS_OK;
            break;
        }
        else
        {
            /* Do nothing, continue the loop through */
        }
    }

    if(index >= MAX_CDM_DECRYPTER_SESSION)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("No Decrypter session found"));
    }
    else
    {
        /* Making MISRA happy */
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(return_status);
    return (return_status);
}

CdmInstance::~CdmInstance()
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("~CdmInstance");

    /* Ideally, destructor should just cleanup the memory allocated by constructor */

    if(m_cdmKeyTable != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("KeyTable not freed! (0x%x)", m_cdmKeyTable));
    }

    if (m_cacheFsAccessor != NULL)
    {
        m_cacheFsAccessor->~CacheFileSystemAccessor();

        (void)AVCU_CDM_MEM_free((void*)m_cacheFsAccessor);
    }

    return;
}

/* GetCdmInstance returns the pointer to the cdmInstance for the given cdmInstanceHandle, NULL if cdmInstance not found */
CdmInstance* CDMCPP::GetCdmInstance(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle)
{
    uint32_t cdm_instance_index = 0U;
    CdmInstance *pCdmInstance = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("GetCdmInstance");

    if(AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL == cdmInstanceHandle)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("cdmInstanceHandle invalid (0x%x)", cdmInstanceHandle));
    }
    else if((cdm_instance_index = AVCU_CDM_INSTANCE_HANDLE_GET(cdmInstanceHandle)) >= MAX_NUMBER_OF_CDM_INSTANCES)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("cdmInstanceHandle: 0x%x not found", cdmInstanceHandle));
    }
    else
    {
        pCdmInstance = g_cdm_instance_handle[cdm_instance_index];
    }

    return pCdmInstance;

}


/** @brief Find CDM instance mapping to the AVCU session
 *  @param[in]  avcuSessionHandle - handle for AVCU session to search for
 *  @param[out] ppCdmInstance - pointer to the CDM instance
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if not found/failed
 */
SYSTEM_STATUS CDMCPP::GetCdmInstanceFromAvcuSession(uint32_t avcuSessionHandle, CdmInstance **ppCdmInstance)
{
    SYSTEM_STATUS   status              = AVCU_CDM_API_STATUS_ERROR;
    uint32_t        idx                 = 0U;
    CdmInstance     *l_pCdmInstance     = NULL;
    bool            avcu_session_found  = false;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("GetCdmInstanceFromAvcuSession");

    if(ppCdmInstance == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("ppCdmInstance cannot be NULL"));
    }
    else if(avcuSessionHandle == 0U)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("avcuSessionHandle cannot be 0"));

        *ppCdmInstance = NULL;
    }
    else
    {
        /* To be doubly sure, in case if it fails */
        *ppCdmInstance = NULL;

        /* Find CDM instance containing the desired AVCU session */
        for(idx = 0U ; idx < MAX_NUMBER_OF_CDM_INSTANCES; idx++)
        {
            l_pCdmInstance = g_cdm_instance_handle[idx];

            if ( (l_pCdmInstance != NULL) && (l_pCdmInstance->GetAvcuSessionHandle() == avcuSessionHandle) )
            {
                avcu_session_found = true;
                break;
            }
        }

        if(avcu_session_found == true)
        {
            /* avcu session found */
            *ppCdmInstance = l_pCdmInstance;
            status = AVCU_CDM_API_STATUS_OK;
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);

    return status;
}


