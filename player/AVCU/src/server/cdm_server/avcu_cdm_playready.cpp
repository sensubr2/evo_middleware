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

#include "avcu_cdm_decrypter.hpp"
extern "C" {

 /*
  * Defined __STDC_CONSTANT_MACROS so that stdint.h can define macros
  * required by FFmpeg library.
  * Required due to naming clash of "common.h" between ffmpeg and Fusion CDI in CPP file.
  */
#define __STDC_CONSTANT_MACROS

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <strings.h>
#include <errno.h>
#include <sys/stat.h>

#ifdef NDS_BUILD_SYSTEM_FUSION
/* Required due to naming clash of "common.h" between ffmpeg and Fusion CDI */
#define NDS_MAX_DEV_LENGTH 64
#include "pdm_fs.h"
#endif

#include "diag_log.h"
#include "memman_api.h"
#include "systemconfig.h"
#include "systemstring.h"

#include "avcu_cdm_api.h"
#include "avcu_cdm_common.h"
#include "avcu_cdm_mem.h"
#include "avcu_cdm_server.h"
#include "avcu_cdm_config.h"

/** AVCU CDM Server segment ID for DIAG */
extern  uint32_t                gAvcuCdmSegmentId;
#define AVCU_CDM_DIAG_SEG_ID    gAvcuCdmSegmentId
extern MEMMAN_API_MemoryPoolHandle *avcu_cdm_server_memory_pool;
}

#include <new>
#include "avcu_cdm_playready.hpp"
#include "avcu_cdm_statemachine.hpp"

#define AVCU_CDM_PLAYREADY_DRM_STORAGE_FILENAME "/drm.dat"

using namespace CDMCPP;
using namespace PRCDMi;

static SYSTEM_STATUS ConvertDRMErrorCodeToAVCUErrorCode ( DRM_RESULT dr )
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_DIAG_LOG_FN_ENTRY("ConvertDRMErrorCodeToAVCUErrorCode");

    switch ( dr )
    {
        case DRM_E_LICENSE_NOT_FOUND:
            status = AVCU_CDM_API_STATUS_DRM_LICENSE_NOT_FOUND;
            break;

        case DRM_E_LICENSE_EXPIRED:
            status = AVCU_CDM_API_STATUS_DRM_LICENSE_EXPIRED;
            break;

        case DRM_E_LICENSE_REALTIME_EXPIRED:
            status = AVCU_CDM_API_STATUS_DRM_LICENSE_REALTIME_EXPIRED;
            break;

        case DRM_E_RIGHTS_NOT_AVAILABLE:
            status = AVCU_CDM_API_STATUS_DRM_RIGHTS_NOT_AVAILABLE;
            break;

        case DRM_E_LIC_KEY_DECODE_FAILURE:
            status = AVCU_CDM_API_STATUS_DRM_LIC_KEY_DECODE_FAILURE;
	    break;

        default:
            break;
    }

    AVCU_CDM_DIAG_LOG_INFO(("Drm Error Code 0x%x & AVCU Error Code: 0x%x", dr, status));

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);

    return status;
}

SYSTEM_STATUS getPlayReadyDrmStoragePath(char *storage_path, uint32_t storage_path_maxlen)
{
    SYSTEM_STATUS return_status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS call_status;
    char *p_drm_partition_name;
    uint32_t storage_path_len;
    uint32_t storage_file_len = strlen(AVCU_CDM_PLAYREADY_DRM_STORAGE_FILENAME);

    AVCU_CDM_DIAG_LOG_FN_ENTRY("getPlayReadyDrmStoragePath");
#ifdef NDS_BUILD_SYSTEM_FUSION
    if(AVCU_CDM_API_STATUS_OK != (call_status = AVCU_CDM_CONFIG_GetDrmPartitionName(&p_drm_partition_name)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_CONFIG_GetDrmPartitionName failed, call_status (0x%X)", call_status));
    }
    else if(PDM_FS_STATUS_OK != (call_status = PDM_FS_GetMountPoint((uint8_t*)p_drm_partition_name,
                                                    (uint8_t*)storage_path,
                                                    storage_path_maxlen)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("PDM_FS_GetMountPoint failed, call_status (0x%X)", call_status));
    }
    else if(((storage_path_len = strlen(storage_path)) + storage_file_len) >= storage_path_maxlen)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Not enough space for building storage path! (max: %u, path: %u, file: %u)",
                storage_path_maxlen, storage_path_len, storage_file_len));

    }
    else if((uint32_t)snprintf(storage_path + storage_path_len, storage_file_len + 1, "%s", AVCU_CDM_PLAYREADY_DRM_STORAGE_FILENAME) < (storage_file_len))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("concatenate path and filename failed"));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("PlayReady DRM storage path: %s", storage_path));
        return_status = AVCU_CDM_API_STATUS_OK;
    }

#else
    if(((storage_path_len = strlen(storage_path)) + storage_file_len) >= storage_path_maxlen)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Not enough space for building storage path! (max: %u, path: %u, file: %u)",
                storage_path_maxlen, storage_path_len, storage_file_len));
    }
    else if((uint32_t)snprintf(storage_path + storage_path_len, storage_file_len + 1, "%s", AVCU_CDM_PLAYREADY_DRM_STORAGE_FILENAME) < (storage_file_len))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("concatenate path and filename failed"));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("PlayReady DRM storage path: %s", storage_path));
        return_status = AVCU_CDM_API_STATUS_OK;
    }    
#endif
    AVCU_CDM_DIAG_LOG_FN_EXIT(return_status);

    return return_status;
}

SYSTEM_STATUS getPlayReadyDrmDirectory(char *drm_directory, uint32_t drm_directory_maxlen)
{
    SYSTEM_STATUS return_status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS call_status;
    char *p_drm_path;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("getPlayReadyDrmDirectory");

    if(AVCU_CDM_API_STATUS_OK != (call_status = AVCU_CDM_CONFIG_GetDrmStorePathName(&p_drm_path)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_CONFIG_GetDrmStorePathName failed, call_status (0x%X)", call_status));
    }
    else if(memcpy(drm_directory, p_drm_path, strlen(p_drm_path)+1) == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("COPY drm directory path failed"));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("PlayReady DRM storage path: %s", drm_directory));
        return_status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(return_status);
    return return_status;
}


static SYSTEM_STATUS makeDirectory(const char *path, mode_t mode)
{
    SYSTEM_STATUS return_status = AVCU_CDM_API_STATUS_OK;
    struct stat stat_info;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("makeDirectory");

    memset(&stat_info, 0, sizeof(stat_info));

    if (NULL == path)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("NULL Directory Path"));
    }
    else if(stat(path, &stat_info) != 0)
    {
        /* Directory does not exist. EEXIST for race condition */
        if (mkdir(path, mode) != 0 && errno != EEXIST)
        {
            return_status = AVCU_CDM_API_STATUS_ERROR;
            AVCU_CDM_DIAG_LOG_ERROR(("Failed to create Directory[%s], errno{%d}", path, errno));
        }
    }
    else if(!S_ISDIR(stat_info.st_mode))
    {
        errno = ENOTDIR;
        AVCU_CDM_DIAG_LOG_ERROR(("[%s] is not a Valid Directory Path, errno{%d}", path, errno));
        return_status = AVCU_CDM_API_STATUS_ERROR;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(return_status);
    return return_status;
}


SYSTEM_STATUS createPlayReadyDrmDirectory(const char *drm_directory, AVCU_CDM_PathAccessMode drm_dir_access_mode)
{
    SYSTEM_STATUS return_status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS call_status = AVCU_CDM_API_STATUS_OK;
    char p_temp_drm_dir[AVCU_CDM_PLAYREADY_DRM_STORAGE_PATH_MAX_LEN + 1];
    char *p_temp_path = NULL;
    size_t drm_dir_len = 0;
    mode_t access_mode = 0;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("createPlayReadyDrmDirectory");

    if(NULL == drm_directory)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid DRM Directory Path"));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("Request to create DRM Directory Path [%s]", drm_directory));

        drm_dir_len = strlen(drm_directory);

        if((AVCU_CDM_PLAYREADY_DRM_STORAGE_PATH_MIN_LEN > drm_dir_len) ||
           (AVCU_CDM_PLAYREADY_DRM_STORAGE_PATH_MAX_LEN < drm_dir_len) ||
           (drm_directory[0] != '/'))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Invalid DRM Directory Path [%s]", drm_directory));
        }
        else if(memcpy(p_temp_drm_dir, drm_directory, (drm_dir_len + 1)) == NULL)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Copy DRM Directory Path Failed"));
        }
        else
        {
            if(drm_dir_access_mode & AVCU_CDM_PathAccessMode_Owner_ReadOnly)
            {
                access_mode |= S_IRUSR;
            }

            if(drm_dir_access_mode & AVCU_CDM_PathAccessMode_Owner_WriteOnly)
            {
                access_mode |= S_IWUSR;
            }

            if(drm_dir_access_mode & AVCU_CDM_PathAccessMode_Owner_ExecuteOnly)
            {
                access_mode |= S_IXUSR;
            }

            if(drm_dir_access_mode & AVCU_CDM_PathAccessMode_Group_ReadOnly)
            {
                access_mode |= S_IRGRP;
            }

            if(drm_dir_access_mode & AVCU_CDM_PathAccessMode_Group_WriteOnly)
            {
                access_mode |= S_IWGRP;
            }

            if(drm_dir_access_mode & AVCU_CDM_PathAccessMode_Group_ExecuteOnly)
            {
                access_mode |= S_IXGRP;
            }

            if(drm_dir_access_mode & AVCU_CDM_PathAccessMode_Other_ReadOnly)
            {
                access_mode |= S_IROTH;
            }

            if(drm_dir_access_mode & AVCU_CDM_PathAccessMode_Other_WriteOnly)
            {
                access_mode |= S_IWOTH;
            }

            if(drm_dir_access_mode & AVCU_CDM_PathAccessMode_Other_ExecuteOnly)
            {
                access_mode |= S_IXOTH;
            }

            /* Setting default as Read Write for Owner */
            if(access_mode == 0)
            {
                access_mode = S_IRUSR | S_IWUSR;
            }

            AVCU_CDM_DIAG_LOG_INFO(("Request to create DRM Directory Path of length [%d] and Access [0x%x]",
                                    drm_dir_len, access_mode));

            /* If the path ends with /, truncate the same */
            if(p_temp_drm_dir[drm_dir_len - 1] == '/')
            {
                p_temp_drm_dir[drm_dir_len - 1] = 0;
            }

            /* Create Directory from one level above Root level till last but one */
            for(p_temp_path = p_temp_drm_dir + 1;
                (*p_temp_path && call_status == AVCU_CDM_API_STATUS_OK);
                p_temp_path++)
            {
                if(*p_temp_path == '/')
                {
                    *p_temp_path = 0;
                    call_status = makeDirectory(p_temp_drm_dir, access_mode);
                    *p_temp_path = '/';
                }
            }

            /* Create Directory last level */
            if(call_status == AVCU_CDM_API_STATUS_OK)
            {
                call_status = makeDirectory(p_temp_drm_dir, access_mode);
            }

            if(call_status == AVCU_CDM_API_STATUS_OK)
            {
                AVCU_CDM_DIAG_LOG_INFO(("Successfully created DRM Directory Path [%s]", drm_directory));
                return_status = AVCU_CDM_API_STATUS_OK;
            }
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(return_status);
    return return_status;
}


/* ********************************************************************
 * class: CdmPlayReadySession
 * *********************************************************************/
CdmPlayReadySession::CdmPlayReadySession()
{
    initialize_object();
}


/* ********************************************************************
 * class: CdmPlayReadySession
 * *********************************************************************/
CdmPlayReadySession::CdmPlayReadySession(CdmMediaKeySystemType mediaKeySystemType)
{
    initialize_object();
    m_mediaKeySytemType = mediaKeySystemType;
}

void CdmPlayReadySession::initialize_object()
{
    uint32_t index = 0U;
    void     *pMediaKeyCallback = NULL;
    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmPlayReadySession::CdmPlayReadySession");

    m_playReadyData.m_initData = NULL;
    m_playReadyData.m_initDataLength = 0U;
    m_playReadyData.m_appDataHandle = SYSTEMSTRING_NULL_HANDLE;
    m_currentStateId = CdmDecrypterStateId_Last;
    m_playReadyData.m_cdmSessionCallback = NULL;
    m_CMediaKeySession = NULL;
    m_CMediaKeySession_nfx = NULL;

    for(index = CdmDecrypterStateId_Start; index < CdmDecrypterStateId_Last; index++)
    {
        m_StateList[index] = NULL;
    }

    if(NULL == (pMediaKeyCallback = (MediaKeyCallback*)AVCU_CDM_MEM_malloc(sizeof(MediaKeyCallback))))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Failed to allocate memory for MediaKeyCallback"));
    }
    else
    {
        if(NULL == (m_MediaKeyCallback = new(pMediaKeyCallback) MediaKeyCallback()))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("MediaKeyCallback instance creation failed"));
        }
        else
        {
           m_MediaKeyCallback->SetKeyState(KEY_UNDEF);
        }
    }

    m_drmStoragePath = NULL;
    AVCU_CDM_DIAG_LOG_FN_EXIT(0U);

    return;
}



/* getMediaKeySystemType map the media key system (SYSTEMSTRING_Handle type) into CdmMediaKeySystemType Enum */
static SYSTEM_STATUS getAppData(const SYSTEMSTRING_Handle AppDataSystemHandle, uint8_t *AppData, uint8_t *AppDataSize)
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_ERROR;
    uint8_t appdatasize = 0;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("getAppData");

    if((AppDataSystemHandle == SYSTEMSTRING_NULL_HANDLE) || (AppData == NULL))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("mediaKeySystemHandle(0x%x) pMediaKeySystemType(0x%x) invalid", AppDataSystemHandle, AppData));
    }
    /* Check if media key system is supported */
    else if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_GetBytes(AppDataSystemHandle,
                                                              SYSTEMSTRING_ENCODING_ISO_8859_1,
                                                              AVCU_CDM_MAX_NAME_LEN,
                                                              (uint32_t *)AppDataSize,
                                                              AppData))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AppDataSystemHandle(0x%x) invalid", AppDataSystemHandle));
    }
    else
    {
        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}


/* memory for the mediaKeySystemHandle, initDataHandle and appDataHandle has to be free by the caller AVCU_CDM_SVR_HandleMsg() if this fails */

SYSTEM_STATUS CdmPlayReadySession::CreateSession(
                                                AVCU_CDM_API_INSTANCE_HANDLE    cdmInstanceHandle,
                                                const uint8_t                   *initData,
                                                uint32_t                        initDataLength,
                                                const SYSTEMSTRING_Handle       appDataHandle)
{
    SYSTEM_STATUS   status, return_status = AVCU_CDM_API_STATUS_ERROR;
    uint32_t        index = 0U;
    CdmInstance     *pCdmInstance = NULL;
    void *pCMediaKeySession = NULL;
    uint8_t            AppData[AVCU_CDM_MAX_NAME_LEN];
    uint8_t        AppDataSize;
    DRM_RESULT dr = DRM_SUCCESS;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmPlayReadySession::CreateSession");
    do
    {
        if( (initData == NULL) || (cdmInstanceHandle == 0U) )
        {
            AVCU_CDM_DIAG_LOG_ERROR(("initData(%p) invalid, or invalid cdmInstanceHandle: 0x%x", initData, cdmInstanceHandle));
            break;
        }
        /* Retrieve the CdmInstance from the cdmInstanceHandle */
        if(NULL == (pCdmInstance = GetCdmInstance(cdmInstanceHandle)))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("CdmInstance not found for handle (0x%x)", cdmInstanceHandle));
            break;
        }

        if(m_mediaKeySytemType == CdmMediaKeySystemType_PlayReady)
        {
            if(NULL == (m_drmStoragePath = (char *)AVCU_CDM_MEM_malloc(sizeof(char) * AVCU_CDM_PLAYREADY_DRM_STORAGE_FILENAME_MAX_LEN)))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Memory allocation for PlayReady DRM storage path failed"));
                break;
            }
            if(AVCU_CDM_API_STATUS_OK != (status = getPlayReadyDrmStoragePath(m_drmStoragePath, AVCU_CDM_PLAYREADY_DRM_STORAGE_FILENAME_MAX_LEN)))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Retrieve PlayReady DRM storage path failed  (0x%x)", status));
                break;
            }
            if(NULL == (pCMediaKeySession = AVCU_CDM_MEM_malloc(sizeof(CMediaKeySession))))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to allocate memory for CMediaKeySession"));
                break;
            }
            if(NULL == (m_CMediaKeySession = new(pCMediaKeySession) CMediaKeySession()))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("CMediaKeySession instance creation failed"));
                break;
            }
            if ( AVCU_CDM_API_STATUS_OK != getAppData(appDataHandle, AppData, &AppDataSize) )
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to copy AppData"));
                break;
            }
            if(CDMi_SUCCESS != (dr = m_CMediaKeySession->Init(initData, initDataLength, AppData, (uint32_t)AppDataSize, m_drmStoragePath)))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("CMediaKeySession init 0x%x", dr));
                break;
            }
        }
        else if(m_mediaKeySytemType == CdmMediaKeySystemType_Netflix_PlayReady)
        {
            if(NULL == (pCMediaKeySession = AVCU_CDM_MEM_malloc(sizeof(CMediaKeySession_NFX))))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to allocate memory for CMediaKeySession"));
                break;
            }
            if(NULL == (m_CMediaKeySession_nfx = new(pCMediaKeySession) CMediaKeySession_NFX()))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("CMediaKeySession instance creation failed"));
                break;
            }
            if ( AVCU_CDM_API_STATUS_OK != getAppData(appDataHandle, AppData, &AppDataSize) )
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to copy AppData"));
                break;
            }
            if(CDMi_SUCCESS != (dr = m_CMediaKeySession_nfx->Init(initData, initDataLength, AppData, (uint32_t)AppDataSize, m_drmStoragePath)))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("CMediaKeySession init 0x%x", dr));
                break;
            }
        }

        if(m_MediaKeyCallback == NULL)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("m_MediaKeyCallback is NULL"));
            break;
        }
        if(m_MediaKeyCallback->GetKeyState() != KEY_UNDEF)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Invalid key state"));
            break;
        }
        else if ( AVCU_API_STATUS_OK != AVCU_COMMON_MutexInit(&m_PlayreadyDecrypterSessionMutex))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("m_PlayreadyDecrypterSessionMutex Init failed"));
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
                m_playReadyData.m_initData = initData;
                m_playReadyData.m_initDataLength = initDataLength;
                m_playReadyData.m_appDataHandle = appDataHandle;

                AVCU_CDM_DIAG_LOG_INFO(("m_appDataHandle(0x%x)", m_playReadyData.m_appDataHandle));
                AVCU_CDM_DIAG_LOG_INFO(("PlayReady DRM storage path: %s", m_drmStoragePath));

                m_MediaKeyCallback->SetKeyState(KEY_INIT);
                return_status = AVCU_CDM_API_STATUS_OK;
            }
        }

        if(return_status != AVCU_CDM_API_STATUS_OK)
        {
            if(NULL != m_drmStoragePath)
            {
                (void)AVCU_CDM_MEM_free(m_drmStoragePath);
                m_drmStoragePath = NULL;
            }
            if(NULL != m_CMediaKeySession)
            {
                //this check is necessary as we do not want to call Close() if Init() fails
                if(dr == DRM_SUCCESS)
                {
                    m_CMediaKeySession->Close();
                }
                (void)AVCU_CDM_MEM_free((void*)m_CMediaKeySession);
                m_CMediaKeySession = NULL;
            }
            if(NULL != m_CMediaKeySession_nfx)
            {
                //this check is necessary as we do not want to call Close() if Init() fails
                if(dr == DRM_SUCCESS)
                {
                    m_CMediaKeySession_nfx->Close();
                }
                (void)AVCU_CDM_MEM_free((void*)m_CMediaKeySession_nfx);
                m_CMediaKeySession_nfx= NULL;
            }
        }
    }while(0);
    
    AVCU_CDM_DIAG_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS CdmPlayReadySession:: SetServiceCertificate(
                                                            AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo,
                                                            AVCU_CDM_API_SERVICE_CERT_RESPONSE_DATA *response_data)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmPlayReadySession::SetServiceCertificate");

    /* nothing to be done for now */

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

SYSTEM_STATUS CdmPlayReadySession:: UpdateServiceCertificate(
                                                            AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo,
                                                            uint32_t httpCode,
                                                            AVCU_CDM_API_SERVICE_CERT_RESPONSE_DATA *response_data)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmPlayReadySession::UpdateServiceCertificate");

    /* nothing to be done for now */

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

SYSTEM_STATUS CdmPlayReadySession::UpdateProvisioningResponse(
                            const uint8_t*                  provisioningResponseData,
                            uint32_t                        provisioningResponseLength,
                            AVCU_CDM_API_SessionCallback    cdmSessionCallback,
                            AVCU_CDM_API_EventType          *pEventType,
                            ACVU_CDM_RAW_DATA              *pLicenseRequest,
                            uint32_t                                    *cdm_status)
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmPlayReadySession::UpdateProvisioningResponse");

    /* nothing to be done for now */

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

SYSTEM_STATUS CdmPlayReadySession::TriggerSessionResponseCb(
                            AVCU_CDM_API_EventType eventType,
                            uint8_t *cdmResponseMsg,
                            uint32_t cdmResponseMsgSize)
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmPlayReadySession::SendCDMResponse");

    /* nothing to be done for now */

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

/* memory for the initDataHandle and appDataHandle has to be free by the caller if this fails */

SYSTEM_STATUS CdmPlayReadySession::RequestLicense(
                                                uint8_t                             ui8LDL,
                                                const AVCU_CDM_API_SessionCallback  cdmSessionCallback,
                                                AVCU_CDM_API_EventType              *pEventType,
                                                ACVU_CDM_RAW_DATA                   *pLicenseRequest)
{
    SYSTEM_STATUS  status = AVCU_CDM_API_STATUS_ERROR;
    uint8_t             *keymsg = NULL;
    uint32_t            keylen = 0u;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("m_playReadyData::RequestLicense");

    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    if( (cdmSessionCallback == NULL) || (pLicenseRequest == NULL) || (pEventType == NULL) )
    {
        AVCU_CDM_DIAG_LOG_ERROR((" Invalid params "));
    }
    else if(m_CMediaKeySession == NULL && m_CMediaKeySession_nfx == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("m_CMediaKeySession and m_CMediaKeySession_nfx are NULL"));
    }
    else if(m_MediaKeyCallback == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("m_MediaKeyCallback is NULL"));
    }
    else if(m_MediaKeyCallback->GetKeyState() != KEY_INIT)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid key state"));
    }
    else
    {
        int cdm_session_locked = 0;
        if ( m_pCdmInstance != NULL )
        {
            if (m_pCdmInstance->LockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK )
            {
                cdm_session_locked = 1;
                AVCU_CDM_DIAG_LOG_INFO(("CdmPlayReadySession::RequestLicense => Lock"));
            }
        }
        AVCU_CDM_DIAG_LOG_INFO(("CdmPlayReadySession::RequestLicense => Enter m_CMediaKeySession->Run\n"));

        if(m_mediaKeySytemType == CdmMediaKeySystemType_Netflix_PlayReady)
        {
            AVCU_CDM_DIAG_LOG_INFO(("CdmPlayReadySession::RequestLicense => Enter m_CMediaKeySession_nfx->Run\n"));
            m_CMediaKeySession_nfx->Run(ui8LDL, m_MediaKeyCallback);
            AVCU_CDM_DIAG_LOG_INFO(("CdmPlayReadySession::RequestLicense => Exit m_CMediaKeySession_nfx->Run\n"));
        }
        else
        {
            AVCU_CDM_DIAG_LOG_INFO(("CdmPlayReadySession::RequestLicense => Enter m_CMediaKeySession->Run\n"));
            m_CMediaKeySession->Run(ui8LDL, m_MediaKeyCallback);
            AVCU_CDM_DIAG_LOG_INFO(("CdmPlayReadySession::RequestLicense => Exit m_CMediaKeySession->Run\n"));
        }

        if (cdm_session_locked == 1 )
        {
            if ( m_pCdmInstance->UnLockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK )
            {
                AVCU_CDM_DIAG_LOG_INFO(("CdmPlayReadySession::RequestLicense => Unlock"));
            }
        }

        AVCU_CDM_DIAG_LOG_INFO(("CdmPlayReadySession::RequestLicense => Exit m_CMediaKeySession->Run\n"));

        switch(m_MediaKeyCallback->GetKeyState())
        {
            case KEY_PENDING:
                m_MediaKeyCallback->GetKeyMessage(&keymsg, &keylen);
                if(keymsg != NULL && keylen > 0u)
                {
                    pLicenseRequest->pData = keymsg;
                    pLicenseRequest->size = keylen;

                    *pEventType = AVCU_CDM_API_EventType_KeyMessage;
                    status = AVCU_CDM_API_STATUS_OK;
                    AVCU_CDM_DIAG_LOG_INFO((" Actual Request Created '%s' len %u ", pLicenseRequest->pData, pLicenseRequest->size));
                }
                else
                {
                    *pEventType = AVCU_CDM_API_EventType_KeyError;
                    AVCU_CDM_DIAG_LOG_ERROR(("MediaKeyCallback::GetKeyMessage failed"));
                }
                break;
            case KEY_READY:
                *pEventType = AVCU_CDM_API_EventType_KeyReady;
            status = AVCU_CDM_API_STATUS_OK;
                AVCU_CDM_DIAG_LOG_INFO((" No license request created as the event type is key ready, this means keys already exist in the key table "));
                break;
            case KEY_ERROR:
                *pEventType = AVCU_CDM_API_EventType_KeyError;
                if(m_mediaKeySytemType == CdmMediaKeySystemType_Netflix_PlayReady)
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("m_CMediaKeySession_nfx->Run failed"));
                }
                else
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("m_CMediaKeySession->Run failed"));
                }
                break;
            default:
                *pEventType = AVCU_CDM_API_EventType_KeyError;
                break;
        }
    }

    /* Set to known values on error */
    if(status != AVCU_CDM_API_STATUS_OK && pEventType != NULL)
    {
        *pEventType = AVCU_CDM_API_EventType_KeyError;
    }

    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);
    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}


/* memory for the license data handle has to be free by the handle if this fails */

SYSTEM_STATUS CdmPlayReadySession::UpdateDecrypter(
                                                const uint8_t*                  licenseData,
                                                uint32_t                        licenseLength,
                                                AVCU_CDM_API_SessionCallback    cdmSessionCallback,
                                                AVCU_CDM_API_EventType          *pEventType,
                                                ACVU_CDM_RAW_DATA              *pSessionID,
                                                uint32_t                                     *cdmStatus)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    uint8_t             *keymsg = NULL;
    uint32_t            keylen = 0u;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmPlayReadySession::UpdateDecrypter");
    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_PARAMS(("UpdateDecrypter(): lic: %d, %p", licenseLength, licenseData));

    if( (licenseData == NULL) ||
        (cdmSessionCallback == NULL) || (licenseLength == 0U) ||
        (pEventType ==  NULL) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid params"));
    }
    else if(m_MediaKeyCallback == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("m_MediaKeyCallback is NULL"));
    }
    else if(m_MediaKeyCallback->GetKeyState() != KEY_PENDING)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid key state"));
    }
    else
    {
        int cdm_session_locked = 0;
        if ( m_pCdmInstance != NULL )
        {
            if ( m_pCdmInstance->LockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK )
            {
                cdm_session_locked = 1;
                AVCU_CDM_DIAG_LOG_INFO(("CdmPlayReadySession::UpdateDecrypter => Lock"));
            }
        }
        /*  Invoke Playready Update */
        if(m_mediaKeySytemType == CdmMediaKeySystemType_Netflix_PlayReady)
        {
            m_CMediaKeySession_nfx->Update(licenseData, licenseLength);
        }
        else
        {
            m_CMediaKeySession->Update(licenseData, licenseLength);
        }

        if (cdm_session_locked == 1 )
        {
            if ( m_pCdmInstance->UnLockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK )
            {
                AVCU_CDM_DIAG_LOG_INFO(("CdmPlayReadySession::UpdateDecrypter => Unlock"));
            }
        }
        status = AVCU_CDM_API_STATUS_OK;
    }

    if(AVCU_CDM_API_STATUS_OK == status)
    {
        /*  Update EventType based on Key State returned */
        switch(m_MediaKeyCallback->GetKeyState())
        {
            case KEY_READY:
                m_MediaKeyCallback->GetKeyMessage(&keymsg, &keylen);
                if(keymsg != NULL && keylen > 0u)
                {
                    if (pSessionID != NULL )
                    {
                        pSessionID->pData = keymsg;
                        pSessionID->size = keylen;
                        AVCU_CDM_DIAG_LOG_INFO((" Actual Request Created '%s' len %u ", pSessionID->pData, pSessionID->size));
                    }

                    status = AVCU_CDM_API_STATUS_OK;
                }
                else
                {
                    *pEventType = AVCU_CDM_API_EventType_KeyError;
                    AVCU_CDM_DIAG_LOG_ERROR(("MediaKeyCallback::GetKeyMessage failed"));
                }
                *pEventType = AVCU_CDM_API_EventType_KeyReady;
                AVCU_CDM_DIAG_LOG_INFO(("Update is successful"));
                break;
            case KEY_ERROR:
                pSessionID->pData = NULL;
                pSessionID->size = 0;
                if(m_mediaKeySytemType == CdmMediaKeySystemType_Netflix_PlayReady)
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("m_CMediaKeySession_nfx->Update failed"));
                }
                else
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("m_CMediaKeySession->Update failed"));
                }
        *pEventType = AVCU_CDM_API_EventType_KeyError;
                status = AVCU_CDM_API_STATUS_ERROR;
                break;
            default:
                AVCU_CDM_DIAG_LOG_ERROR(("Unknown Key State"));
        *pEventType = AVCU_CDM_API_EventType_KeyError;
                break;
    }
    }
    else
    {
        /**/
    }

    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);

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

SYSTEM_STATUS CdmPlayReadySession::CloseDecrypter()
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmPlayReadySession::CloseDecrypter");

    /* nothing to be done for now */
    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

SYSTEM_STATUS CdmPlayReadySession::RemoveDecrypter(void)
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS   systemstring_status = SYSTEMSTRING_STATUS_OK;
    int cdm_session_locked = 0, playready_decrypter_session_locked = 0;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmPlayReadySession::RemoveDecrypter");
    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    if ( m_currentStateId == CdmDecrypterStateId_Close )
    {
        /* session already closed */
        return AVCU_CDM_API_STATUS_ERROR;
    }

    /* Close and free MediaKeySession */
        if ( AVCU_COMMON_MutexLock(&m_PlayreadyDecrypterSessionMutex) == AVCU_API_STATUS_OK )
            playready_decrypter_session_locked = 1;

        if ( m_pCdmInstance != NULL )
        {
            if (m_pCdmInstance->LockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK )
            {
                cdm_session_locked = 1;
                AVCU_CDM_DIAG_LOG_INFO(("CdmPlayReadySession::RemoveDecrypter => Lock"));
            }
        }
    
    /* Close and free MediaKeySession. Only one of either m_CMediaKeySession or m_CMediaKeySession_nfx should
       be valid. They are used mutually exclusive*/
    if(NULL != m_CMediaKeySession)
    {
        m_CMediaKeySession->~CMediaKeySession();
        (void)AVCU_CDM_MEM_free((void*)m_CMediaKeySession);
        m_CMediaKeySession = NULL;
    }
    if(NULL != m_CMediaKeySession_nfx)
    {
        m_CMediaKeySession_nfx->~CMediaKeySession_NFX();
        (void)AVCU_CDM_MEM_free((void*)m_CMediaKeySession_nfx);
        m_CMediaKeySession_nfx = NULL;
    }
    

        if (cdm_session_locked == 1 )
        {
            if (m_pCdmInstance->UnLockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK )
            {
                AVCU_CDM_DIAG_LOG_INFO(("CdmPlayReadySession::RemoveDecrypter => Unlock"));
            }
        }

        if (playready_decrypter_session_locked == 1 )
            AVCU_COMMON_MutexUnlock(&m_PlayreadyDecrypterSessionMutex);

    if(m_MediaKeyCallback != NULL)
    {
        m_MediaKeyCallback->~MediaKeyCallback();
        (void)AVCU_CDM_MEM_free((void*)m_MediaKeyCallback);
        m_MediaKeyCallback = NULL;
    }

    /* destroy all the system handles here */
    if(m_playReadyData.m_initData != NULL)
    {
        AVCU_CDM_MEM_free((void*)m_playReadyData.m_initData);
        m_playReadyData.m_initData = NULL;
        m_playReadyData.m_initDataLength = 0U;
    }

    if(m_playReadyData.m_appDataHandle != SYSTEMSTRING_NULL_HANDLE)
    {
        systemstring_status |= SYSTEMSTRING_Destroy(m_playReadyData.m_appDataHandle);
        m_playReadyData.m_appDataHandle = SYSTEMSTRING_NULL_HANDLE;
    }

    m_playReadyData.m_cdmSessionCallback = NULL;

    if(NULL != m_drmStoragePath)
    {
        AVCU_CDM_MEM_free(m_drmStoragePath);
        m_drmStoragePath = NULL;
    }

    if ( AVCU_API_STATUS_OK != AVCU_COMMON_MutexDestroy(&m_PlayreadyDecrypterSessionMutex))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("m_PlayreadyDecrypterSessionMutex Destroy failed"));
    }

    if(SYSTEMSTRING_STATUS_OK != systemstring_status)
    {
        status = AVCU_CDM_API_STATUS_ERROR;
    }

    m_currentStateId = CdmDecrypterStateId_Close;

    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);

    status = AVCU_CDM_API_STATUS_OK;
    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

SYSTEM_STATUS CdmPlayReadySession::Decrypt(const ACVU_CDM_RAW_DATA *kid,
                            const uint8_t           *pCiphertext,
                            const uint32_t          ciphertextLen,
                            const ACVU_CDM_RAW_DATA *iv,
                            uint8_t                 *pCleartext)
{
    SYSTEM_STATUS return_status = AVCU_CDM_API_STATUS_ERROR;
    DRM_RESULT dr = DRM_SUCCESS;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmPlayReadySession::Decrypt");
    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_INFO_PRINT_HEX("KID: ", kid->pData, kid->size);

    if(pCiphertext != pCleartext)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("PlayReady expects in-place decryption, pCiphertext and pCleartext are mismatching"));
    }
    // Now it's safe to call decrypt in-place decryption
    else 
    {
        int cdm_session_locked = 0, playready_decrypter_session_locked = 0;

        if ( AVCU_COMMON_MutexLock(&m_PlayreadyDecrypterSessionMutex) == AVCU_API_STATUS_OK )
            playready_decrypter_session_locked = 1;

        if ( m_pCdmInstance != NULL )
        {
            /* Lock this mutex, only when there is appcontext access, otherwise not required.
               If PlayReadyDRMSessionState is not in ActiveDecryptionState state, then 
               appcontext need to be accessd for binding, so lock is required */
            if (m_CMediaKeySession_nfx->GetPlayReadyDRMSessionState() != ActiveDecryptionState)
            {
                if (m_pCdmInstance->LockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK)
                {
                  cdm_session_locked = 1;
                  AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession Decrypt ==> Lock"));
                }
            }
        }
        if(m_CMediaKeySession != NULL)
        {
            if(CDMi_SUCCESS != (dr = m_CMediaKeySession->Decrypt(NULL, 0, iv->pData, AVCU_CDM_PLAYREADY_IV_SZ_OUT,
                                                                      pCleartext, ciphertextLen, NULL, 0)))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("CMediaKeySession Decrypt failed, status 0x%x", dr));
                return_status = ConvertDRMErrorCodeToAVCUErrorCode ( dr );
            }
            
            else
            {
                AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession Decrypt succeeded"));
                return_status = AVCU_CDM_API_STATUS_OK;
            }
        }
        else if(m_CMediaKeySession_nfx != NULL)
        {
            if(CDMi_SUCCESS != (dr = m_CMediaKeySession_nfx->Decrypt(NULL, 0, iv->pData, AVCU_CDM_PLAYREADY_IV_SZ_OUT,
                                                                      pCleartext, ciphertextLen, NULL, 0)))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("CMediaKeySession_nfx Decrypt failed, status 0x%x", dr));
                return_status = ConvertDRMErrorCodeToAVCUErrorCode ( dr );
            }
            
            else
            {
                AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_nfx Decrypt succeeded"));
                return_status = AVCU_CDM_API_STATUS_OK;
            }
        }
        else
        {
            AVCU_CDM_DIAG_LOG_ERROR(("No Mediakey session to perform decrypt"));
        }

        if (cdm_session_locked == 1 )
        {
            if (m_pCdmInstance->UnLockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK )
            {
                AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession Decrypt ==> Unlock"));
            }
        }

        if (playready_decrypter_session_locked == 1 )
            AVCU_COMMON_MutexUnlock(&m_PlayreadyDecrypterSessionMutex);
    }

    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_FN_EXIT(return_status);
    return return_status;

}

SYSTEM_STATUS DecryptSubSample(const ACVU_CDM_RAW_DATA *kid,
                            const uint8_t           *pCiphertext,
                            const uint32_t          ciphertextLen,
                            const ACVU_CDM_RAW_DATA *iv,
                            uint8_t                 *pCleartext,
                            AVCU_CDM_API_SUBSAMPLE_INFO subsample_info)
{
    return AVCU_CDM_API_STATUS_NOT_SUPPORTED;
}

bool CdmPlayReadySession::SessionExists(const uint8_t *initData,
                                       uint32_t initDataLength)
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmPlayReadySession::SessionExists");
    bool ret = false;

    if(initData == NULL || initDataLength == 0)
    {
        /* do nothing */
    }
    else if((m_playReadyData.m_initDataLength == initDataLength) && (memcmp(m_playReadyData.m_initData, initData, initDataLength) == 0))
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

void CdmPlayReadySession::handleEvent(CdmDecrypterSessionEvent event, const uint8_t *pEventData, uint32_t eventDataLen)
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmPlayReadySession::handleEvent");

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

bool CdmPlayReadySession::IsKIDSupported(const ACVU_CDM_RAW_DATA *kid)
{
    bool kIdsMatch = false;
    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmPlayReadySession::IsKIDSupported");

    if(kid != NULL)
    {
        if(m_mediaKeySytemType == CdmMediaKeySystemType_Netflix_PlayReady)
        {
            kIdsMatch = m_CMediaKeySession_nfx->CompareKidAndSessionState(kid->pData, kid->size, ActiveDecryptionState);
            if (kIdsMatch != true )
            {
                kIdsMatch = m_CMediaKeySession_nfx->CompareKidAndSessionState(kid->pData, kid->size, InactiveDecryptionState);
            }
        }
        else
        {
            kIdsMatch = m_CMediaKeySession->CompareKidAndSessionState(kid->pData, kid->size, InactiveDecryptionState);
        
            if (kIdsMatch != true )
            {
                kIdsMatch = m_CMediaKeySession->CompareKidAndSessionState(kid->pData, kid->size, ActiveDecryptionState);
            }
        }
    }
    else
    {
        AVCU_CDM_DIAG_LOG_ERROR(("kid is null (%p)", kid));
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(kIdsMatch);
    return kIdsMatch;
}

CdmPlayReadySession::~CdmPlayReadySession()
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
}

/* ********************************************************************
 * class: MediaKeyCallback
 * *********************************************************************/
void MediaKeyCallback::OnKeyReady()
{
    m_KeyState = KEY_READY;
}

void MediaKeyCallback::OnKeyError(int16_t f_nError, CDMi_RESULT f_crSysError)
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("MediaKeyCallback::OnKeyError");

    AVCU_CDM_DIAG_LOG_ERROR(("f_nError: %d, f_crSysError: 0x%08x", f_nError, f_crSysError));

    m_KeyState = KEY_ERROR;
}

void MediaKeyCallback::OnKeyMessage(const uint8_t *f_pbKeyMessage, uint32_t f_cbKeyMessage, char *f_pszUrl)
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("MediaKeyCallback::OnKeyMessage");

    if(f_pbKeyMessage != NULL && f_cbKeyMessage > 0)
    {
        m_KeyMsg = (uint8_t *)AVCU_CDM_MEM_malloc(f_cbKeyMessage);
        if(m_KeyMsg != NULL)
        {
            memcpy(m_KeyMsg, f_pbKeyMessage, (size_t)f_cbKeyMessage);
            m_KeyLength = f_cbKeyMessage;
            m_KeyState = KEY_PENDING;
        }
        else
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Out of memory"));
        }
    }
    else
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid Param"));
    }
    AVCU_CDM_DIAG_LOG_FN_EXIT(0);
}

/* Memory for m_KeyMsg transferred to caller, caller to free it */
void MediaKeyCallback::GetKeyMessage(uint8_t **km, uint32_t *kl)
{
    /* Transfer the ownership to the caller */
    *km = m_KeyMsg;
    *kl = m_KeyLength;

    m_KeyMsg = NULL;
    m_KeyLength = 0U;
}

void MediaKeyCallback::Close()
{
    if(m_KeyMsg != NULL)
    {
        (void)AVCU_CDM_MEM_free(m_KeyMsg);
        m_KeyMsg = NULL;
        m_KeyLength = 0U;
    }
}

MediaKeyCallback::~MediaKeyCallback()
{
    Close();
}

