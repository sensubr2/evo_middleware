#include "CppUTestExt/MockSupport.h"
#include <stdint.h>
extern "C" {
#include "avcu_cdm_common.h"
}
#include "avcu_cdm_decrypter.hpp"

using namespace CDMCPP;

CdmInstance::CdmInstance(uint32_t avcuSessionHandle, CdmInstanceCallback cb, void *cbPrivData, AVCU_API_SESSION_TYPE avcuSessionType)
{
    m_avcuSessionType = avcuSessionType;
}

CdmInstance::~CdmInstance()
{

}

void CdmInstance::HandleErrorNotification(SYSTEM_EXCEPTION_Type exception, SYSTEMOBJECT_HANDLE objectHandle)
{
    mock().actualCall("CdmInstance::HandleErrorNotification").withParameter("exception", exception);
}

AbrWrapper::CacheFileSystemAccessor *CdmInstance::GetCacheFsAccessor(void)
{
    return (AbrWrapper::CacheFileSystemAccessorImpl *) mock("CdmInstance").actualCall("GetCacheFsAccessor").returnPointerValueOrDefault(NULL);
}

namespace CDMCPP
{
    CdmInstance* GetCdmInstance(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle)
    {
       	return (CdmInstance *) mock("decrypter").actualCall("GetCdmInstance").withParameter("cdmInstanceHandle", cdmInstanceHandle).returnPointerValueOrDefault(NULL);
    }

    SYSTEM_STATUS CdmInstance::SetCacheDirectory(SYSTEMLOCATOR_Handle handle)
    {
        m_cacheDirHandle = handle;
    }

    SYSTEM_STATUS CdmInstance::SetCacheFsAccessor(AbrWrapper::CacheFileSystemAccessor *fileAccessor)
    {
        m_cacheFsAccessor = fileAccessor;
    }

    SYSTEMLOCATOR_Handle CdmInstance::GetCacheDirHandle()
    {
        return m_cacheDirHandle;
    }
}
