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

#ifndef _AVCU_CDM_WIDEVINE_HPP_
#define _AVCU_CDM_WIDEVINE_HPP_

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

#include "cdm.h"

#include "avcu_cdm_decrypter.hpp"
#include "avcu_cdm_statemachine.hpp"

#include CACHE_FILE_SYSTEM_IMPL_H

#define MAX_CDM_DECRYPTER_STATES  CdmDecrypterStateId_Last

void CDM_RemoveWVProvisonCertificateBackup(void);

/***************************************************************************** \
  \Class
\*****************************************************************************/

    // Define CDM_EXPORT to export functionality across shared library boundaries.
#if defined(WIN32)
# if defined(CDM_IMPLEMENTATION)
#  define CDM_EXPORT __declspec(dllexport)
# else
#  define CDM_EXPORT __declspec(dllimport)
# endif  // defined(CDM_IMPLEMENTATION)
#else  // defined(WIN32)
# if defined(CDM_IMPLEMENTATION)
#  define CDM_EXPORT __attribute__((visibility("default")))
# else
#  define CDM_EXPORT
# endif
#endif  // defined(WIN32)


#ifdef __cplusplus

using namespace CDMCPP;
using namespace widevine;
using namespace std;

namespace CDMCPP {

    class Services;

    enum WVKeyState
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

    class CdmWideVineData
    {
        public:
        std::string m_initData;
        uint32_t m_initDataLength;
        SYSTEMSTRING_Handle m_appDataHandle;
        AVCU_CDM_API_SessionCallback    m_cdmSessionCallback;
    };

    class WVMediaKeyCallback : public Cdm::IEventListener
    {
        public:
            ~WVMediaKeyCallback();
            WVMediaKeyCallback();

            void onMessage(const std::string& session_id,
                               Cdm::MessageType message_type,
                               const std::string& message);

            // There has been a change in the keys in the session or their status.
            void onKeyStatusesChange(const std::string& session_id
#ifdef SUPPORT_CDM_v15
                                            ,bool has_new_usable_key);
#else
                                            );
#endif /* SUPPORT_CDM_v15 */
            // A remove() operation has been completed.
            void onRemoveComplete(const std::string& session_id);

            // Called when a deferred action has completed.
            void onDeferredComplete(const std::string& session_id,
                                            Cdm::Status result);

            // Called when the CDM requires a new device certificate
#ifndef SUPPORT_CDM_v15
            void onDirectIndividualizationRequest(
                const std::string& session_id, const std::string& request);
#endif /* !SUPPORT_CDM_v15 */
            void getMessageData(std::string session_id,Cdm::MessageType& message_type, std::string& response_message);

            void Close(void);

            private:
                std::string             m_license_response;
                std::string             m_provision_response;
                uint8_t                *m_KeyMsg;
                uint32_t                m_KeyLength;
                WVKeyState              m_KeyState;
                Cdm::MessageType        m_MessageType;
                std::string             m_session_id;

    };

    class Services : public widevine::Cdm::IStorage,
                 public widevine::Cdm::IClock,
                 public widevine::Cdm::ITimer {
         public:
          Services();
          virtual ~Services();

          //Storage
          virtual bool read(const std::string& name,
                            std::string* data);
          virtual bool write(const std::string& name,
                             const std::string& data);
          virtual bool exists(const std::string& name);
          virtual bool remove(const std::string& name);
          virtual int32_t size(const std::string& name);
          virtual bool list(std::vector<std::string>* names);

          //IClock
          virtual int64_t now();

          //ITimer
          virtual void setTimeout(int64_t delay_ms,
                                  IClient* client,
                                  void* context);
          virtual void cancel(IClient* client);

 /*
  *       Moved to file global
  *       typedef std::map<std::string, std::string> StorageMap;
  *       StorageMap files_;
  */
    };

    class CdmWideVineSession : public CdmDecrypterSession {
        public:
            CdmWideVineSession(const AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle);
            SYSTEM_STATUS CreateSession(
                                        AVCU_CDM_API_INSTANCE_HANDLE    cdmInstanceHandle,
                                        const uint8_t                   *initData,
                                        uint32_t                        initDataLength,
                                        const SYSTEMSTRING_Handle       appDataHandle);
            SYSTEM_STATUS SetServiceCertificate(
                                        AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo,
                                        AVCU_CDM_API_SERVICE_CERT_RESPONSE_DATA *response_data);
            SYSTEM_STATUS UpdateServiceCertificate(
                                        AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo,
                                        uint32_t httpCode,
                                        AVCU_CDM_API_SERVICE_CERT_RESPONSE_DATA *response_data);
            SYSTEM_STATUS UpdateProvisioningResponse(
                                        const uint8_t*                  provisioningResponseData,
                                        uint32_t                        provisioningResponseLength,
                                        AVCU_CDM_API_SessionCallback    cdmSessionCallback,
                                        AVCU_CDM_API_EventType          *pEventType,
                                        ACVU_CDM_RAW_DATA              *pLicenseRequest,
                                        uint32_t                                     *cdmStatus);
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
           SYSTEM_STATUS DecryptSubSample(const ACVU_CDM_RAW_DATA *kid,
                            const uint8_t           *pCiphertext,
                            const uint32_t          ciphertextLen,
                            const ACVU_CDM_RAW_DATA *iv,
                            uint8_t                 *pCleartext,
                            AVCU_CDM_API_SUBSAMPLE_INFO subsample_info);
           SYSTEM_STATUS ReCreateSession();
            SYSTEM_STATUS CloseDecrypter();
            SYSTEM_STATUS RemoveDecrypter(void);
            bool m_isGenerateRequiredAfterUpdateFailure;

            bool SessionExists(const uint8_t *initData, uint32_t initDataLength);

            CdmDecrypterStateId GetCurrentState() { return m_currentStateId; }

            void SetCurrentState(CdmDecrypterStateId  stateId)
            {
                m_currentStateId = stateId;
            }

            void handleEvent(CdmDecrypterSessionEvent event, const uint8_t *pEventData, uint32_t eventDataLen);

            SYSTEM_STATUS SetDecrypterHandle (uint32_t decrypterHandle)
            {
            	m_DecrypterHandle = decrypterHandle;
            	return AVCU_CDM_API_STATUS_OK;
            }

            void getSessionId(std::string& session_id);

            bool IsKIDSupported(const ACVU_CDM_RAW_DATA *kid);

            virtual ~CdmWideVineSession();

            private:
                // ref_count and services members of static m_wideVineInit maintain singleton Services instance for all Session objects
                struct WVInit {
                    WVInit() : mutex(SYSTEMUTIL_THR_MUTEX_INITIALIZER), ref_count(0), services(NULL) {};
                    SYSTEMUTIL_THR_Mutex_t mutex;
                    int ref_count;
                    Services *services;
                };
                static WVInit       m_wideVineInit;
                CdmInstance         *m_pCdmInstance;
                CdmWideVineData     m_wideVineData;
                CdmDecrypterStateId m_currentStateId;
                CdmDecrypterState   *m_StateList[MAX_CDM_DECRYPTER_STATES];
                bool                m_KidsAddedToKeyMappingTbl;
                Cdm                 *m_CMediaKeySession;
                char                *m_drmStoragePath;
                WVMediaKeyCallback  *m_MediaKeyCallback;
                std::string         m_session_id;
                Services*            m_WidevineStorageInterface = NULL;
                SYSTEMUTIL_THR_Mutex_t   m_WidevineDecrypterSessionMutex;
                CdmDecrypterLicenseStatus m_WidevineLicenseStatus;
                uint32_t 			m_DecrypterHandle;
                SYSTEM_STATUS handleRequestLicense(CdmWideVineData    keyData);
                SYSTEM_STATUS handleUpdateDecrypter(CdmWideVineData   keyData);
                SYSTEM_STATUS handleCloseDecrypter();
                SYSTEM_STATUS handleRemoveDecrypter();

                friend class TEST_GROUP_CppUTestGroupWidevinePersistentServices;
    };

    class ServicesCached : public Services {
        public:
            ServicesCached(
                    AbrWrapper::CacheFileSystemAccessor * fsAccessor,
                    std::string cacheFolder)
                : m_fsAccessor(fsAccessor)
                , m_cacheFolder(cacheFolder)
            {
                m_cacheFolder.append(m_fsAccessor->get_separator());
            }
            virtual ~ServicesCached()
            {
            }

          // Override the widevine::Cdm:IStorage implementation to provide one
          // that will read and write from the cached file system
          virtual bool read(const std::string& name,
                            std::string* data);
          virtual bool write(const std::string& name,
                             const std::string& data);
          virtual bool exists(const std::string& name);
          virtual bool remove(const std::string& name);
          virtual int32_t size(const std::string& name);
          virtual bool list(std::vector<std::string>* names);

        private:
            AbrWrapper::CacheFileSystemAccessor * m_fsAccessor;
            std::string m_cacheFolder;

          virtual bool writeNoCertCopy(const std::string& name,
                            const std::string& data);
    };

};

#endif   /* _cplusplus_ */
#endif /* _AVCU_CDM_WIDEVINE_HPP_ */

