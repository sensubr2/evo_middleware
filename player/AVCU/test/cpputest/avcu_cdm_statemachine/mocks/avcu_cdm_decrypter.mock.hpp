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

#ifndef _AVCU_CDM_VGCDRM_HPP_
#define _AVCU_CDM_VGCDRM_HPP_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#ifdef __cplusplus
extern "C"
{
#endif
    /* includes of c header files */
#include "avcu_cdm_api.h"
#include "systemstring.h"
#ifdef __cplusplus
}
#endif

#include "avcu_cdm_utils.hpp"
#include "avcu_cdm_decrypter.hpp"
#include "avcu_cdm_statemachine.hpp"

#define MAX_CDM_DECRYPTER_STATES  CdmDecrypterStateId_Last

/***************************************************************************** \
  \Class
\*****************************************************************************/
#ifdef __cplusplus
namespace CDMCPP
{
    class CdmDecrypterMockSession : public CdmDecrypterSession
    {
        public:
            CdmDecrypterMockSession() {};

            SYSTEM_STATUS CreateSession(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                        const uint8_t* initData,
                                        uint32_t initDataLength,
                                        const SYSTEMSTRING_Handle appDataHandle) { return AVCU_CDM_API_STATUS_OK; }

            SYSTEM_STATUS UpdateProvisioningResponse(
                                        const uint8_t*                  provisioningResponseData,
                                        uint32_t                        provisioningResponseLength,
                                        AVCU_CDM_API_SessionCallback    cdmSessionCallback,
                                        AVCU_CDM_API_EventType          *pEventType,
                                        ACVU_CDM_RAW_DATA              *pLicenseRequest,
                                        uint32_t                                    *cdm_status)
            {
                return AVCU_CDM_API_STATUS_OK;
            }

            SYSTEM_STATUS RequestLicense(
                                        uint8_t                         ui8LDL,
                                        const AVCU_CDM_API_SessionCallback cdmSessionCallback,
                                        AVCU_CDM_API_EventType         *pEventType,
                                        ACVU_CDM_RAW_DATA              *pLicenseRequest)
            {
                pLicenseRequest->pData = NULL;
                pLicenseRequest->size = 0;
                return AVCU_CDM_API_STATUS_OK;
            }

            SYSTEM_STATUS UpdateDecrypter(
                                        const uint8_t*                  licenseData,
                                        uint32_t                        licenseLength,
                                        AVCU_CDM_API_SessionCallback    cdmSessionCallback,
                                        AVCU_CDM_API_EventType          *pEventType,
                                        ACVU_CDM_RAW_DATA              *pSessionID,
                                        uint32_t                                     *cdmStatus) { return AVCU_CDM_API_STATUS_OK; }

            bool SessionExists(const uint8_t *iniData,
                               uint32_t initdataLength) { return true; }

            SYSTEM_STATUS CloseDecrypter() { return AVCU_CDM_API_STATUS_OK; }

            SYSTEM_STATUS RemoveDecrypter() { return AVCU_CDM_API_STATUS_OK; }

            void SetCurrentState(CdmDecrypterStateId stateId) {}
            CdmDecrypterStateId GetCurrentState(void) { return CdmDecrypterStateId_Ready; }

            void handleEvent(CdmDecrypterSessionEvent event, const uint8_t *pEventData, uint32_t eventDataLen) {}

            SYSTEM_STATUS UpdateDecrypterDeviceInstance(uint32_t   deviceInstance)
            {
                return AVCU_CDM_API_STATUS_OK;
            }

            SYSTEM_STATUS Decrypt(int sectionInfoFlag,
                                  uint8_t * buffer,
                                  uint32_t bufferLen,
                                  const uint8_t * keyId,
                                  uint32_t keyIdLen,
                                  uint8_t * iv) { return AVCU_CDM_API_STATUS_OK; }

            ~CdmDecrypterMockSession(){}

        private:
            ACVU_CDM_RAW_DATA licenseRequestHandle;

    };

};


#endif   /* _cplusplus_ */
#endif /* _AVCU_CDM_CLEARKEY_HPP_ */


