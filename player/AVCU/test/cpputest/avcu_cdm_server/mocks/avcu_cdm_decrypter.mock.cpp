#include "CppUTestExt/MockSupport.h"
#include <stdint.h>
extern "C" {
#include "avcu_cdm_common.h"
}
#include "avcu_cdm_decrypter.hpp"

namespace CDMCPP {

CdmInstance* f_DecrypterMock_GetCdmInstance_ReturnValue = NULL;

SYSTEM_STATUS CdmDecrypterFactory::DestroyCdmDecrypterFactoryInstance(void)
{
    mock().actualCall("CdmDecrypterFactory::DestroyCdmDecrypterFactoryInstance");
    return AVCU_CDM_API_STATUS_OK;
}

SYSTEM_STATUS CdmInstance::SetCacheDirHandle(SYSTEMLOCATOR_Handle cacheDirLocatorHandle)
{
    mock().actualCall("CdmInstance::SetCacheDirHandle").withParameter("cacheDirLocatorHandle", cacheDirLocatorHandle);
}

SYSTEMLOCATOR_Handle CdmInstance::GetCacheDirHandle()
{
    mock().actualCall("CdmInstance::GetCacheDirHandle");
    return AVCU_CDM_API_STATUS_OK;
}

CdmInstance::CdmInstance(uint32_t avcuSessionHandle, CdmInstanceCallback cb, void *cbPrivData, AVCU_API_SESSION_TYPE avcuSessionType)
{
    mock().actualCall("CdmInstance::CdmInstance");

    m_avcuSessionType = avcuSessionType;

    f_DecrypterMock_GetCdmInstance_ReturnValue = this;
}

CdmInstance::~CdmInstance()
{
    mock().actualCall("CdmInstance::~CdmInstance");

    f_DecrypterMock_GetCdmInstance_ReturnValue = NULL;
}

SYSTEM_STATUS CdmInstance::GetCdmDecrypterSession(const AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                                  const SYSTEMSTRING_Handle mediaKeySystemHandle,
                                                  const uint8_t* initData,
                                                  uint32_t initDataLength,
                                                  const SYSTEMSTRING_Handle appDataHandle,
                                                  AVCU_CDM_API_DECRYPTER_HANDLE *pDecrypterHandle)
{
    mock().actualCall("CdmInstance::GetCdmDecrypterSession");
    return AVCU_CDM_API_STATUS_OK;
}

SYSTEM_STATUS CdmInstance::DeleteCdmDecrypterSession(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle)
{
    mock().actualCall("CdmInstance::DeleteCdmDecrypterSession");
    return AVCU_CDM_API_STATUS_OK;
}

SYSTEM_STATUS CdmInstance::DeleteAllCdmDecrypterSessions(void)
{
    mock().actualCall("CdmInstance::DeleteAllCdmDecrypterSessions");
    return AVCU_CDM_API_STATUS_OK;
}

SYSTEM_STATUS CdmInstance::CreateVgcDrmObject()
{
    mock().actualCall("CdmInstance::CreateVgcDrmObject");
    return AVCU_CDM_API_STATUS_OK;
}

SYSTEM_STATUS CdmInstance::SetAvcuSessionHandle(uint32_t avcuSessionHandle)
{
    mock().actualCall("CdmInstance::SetAvcuSessionHandle");
    return AVCU_CDM_API_STATUS_OK;
}

SYSTEM_STATUS CdmInstance::DestroyVgcDrmObject()
{
    mock().actualCall("CdmInstance::DestroyVgcDrmObject");
    return AVCU_CDM_API_STATUS_OK;
}

SYSTEM_STATUS CdmInstance::CreateKeyTable()
{
    mock().actualCall("CdmInstance::CreateKeyTable");
    return AVCU_CDM_API_STATUS_OK;
}

SYSTEM_STATUS CdmInstance::DestroyKeyTable()
{
    mock().actualCall("CdmInstance::DestroyKeyTable");
    return AVCU_CDM_API_STATUS_OK;
}

SYSTEM_STATUS CdmInstance::DecryptData(const ACVU_CDM_RAW_DATA *kid,
                                       uint8_t           *pCiphertext,
                                       const uint32_t          ciphertextLen,
                                       const ACVU_CDM_RAW_DATA *iv,
                                       uint8_t                 *pCleartext)
{
    mock().actualCall("CdmInstance::DecryptData");
    return AVCU_CDM_API_STATUS_OK;
}

SYSTEM_STATUS GetCdmDecrypterSessionInstance(const AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                             CdmDecrypterSession ** cdmDecrypterSessionInstance)
{
    mock().actualCall("GetCdmDecrypterSessionInstance").withParameter("cdmDecrypterHandle", cdmDecrypterHandle)
                                                       .withOutputParameter("cdmDecrypterSessionInstance", cdmDecrypterSessionInstance);

    return mock().returnIntValueOrDefault(AVCU_CDM_API_STATUS_OK);
}

SYSTEM_STATUS GetCdmDecrypterSessionInstanceAndCdmInstance(const AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                                           CdmDecrypterSession ** cdmDecrypterSessionInstance,
                                                           AVCU_CDM_API_INSTANCE_HANDLE *pcdmInstanceHandle)
{
    mock().actualCall("GetCdmDecrypterSessionInstanceAndCdmInstance")
          .withParameter("cdmDecrypterHandle", cdmDecrypterHandle)
          .withOutputParameter("cdmDecrypterSessionInstance", cdmDecrypterSessionInstance)
          .withOutputParameter("pcdmInstanceHandle", pcdmInstanceHandle);

    return mock().returnIntValueOrDefault(AVCU_CDM_API_STATUS_OK);
}

SYSTEM_STATUS GetCdmInstanceFromAvcuSession(uint32_t avcuSessionHandle, CdmInstance **ppCdmInstance)
{
    mock().actualCall("GetCdmInstanceFromAvcuSession");
    return AVCU_CDM_API_STATUS_OK;
}

CdmInstance* GetCdmInstance(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle)
{
    return f_DecrypterMock_GetCdmInstance_ReturnValue;
}


SYSTEM_STATUS CdmInstance::InitCDMDecrypterSessionMutex()
{
    return AVCU_CDM_API_STATUS_OK;
}

SYSTEM_STATUS CdmInstance::DestroyCDMDecrypterSessionMutex()
{
    return AVCU_CDM_API_STATUS_OK;
}

SYSTEM_STATUS CdmInstance::SetSessionCallback(void *cbPrivData,AVCU_CDM_API_SessionCallback sessionCallback)
{
    return AVCU_CDM_API_STATUS_OK;
}

SYSTEM_STATUS CdmInstance::GetCdmDecrypterSession(const ACVU_CDM_RAW_DATA *kid, CdmDecrypterSession **pCdmDecrypterSessionInstance)
{
    return AVCU_CDM_API_STATUS_OK;
}

void CdmInstance::GetSessionCallback( AVCU_CDM_API_SessionCallback *sessionCallback)
{
}

void CdmInstance::GetSessionCallbackData( void **sessionCbPrivData)
{
}

}
