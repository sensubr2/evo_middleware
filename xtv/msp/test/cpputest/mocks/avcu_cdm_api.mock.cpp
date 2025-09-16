#include "CppUTestExt/MockSupport.h"
extern "C"
{
#include "avcu_cdm_api.h"
#include <string.h>
static bool is_send_update_error;
static uint32_t cdm_status;
}

void addProvLicUpdateExpectation(bool send_update_error, uint32_t error_status)
{
    is_send_update_error = send_update_error;
    cdm_status = error_status;
}


SYSTEM_STATUS   AVCU_CDM_API_CreateInstance(uint32_t avcuSessionHandle,
                                            AVCU_CDM_API_INSTANCE_HANDLE *pCdmInstanceHandle,
                                            AVCU_CDM_API_InstanceCallback instanceCallback)
{
    return mock().actualCall("AVCU_CDM_API_CreateInstance")
        .withParameter("avcuSessionHandle", avcuSessionHandle)
        .withOutputParameter("pCdmInstanceHandle", pCdmInstanceHandle)
        .returnUnsignedIntValueOrDefault(AVCU_CDM_API_STATUS_OK);
}


SYSTEM_STATUS AVCU_CDM_API_DestroyInstance(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle)
{

    return mock().actualCall("AVCU_CDM_API_DestroyInstance")
        .withParameter("cdmInstanceHandle", cdmInstanceHandle)
        .returnUnsignedIntValueOrDefault(AVCU_CDM_API_STATUS_OK);

}

SYSTEM_STATUS AVCU_CDM_API_SetAVCUSession(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                            uint32_t avcuSessionHandle)
{
    return mock().actualCall("AVCU_CDM_API_SetAVCUSession")
        .withParameter("cdmInstanceHandle", cdmInstanceHandle)
        .withParameter("avcuSessionHandle", avcuSessionHandle)
        .returnUnsignedIntValueOrDefault(AVCU_CDM_API_STATUS_OK);
}


SYSTEM_STATUS AVCU_CDM_API_RegisterSessionCallback(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                       void *userData,
                                       AVCU_CDM_API_SessionCallback sessionCallback)
{
    return mock().actualCall("AVCU_CDM_API_RegisterSessionCallback")
        .withParameter("cdmInstanceHandle", cdmInstanceHandle)
        .withParameter("userData", userData)
        .returnUnsignedIntValueOrDefault(AVCU_CDM_API_STATUS_OK);
}



SYSTEM_STATUS AVCU_CDM_API_ProvisionResponseUpdate(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                          const void *userData,
                                          AVCU_CDM_API_SessionCallback sessionCallback,
                                          const uint8_t *provisionResponseData,
                                          uint32_t    provisionResponseDataLen)
{

    mock().actualCall("AVCU_CDM_API_ProvisionResponseUpdate")
        .withParameter("cdmDecrypterHandle", cdmDecrypterHandle)
        .withParameter("userData", userData);

    if ((strcmp((const char*)provisionResponseData, "error:65535") == 0) || (strcmp((const char*)provisionResponseData, "error:Bad request") == 0) ||
         (strcmp((const char*)provisionResponseData, "error:0") == 0))
    {
        sessionCallback(cdmDecrypterHandle, userData, AVCU_CDM_API_EventType_ProvisioningFetchError, provisionResponseData, provisionResponseDataLen);
    }

    if (is_send_update_error)
    {
        uint8_t update_error_string[17] = {0};
        sprintf((char*)&update_error_string[0], "%s%d", "error:", cdm_status);
        sessionCallback(cdmDecrypterHandle, userData, AVCU_CDM_API_EventType_ProvisioningUpdateError, update_error_string, 11);
    }
    return (AVCU_CDM_API_STATUS_OK);
}


SYSTEM_STATUS AVCU_CDM_API_MediaKeyUpdate(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                            const void *userData,
                                            AVCU_CDM_API_SessionCallback sessionCallback,
                                            const uint8_t *licenseResponseData,
                                            uint32_t    responseDataLen)
{


    mock().actualCall("AVCU_CDM_API_MediaKeyUpdate")
        .withParameter("cdmDecrypterHandle", cdmDecrypterHandle)
        .withParameter("userData", userData);

    if ((strcmp((const char*)licenseResponseData, "error:65535") == 0) || (strcmp((const char*)licenseResponseData, "error:1001") == 0) ||
         (strcmp((const char*)licenseResponseData, "error:0") == 0) || (strcmp((const char*)licenseResponseData, "error:400") == 0))
    {
        sessionCallback(cdmDecrypterHandle, userData, AVCU_CDM_API_EventType_LicenseFetchError, licenseResponseData, responseDataLen);
    }
    if (is_send_update_error)
    {
        uint8_t update_error_string[17] = {0};
        sprintf((char*)&update_error_string[0], "%s%d", "error:", cdm_status);
        sessionCallback(cdmDecrypterHandle, userData, AVCU_CDM_API_EventType_ProvisioningUpdateError, update_error_string, 11);
    }
    return (AVCU_CDM_API_STATUS_OK);
}
