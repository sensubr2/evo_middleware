
#include "CppUTestExt/MockSupport.h"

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

#include "avcu_cdm_decrypter.mock.hpp"
#include "avcu_cdm_decrypter.hpp"

using namespace CDMCPP;

SYSTEM_STATUS CDMCPP::GetCdmDecrypterSessionInstance(const AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle, CdmDecrypterSession ** cdmDecrypterSessionInstance)
{
    mock().actualCall("CDMCPP::GetCdmDecrypterSessionInstance").withOutputParameter("cdmDecrypterSessionInstance", cdmDecrypterSessionInstance);
    return AVCU_CDM_API_STATUS_OK;
}

SYSTEM_STATUS CDMCPP::GetCdmDecrypterSessionInstanceAndCdmInstance(const AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle, 
                                                                   CdmDecrypterSession ** cdmDecrypterSessionInstance,
                                                                   AVCU_CDM_API_INSTANCE_HANDLE *pcdmInstanceHandle)
{
    mock().actualCall("CDMCPP::GetCdmDecrypterSessionInstanceAndCdmInstance")
          .withOutputParameter("cdmDecrypterSessionInstance", cdmDecrypterSessionInstance)
          .withOutputParameter("cdmInstanceHandle", pcdmInstanceHandle);

    return AVCU_CDM_API_STATUS_OK;
}
