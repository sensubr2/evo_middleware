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

#ifndef _AVCU_CDM_CLEARKEY_HPP_
#define _AVCU_CDM_CLEARKEY_HPP_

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
#include <openssl/ssl.h>
#ifdef __cplusplus
}
#endif

#include "avcu_cdm_decrypter.hpp"
#include "avcu_cdm_statemachine.hpp"

#define MAX_CDM_DECRYPTER_STATES  CdmDecrypterStateId_Last

/***************************************************************************** \
  \Class
\*****************************************************************************/
#ifdef __cplusplus
namespace CDMCPP
{
    class CdmClearKeyData
    {
        public:
        uint8_t*                m_initData;
        uint32_t                m_initDataLength;
        SYSTEMSTRING_Handle     m_appDataHandle;
        uint8_t*                m_decryptKey;
        uint32_t                m_decryptKeyLength;
        AVCU_CDM_API_SessionCallback    m_cdmSessionCallback;
        EVP_CIPHER_CTX *m_ctx;
    };

    class CdmClearKeySession : public CdmDecrypterSession
    {
        public:
            CdmClearKeySession();
            SYSTEM_STATUS CreateSession(
                                        AVCU_CDM_API_INSTANCE_HANDLE    cdmInstanceHandle,
                                        const uint8_t                   *initData,
                                        uint32_t                        initDataLength,
                                        const SYSTEMSTRING_Handle       appDataHandle);
            SYSTEM_STATUS SetServiceCertificate (
                                            AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo,
                                            AVCU_CDM_API_SERVICE_CERT_RESPONSE_DATA *response_data);
            SYSTEM_STATUS UpdateServiceCertificate (
                                            AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo,
                                            uint32_t httpCode,
                                            AVCU_CDM_API_SERVICE_CERT_RESPONSE_DATA *response_data);
            SYSTEM_STATUS UpdateProvisioningResponse(
                                        const uint8_t*                  provisioningResponseData,
                                        uint32_t                        provisioningResponseLength,
                                        AVCU_CDM_API_SessionCallback    cdmSessionCallback,
                                        AVCU_CDM_API_EventType          *pEventType,
                                        ACVU_CDM_RAW_DATA              *pLicenseRequest,
                                        uint32_t                                      *cdm_status);
            SYSTEM_STATUS TriggerSessionResponseCb(
                                        AVCU_CDM_API_EventType eventType,
                                        uint8_t *cdmResponseMsg,
                                        uint32_t cdmResponseMsgSize);
            SYSTEM_STATUS RequestLicense(
                                        uint8_t                             ui8LDL,
                                        const AVCU_CDM_API_SessionCallback cdmSessionCallback,
                                        AVCU_CDM_API_EventType         *pEventType,
                                        ACVU_CDM_RAW_DATA              *pLicenseRequest);
            SYSTEM_STATUS UpdateDecrypter(
                                        const uint8_t*                  licenseData,
                                        uint32_t                        licenseLength,
                                        AVCU_CDM_API_SessionCallback    cdmSessionCallback,
                                        AVCU_CDM_API_EventType          *pEventType,
                                        ACVU_CDM_RAW_DATA              *pSessionID,
                                        uint32_t                                     *cdmStatus);
            SYSTEM_STATUS DownloadKey(const AVCU_CDM_API_SessionCallback cdmSessionCallback,
                                        AVCU_CDM_API_EventType * pEventType,
                                        const uint8_t * keyUri);
            SYSTEM_STATUS ReCreateSession();
            SYSTEM_STATUS CloseDecrypter();
            SYSTEM_STATUS RemoveDecrypter(void);

            bool SessionExists(const uint8_t *initData, uint32_t initDataLength);

            SYSTEM_STATUS RemoveKidsFromKeyTable(void);

            CdmDecrypterStateId GetCurrentState() { return m_currentStateId; }

            void SetCurrentState(CdmDecrypterStateId  stateId)
            {
                m_currentStateId = stateId;
            }

            void handleEvent(CdmDecrypterSessionEvent event, const uint8_t *pEventData, uint32_t eventDataLen);

            SYSTEM_STATUS SetDecrypterHandle (uint32_t decrypterHandle)
            {
            	decrypterHandle;
            	return AVCU_CDM_API_STATUS_OK;
            }

            SYSTEM_STATUS Decrypt( const ACVU_CDM_RAW_DATA *kid,
                                    const uint8_t           *pCiphertext,
                                    const uint32_t          ciphertextLen,
                                    const ACVU_CDM_RAW_DATA *pInitVector,
                                    uint8_t                 *pCleartext);

            virtual ~CdmClearKeySession();

        private:
            CdmInstance         *m_pCdmInstance;
            CdmClearKeyData     m_clearKeyData;
            CdmDecrypterStateId m_currentStateId;
            bool                m_KidsAddedToKeyMappingTbl;
            CdmDecrypterState   *m_StateList[MAX_CDM_DECRYPTER_STATES];
            SYSTEM_STATUS handleRequestLicense(CdmClearKeyData    keyData);
            SYSTEM_STATUS handleUpdateDecrypter(CdmClearKeyData   keyData);
            SYSTEM_STATUS handleCloseDecrypter();
            SYSTEM_STATUS handleRemoveDecrypter();

    };

};


#endif   /* _cplusplus_ */
#endif /* _AVCU_CDM_CLEARKEY_HPP_ */

