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
extern "C" {
#include <string.h>
#include "diag_log.h"
#include "memman_api.h"
#include "systemconfig.h"

#include "avcu_cdm_common.h"
#include "avcu_cdm_api.h"

/** AVCU CDM Server segment ID for DIAG */
extern  uint32_t                gAvcuCdmSegmentId;
#define AVCU_CDM_DIAG_SEG_ID    gAvcuCdmSegmentId

}
#include <new>
#include "avcu_cdm_clearkey.hpp"
#include "avcu_cdm_decrypter.hpp"
#include "avcu_cdm_vgcdrm.hpp"

#ifdef FEATURE_DASH_WIDEVINE_DRM
#include "avcu_cdm_widevine.hpp"
#endif

#ifdef FEATURE_NETFLIX_PLAYREADY_DRM
#include "avcu_cdm_playready.hpp"
#endif

using namespace CDMCPP;


CdmDecrypterFactory *CdmDecrypterFactory::m_factoryInstance = NULL;

CdmDecrypterFactory * CdmDecrypterFactory::GetCdmDecrypterFactoryInstance(void)
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmDecrypterFactory::GetCdmDecrypterFactoryInstance");

    if(!m_factoryInstance)
    {
        void* temp_p = NULL;

        temp_p = AVCU_CDM_MEM_malloc(sizeof(CdmDecrypterFactory));
        if (temp_p != NULL)
        {
            m_factoryInstance = new(temp_p) CdmDecrypterFactory;
            AVCU_CDM_DIAG_LOG_INFO(("DecrypterFactorySessionHandle: m_factoryInstance=0x%x created", m_factoryInstance));
        }
        else
        {
            AVCU_CDM_DIAG_LOG_ERROR(("DecrypterFactorySessionHandle: unable to allocate memory"));
        }
    }
    else
    {
        /* instance already created, hence return the instance */
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(0U);
    return m_factoryInstance;
}

SYSTEM_STATUS CdmDecrypterFactory::DestroyCdmDecrypterFactoryInstance(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("DestroyCdmDecrypterFactoryInstance");

    if(m_factoryInstance == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("m_factoryInstance is NULL"));

        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("Destroying m_factoryInstance: 0x%x", m_factoryInstance));

        if(m_factoryInstance != NULL)
        {
            m_factoryInstance->~CdmDecrypterFactory();
            (void)AVCU_CDM_MEM_free((void*)m_factoryInstance);
            m_factoryInstance = NULL;
        }
    }


    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}


SYSTEM_STATUS CdmDecrypterFactory::CreateAndSaveSessionHandle(const AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                                                CdmDecrypterSession *decrypterSessionObj,
                                                                CdmMediaKeySystemType mediaKeySystemType,
                                                                AVCU_CDM_API_DECRYPTER_HANDLE *pcdmDecrypterHandle)
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_ERROR;
    uint32_t        index = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmDecrypterFactory::CreateAndSaveSessionHandle");

    if(decrypterSessionObj == NULL || pcdmDecrypterHandle == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid params"));
    }
    else
    {
        for(index = 0U; index < MAX_CDM_SESSION_INSTANCES; index++)
        {
            if(m_factoryInfoObj[index].m_sessionHandle == 0)
            {
                AVCU_CDM_DIAG_LOG_INFO(("Found a slot(%u) to store the session handles (m_numOfsessionObj: %u)", index, m_numOfsessionObj));
                break;
            }
        }

        if(index == MAX_CDM_SESSION_INSTANCES)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("No more free slots to store the session handles, reached %d",index));
        }
        else
        {
            m_factoryInfoObj[index].m_sessionHandle = AVCU_CDM_SESSION_INSTANCE_HANDLE(mediaKeySystemType, index);
            m_factoryInfoObj[index].m_cdmDecrypterSessionObj = decrypterSessionObj;
            m_factoryInfoObj[index].m_mediaKeySystemType = mediaKeySystemType;
            m_factoryInfoObj[index].m_cdmInstanceHandle = cdmInstanceHandle;
            m_numOfsessionObj++;
            *pcdmDecrypterHandle = m_factoryInfoObj[index].m_sessionHandle;
            status = AVCU_CDM_API_STATUS_OK;

            AVCU_CDM_DIAG_LOG_INFO(("CreateAndSaveSessionHandle(): CdmDecrypterHandle: 0x%x, cdmDecrypterSessionObj 0x%x cdmInstanceHandle: 0x%x, index: %d", m_factoryInfoObj[index].m_sessionHandle, m_factoryInfoObj[index].m_cdmDecrypterSessionObj, cdmInstanceHandle, index));
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}


SYSTEM_STATUS CdmDecrypterFactory::GetSessionInstance(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle, CdmDecrypterSession **pDecrypterSession, AVCU_CDM_API_INSTANCE_HANDLE *pcdmInstanceHandle)
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_ERROR;
    uint32_t        index = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmDecrypterFactory::GetSessionInstance");

    if((cdmDecrypterHandle == 0U) || (pDecrypterSession == NULL))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid params for CdmDecrypterHandle: 0x%x", cdmDecrypterHandle));
    }
    else
    {
        for(index = 0U; index < MAX_CDM_SESSION_INSTANCES; ++index)
        {
            if(m_factoryInfoObj[index].m_sessionHandle == cdmDecrypterHandle)
            {
                break;
            }
        }

        if(index >= MAX_CDM_SESSION_INSTANCES)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("CdmDecrypterHandle: 0x%x does not match the stored items", cdmDecrypterHandle));
        }
        else
        {
            if(pcdmInstanceHandle)
            {
                *pcdmInstanceHandle = m_factoryInfoObj[index].m_cdmInstanceHandle;
            }

            *pDecrypterSession = m_factoryInfoObj[index].m_cdmDecrypterSessionObj;
            AVCU_CDM_DIAG_LOG_INFO(("CdmDecrypterHandle: 0x%x, found session obj: 0x%x", cdmDecrypterHandle, *pDecrypterSession));
            status = AVCU_CDM_API_STATUS_OK;
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

SYSTEM_STATUS CdmDecrypterFactory::DeleteCdmDecrypterFactorySession(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle)
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_ERROR;
    uint32_t        index = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmDecrypterFactory::DeleteCdmDecrypterFactorySession");

    if(cdmDecrypterHandle != 0U)
    {
        for(index = 0U; index < MAX_CDM_SESSION_INSTANCES; index++)
        {
            if(m_factoryInfoObj[index].m_sessionHandle == cdmDecrypterHandle)
            {
                break;
            }
        }

        if(index >= MAX_CDM_SESSION_INSTANCES)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("CdmDecrypterHandle: 0x%x does not match the stored items", cdmDecrypterHandle));
        }
        else
        {
            status = DeleteDecrypterSessionAtIndex(index);
        }
    }
    else
    {
        AVCU_CDM_DIAG_LOG_ERROR(("CdmDecrypterHandle: 0x%x is not valid", cdmDecrypterHandle));
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

SYSTEM_STATUS CdmDecrypterFactory::DeleteDecrypterSessionAtIndex(uint32_t index)
{
    SYSTEM_STATUS status;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmDecrypterFactory::DeleteDecrypterSessionAtIndex");

    AVCU_CDM_DIAG_LOG_INFO(("Deleting CdmDecrypterHandle: 0x%x, session obj: 0x%x, index: %u m_numOfsessionObj %u",
        m_factoryInfoObj[index].m_sessionHandle, m_factoryInfoObj[index].m_cdmDecrypterSessionObj, index, m_numOfsessionObj));

    if(m_factoryInfoObj[index].m_cdmDecrypterSessionObj != NULL)
    {
        m_factoryInfoObj[index].m_cdmDecrypterSessionObj->~CdmDecrypterSession();
        (void)AVCU_CDM_MEM_free((void*)m_factoryInfoObj[index].m_cdmDecrypterSessionObj);
    }
    m_factoryInfoObj[index].m_cdmDecrypterSessionObj = NULL;
    m_factoryInfoObj[index].m_mediaKeySystemType = CdmMediaKeySystemType_Invalid;
    m_factoryInfoObj[index].m_sessionHandle = 0U;
    m_factoryInfoObj[index].m_cdmInstanceHandle = 0;
    m_numOfsessionObj--;

    status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

SYSTEM_STATUS CdmDecrypterFactory::GetCdmDecrypterFactorySession(const AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                                                const CdmMediaKeySystemType mediaKeySystemType,
                                                                const uint8_t* initData,
                                                                uint32_t initDataLength,
                                                                const SYSTEMSTRING_Handle appDataHandle,
                                                                AVCU_CDM_API_DECRYPTER_HANDLE *pDecrypterHandle)
{
    CdmDecrypterSession *cdmDecrypterSessionInstance = NULL;
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle = 0U;
    void* temp_p = NULL;


    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmDecrypterFactory::GetCdmDecrypterFactorySession");

    if((mediaKeySystemType == CdmMediaKeySystemType_Invalid) || (initData == NULL))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("mediaKeySystemType(%d) initDataHandle(%p) invalid",mediaKeySystemType, initData));
    }
    else if (CdmMediaKeySystemType_ClearKey == mediaKeySystemType)
    {
        if( (temp_p = AVCU_CDM_MEM_malloc(sizeof(CdmClearKeySession))) == NULL)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Failed to allocate memory for CdmClearKeySession"));
        }
        else if((cdmDecrypterSessionInstance = new(temp_p) CdmClearKeySession()) == NULL)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("ClearKey Session Creation failed"));
        }
        else
        {
            AVCU_CDM_DIAG_LOG_INFO(("ClearKey Session Created"));
            status = AVCU_CDM_API_STATUS_OK;
        }
    }
#ifdef FEATURE_NETFLIX_PLAYREADY_DRM
    else if (CdmMediaKeySystemType_PlayReady == mediaKeySystemType || CdmMediaKeySystemType_Netflix_PlayReady == mediaKeySystemType)
    {
        if( (temp_p = AVCU_CDM_MEM_malloc(sizeof(CdmPlayReadySession))) == NULL)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Failed to allocate memory for CdmPlayReadySession"));
        }
        else if((cdmDecrypterSessionInstance = new(temp_p) CdmPlayReadySession(mediaKeySystemType)) == NULL)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("PlayReady Session Creation failed"));
        }
        else
        {
            status = AVCU_CDM_API_STATUS_OK;
        }
    }
#endif
#ifdef CDM_ENABLE_VGCDRM
    else if (CdmMediaKeySystemType_VGCDRM == mediaKeySystemType)
    {
        if((temp_p = AVCU_CDM_MEM_malloc(sizeof(CdmVGCDRMSession))) == NULL)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Failed to allocate memory for CdmVGCDRMSession"));
        }
        else
        {
            cdmDecrypterSessionInstance = new(temp_p) CdmVGCDRMSession();
            if (cdmDecrypterSessionInstance == NULL)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to create CdmVGCDRMSession"));
            }
            else
            {
                status = AVCU_CDM_API_STATUS_OK;
            }
        }
    }
#endif /* CDM_ENABLE_VGCDRM */
#ifdef FEATURE_DASH_WIDEVINE_DRM
    else if (CdmMediaKeySystemType_WideVine == mediaKeySystemType)
    {
        if((temp_p = AVCU_CDM_MEM_malloc(sizeof(CdmWideVineSession))) == NULL)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Failed to allocate memory for CdmWideVineSession"));
        }
        else
        {
            cdmDecrypterSessionInstance = new(temp_p) CdmWideVineSession(cdmInstanceHandle);
            if(cdmDecrypterSessionInstance == NULL)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to create CdmWideVineSession"));
            }
            else
            {
                status = AVCU_CDM_API_STATUS_OK;
            }
        }
    }
#endif
    else
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Unexpected mediaKeySystemType: %d", mediaKeySystemType));
    }

    if (status == AVCU_CDM_API_STATUS_OK)
    {
        if(AVCU_CDM_API_STATUS_OK != CreateAndSaveSessionHandle(cdmInstanceHandle, cdmDecrypterSessionInstance, mediaKeySystemType,  &cdmDecrypterHandle))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("CreateAndSaveSessionHandle failed for cdmInstanceHandle: 0x%x", cdmInstanceHandle));

            status = AVCU_CDM_API_STATUS_ERROR;
        }
#ifdef FEATURE_DASH_WIDEVINE_DRM
        else if (AVCU_CDM_API_STATUS_OK != cdmDecrypterSessionInstance->SetDecrypterHandle(cdmDecrypterHandle))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("SetDecrypterHandle failed"));
            status = AVCU_CDM_API_STATUS_ERROR;
        }
#endif /* FEATURE_DASH_WIDEVINE_DRM */
        else if(AVCU_CDM_API_STATUS_OK != cdmDecrypterSessionInstance->CreateSession(cdmInstanceHandle, initData, initDataLength, appDataHandle))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Create session failed for CdmDecrypterHandle: 0x%x, cdmInstanceHandle: 0x%x", cdmDecrypterHandle, cdmInstanceHandle));

            status = AVCU_CDM_API_STATUS_ERROR;
        }
        else
        {
            AVCU_CDM_DIAG_LOG_INFO(("Decrypter Handle created: CdmDecrypterHandle: 0x%x, cdmInstanceHandle: 0x%x", cdmDecrypterHandle, cdmInstanceHandle));
            *pDecrypterHandle = cdmDecrypterHandle;
        }
    }

    if (status != AVCU_CDM_API_STATUS_OK)
    {
        *pDecrypterHandle = 0;

        if( AVCU_CDM_API_STATUS_OK != DeleteCdmDecrypterFactorySession(cdmDecrypterHandle) )
        {
            AVCU_CDM_DIAG_LOG_ERROR(("DeleteCdmDecrypterFactorySession failed: CdmDecrypterHandle: 0x%x", cdmDecrypterHandle));
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}


CdmDecrypterFactory::~CdmDecrypterFactory()
{
    uint32_t index = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmDecrypterFactory::~CdmDecrypterFactory");

    for(index = 0U; index < MAX_CDM_SESSION_INSTANCES; index++)
    {
        if(m_factoryInfoObj[index].m_sessionHandle)
        {
            DeleteDecrypterSessionAtIndex(index);
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(0U);
}

SYSTEM_STATUS CDMCPP::GetCdmDecrypterSessionInstance(const AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle, CdmDecrypterSession ** cdmDecrypterSessionInstance)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    CdmDecrypterFactory *cdmDecrypterFactory = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("GetCdmDecrypterSessionInstance");

    /* in case it fails */
    *cdmDecrypterSessionInstance = NULL;

    if(NULL == (cdmDecrypterFactory = CdmDecrypterFactory::GetCdmDecrypterFactoryInstance()))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("cdmDecrypterFactory (0x%x) is null", cdmDecrypterFactory));
    }
    else if(AVCU_CDM_API_STATUS_OK != cdmDecrypterFactory->GetSessionInstance(cdmDecrypterHandle, cdmDecrypterSessionInstance, NULL))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Could not retrieve session instance for CdmDecrypterHandle: 0x%x", cdmDecrypterHandle));
    }
    else
    {
        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_INFO(("GetCdmDecrypterSessionInstance: CdmDecrypterHandle: 0x%x, cdmDecrypterSessionInstance: 0x%x, status: 0x%x", cdmDecrypterHandle, *cdmDecrypterSessionInstance, status));

    AVCU_CDM_DIAG_LOG_FN_EXIT(0U);

    return status;
}


SYSTEM_STATUS CDMCPP::GetCdmDecrypterSessionInstanceAndCdmInstance(const AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle, CdmDecrypterSession ** cdmDecrypterSessionInstance,
    AVCU_CDM_API_INSTANCE_HANDLE *pcdmInstanceHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    CdmDecrypterFactory *cdmDecrypterFactory = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("GetCdmDecrypterSessionInstanceAndCdmInstance");

    /* in case it fails */
    *cdmDecrypterSessionInstance = NULL;

    if(NULL == (cdmDecrypterFactory = CdmDecrypterFactory::GetCdmDecrypterFactoryInstance()))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("cdmDecrypterFactory (0x%x) is null", cdmDecrypterFactory));
    }
    else if(AVCU_CDM_API_STATUS_OK != cdmDecrypterFactory->GetSessionInstance(cdmDecrypterHandle, cdmDecrypterSessionInstance, pcdmInstanceHandle))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Could not retrieve session instance for CdmDecrypterHandle: 0x%x", cdmDecrypterHandle));
    }
    else
    {
        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_MIL(("GetCdmDecrypterSessionInstanceAndCdmInstance: CdmDecrypterHandle: 0x%x, cdmDecrypterSessionInstance: 0x%x, cdmInstanceHandle: 0x%x",
                cdmDecrypterHandle, *cdmDecrypterSessionInstance, *pcdmInstanceHandle));

    AVCU_CDM_DIAG_LOG_FN_EXIT(0U);

    return status;
}

