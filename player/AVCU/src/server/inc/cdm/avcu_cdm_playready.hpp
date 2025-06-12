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

#ifndef _AVCU_CDM_PLAYREADY_HPP_
#define _AVCU_CDM_PLAYREADY_HPP_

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
#include "cdmi_imp.h"
#ifdef __cplusplus
}
#endif

#include "avcu_cdm_decrypter.hpp"
#include "avcu_cdm_statemachine.hpp"

#define MAX_CDM_DECRYPTER_STATES  CdmDecrypterStateId_Last

/* Playready IV size */
#define AVCU_CDM_PLAYREADY_IV_SZ_IN     16  /* IV from content is 16 bytes (8 bytes IV, 8 bytes CTR) */
#define AVCU_CDM_PLAYREADY_IV_SZ_OUT    8   /* IV expected by Playready library is 8, as its only for IV */

/***************************************************************************** \
  \Class
\*****************************************************************************/
using namespace PRCDMi;
#ifdef __cplusplus
namespace CDMCPP
{
    enum PRKeyState
    {
        KEY_UNDEF = 0,
        // Has been initialized.
        KEY_INIT = 1,
        // Has a key message pending to be processed.
        KEY_PENDING = 2,
        // Has a usable key.
        KEY_READY = 3,
        // Has an error.
        KEY_ERROR = 4
    };


    class MediaKeyCallback : public IMediaKeySessionCallback
    {
        public:
            ~MediaKeyCallback();
            MediaKeyCallback(): m_KeyMsg(NULL), m_KeyLength(0u), m_KeyState(KEY_UNDEF) {}

            // Event fired when a key message is successfully created.
            void OnKeyMessage(
                              const uint8_t     *f_pbKeyMessage,
                              uint32_t          f_cbKeyMessage,
                              char              *f_pszUrl);

            // Event fired when MediaKeySession has found a usable key.
            void OnKeyReady(void);

            // Event fired when MediaKeySession encounters an error.
            void OnKeyError(
                            int16_t f_nError,
                            CDMi_RESULT f_crSysError);

            //provide mean to get the licence challenge
            void GetKeyMessage(uint8_t **km, uint32_t *kl);

            //provide a mean to free unwanted memory
            void Close(void);
            void SetKeyState(PRKeyState state) { m_KeyState = state; }
            PRKeyState GetKeyState() { return m_KeyState; }
        private:
            uint8_t                *m_KeyMsg;
            uint32_t                m_KeyLength;
            PRKeyState              m_KeyState;
    };

    class CdmPlayReadyData
    {
        public:
        const uint8_t* m_initData;
        uint32_t m_initDataLength;
        SYSTEMSTRING_Handle m_appDataHandle;

        AVCU_CDM_API_SessionCallback    m_cdmSessionCallback;
    };

    class CdmPlayReadySession : public CdmDecrypterSession
    {
        public:
            CdmPlayReadySession();
            CdmPlayReadySession(CdmMediaKeySystemType mediaKeySystemType);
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
            SYSTEM_STATUS Decrypt(const ACVU_CDM_RAW_DATA *kid,
                                        const uint8_t           *pCiphertext,
                                        const uint32_t          ciphertextLen,
                                        const ACVU_CDM_RAW_DATA *iv,
                                        uint8_t                 *pCleartext);
            SYSTEM_STATUS ReCreateSession();
            SYSTEM_STATUS CloseDecrypter();
            SYSTEM_STATUS RemoveDecrypter(void);

            bool SessionExists(const uint8_t *initData, uint32_t initDataLength);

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

            bool IsKIDSupported(const ACVU_CDM_RAW_DATA *kid);

            virtual ~CdmPlayReadySession();

        private:
            CdmInstance         *m_pCdmInstance;
            CdmPlayReadyData     m_playReadyData;
            CdmDecrypterStateId m_currentStateId;
            bool                m_KidsAddedToKeyMappingTbl;
            CdmDecrypterState   *m_StateList[MAX_CDM_DECRYPTER_STATES];
            CMediaKeySession    *m_CMediaKeySession;
            CMediaKeySession_NFX *m_CMediaKeySession_nfx;
            char                *m_drmStoragePath;
            MediaKeyCallback    *m_MediaKeyCallback;
            CdmMediaKeySystemType m_mediaKeySytemType;
            SYSTEMUTIL_THR_Mutex_t   m_PlayreadyDecrypterSessionMutex; 
            void initialize_object();
            SYSTEM_STATUS handleRequestLicense(CdmPlayReadyData    keyData);
            SYSTEM_STATUS handleUpdateDecrypter(CdmPlayReadyData   keyData);
            SYSTEM_STATUS handleCloseDecrypter();
            SYSTEM_STATUS handleRemoveDecrypter();

    };

};


#endif   /* _cplusplus_ */
#endif /* _AVCU_CDM_PLAYREADY_HPP_ */

