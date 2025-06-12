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
#ifndef _AVCU_CDM_DECRYPTER_HPP_
#define _AVCU_CDM_DECRYPTER_HPP_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include CACHE_FILE_SYSTEM_IMPL_H

#ifdef __cplusplus

#include CACHE_FILE_SYSTEM_IMPL_H

extern "C"
{
#endif
    /* includes of c header files */
#include "avcu_cdm_api.h"
#include "avcu_cdm_mem.h"
#include "avcu_cdm_common.h"
#include "systemstring.h"
#include "avcu_cdm_ipc_common.h"
#include "vgc_drm_hardening.h"
#include "systemutil_dlist.h"
#include "avcu_cdm_keytable.h"
#ifdef __cplusplus
}
#endif

#define ERROR_STRING_PREFIX         ("error:")
#define ERROR_STRING_PREFIX_LIMIT   (6)

/***************************************************************************** \
  \Class
\*****************************************************************************/
#ifdef __cplusplus
namespace CDMCPP
{
    typedef enum CdmMediaKeySystemType
    {
        CdmMediaKeySystemType_Invalid               = 0U,
        CdmMediaKeySystemType_ClearKey              = 1U,
        CdmMediaKeySystemType_PlayReady             = 2U,
        CdmMediaKeySystemType_VGCDRM                = 3U,
        CdmMediaKeySystemType_Netflix_PlayReady     = 4U,
        CdmMediaKeySystemType_WideVine              = 5U,
        CdmMediaKeySystemType_Last                  = 6U
    } CdmMediaKeySystemType;

    typedef enum CdmDecrypterStateId
    {
        CdmDecrypterStateId_Start     = 0U,
        CdmDecrypterStateId_Ready     = 1U,
        CdmDecrypterStateId_Pending   = 2U,
        CdmDecrypterStateId_Error     = 3U,
        CdmDecrypterStateId_Close     = 4U,
        CdmDecrypterStateId_Last      = 5U
    } CdmDecrypterStateId;

    typedef enum CdmDecrypterSessionEvent
    {
        CdmDecrypterSessionEvent_RequestLicense = 0U,
        CdmDecrypterSessionEvent_ProvisionResponseUpdate = 1U,
        CdmDecrypterSessionEvent_Update         = 2U,
        CdmDecrypterSessionEvent_Remove         = 3U,
        CdmDecrypterSessionEvent_Error          = 4U,
        CdmDecrypterSessionEvent_Close          = 5U,
        CdmDecrypterSessionEvent_ServiceCertSet = 6U,
        CdmDecrypterSessionEvent_ServiceCertUpdate = 7U,
        CdmDecrypterSessionEvent_DownloadKey       = 8U
    } CdmDecrypterSessionEvent;

    typedef enum CdmVgcDrmObjectState
    {
        cdmVgcDrmObjectState_Undef = 0U,
        cdmVgcDrmObjectState_Created,
        cdmVgcDrmObjectState_Prepared,
        cdmVgcDrmObjectState_Last
    }CdmVgcDrmObjectState;

    typedef enum CdmDecrypterLicenseStatus
    {
        CdmDecrypterLicenseStatus_Start     = 0U,
        CdmDecrypterLicenseStatus_Ready     = 1U,
        CdmDecrypterLicenseStatus_Pending   = 2U,
        CdmDecrypterLicenseStatus_Error     = 3U,
        CdmDecrypterLicenseStatus_Close     = 4U,
        CdmDecrypterLicenseStatus_Last      = 5U
    } CdmDecrypterLicenseStatus;

    /* CDM decrypter Session
     *
     */
    class CdmDecrypterSession
    {
        public:
            CdmDecrypterSession(){};
            virtual SYSTEM_STATUS CreateSession(
                                        AVCU_CDM_API_INSTANCE_HANDLE    cdmInstanceHandle,
                                        const uint8_t                   *initData,
                                        uint32_t                        initDataLength,
                                        const SYSTEMSTRING_Handle       appDataHandle)      = 0;
            virtual SYSTEM_STATUS SetServiceCertificate (
                                        AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo,
                                        AVCU_CDM_API_SERVICE_CERT_RESPONSE_DATA *response_data) = 0;
            virtual SYSTEM_STATUS UpdateServiceCertificate (
                                        AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo,
                                        uint32_t httpCode,
                                        AVCU_CDM_API_SERVICE_CERT_RESPONSE_DATA *response_data) = 0;
            virtual SYSTEM_STATUS UpdateProvisioningResponse(
                                        const uint8_t*                  provisioningResponseData,
                                        uint32_t                        provisioningResponseLength,
                                        AVCU_CDM_API_SessionCallback    cdmSessionCallback,
                                        AVCU_CDM_API_EventType          *pEventType,
                                        ACVU_CDM_RAW_DATA              *pLicenseRequest,
                                        uint32_t                                      *cdm_status)        = 0;
            virtual SYSTEM_STATUS TriggerSessionResponseCb(
                                        AVCU_CDM_API_EventType eventType,
                                        uint8_t *cdmResponseMsg,
                                        uint32_t cdmResponseMsgSize) = 0;
            virtual SYSTEM_STATUS RequestLicense(
                                        uint8_t                         ui8LDL,
                                        const AVCU_CDM_API_SessionCallback cdmSessionCallback,
                                        AVCU_CDM_API_EventType         *pEventType,
                                        ACVU_CDM_RAW_DATA              *pLicenseRequest)    = 0;
            virtual SYSTEM_STATUS UpdateDecrypter(
                                        const uint8_t*                  licenseData,
                                        uint32_t                        licenseLength,
                                        AVCU_CDM_API_SessionCallback    cdmSessionCallback,
                                        AVCU_CDM_API_EventType          *pEventType,
                                        ACVU_CDM_RAW_DATA              *pSessionID,
                                        uint32_t                                     *cdmStatus)        = 0;
            virtual SYSTEM_STATUS DownloadKey(
                                        const AVCU_CDM_API_SessionCallback cdmSessionCallback,
                                        AVCU_CDM_API_EventType         *pEventType,
                                        const uint8_t*                  keyUri){ return AVCU_CDM_API_STATUS_NOT_SUPPORTED; }
            virtual SYSTEM_STATUS ReCreateSession()                                        = 0;
            virtual SYSTEM_STATUS CloseDecrypter()                                          = 0;
            virtual SYSTEM_STATUS RemoveDecrypter(void)                                     = 0;

            virtual bool SessionExists(const uint8_t *iniData,
                                       uint32_t initdataLength) = 0;

            virtual void SetCurrentState(CdmDecrypterStateId stateId) = 0;
            virtual CdmDecrypterStateId GetCurrentState() = 0;

            virtual void handleEvent(CdmDecrypterSessionEvent event, const uint8_t *pEventData, uint32_t eventDataLen)=0;
            virtual SYSTEM_STATUS SetDecrypterHandle(uint32_t decrypterHandle) = 0;
            virtual SYSTEM_STATUS UpdateDecrypterDeviceInstance(uint32_t  device_instance){ return AVCU_CDM_API_STATUS_NOT_SUPPORTED;};
            virtual SYSTEM_STATUS Decrypt(int sectionInfoFlag,
                                          uint8_t * buffer,
                                          uint32_t bufferLen,
                                          const uint8_t * keyId,
                                          uint32_t keyIdLen,
                                          uint8_t * iv) { return AVCU_CDM_API_STATUS_NOT_SUPPORTED; }

            virtual SYSTEM_STATUS Decrypt(const ACVU_CDM_RAW_DATA *kid,
                                        const uint8_t           *pCiphertext,
                                        const uint32_t          ciphertextLen,
                                        const ACVU_CDM_RAW_DATA *iv,
                                        uint8_t                 *pCleartext) { return AVCU_CDM_API_STATUS_NOT_SUPPORTED; }

            virtual SYSTEM_STATUS DecryptSubSample(const ACVU_CDM_RAW_DATA *kid,
                                        const uint8_t           *pCiphertext,
                                        const uint32_t          ciphertextLen,
                                        const ACVU_CDM_RAW_DATA *iv,
                                        uint8_t                 *pCleartext,
                                        AVCU_CDM_API_SUBSAMPLE_INFO subsample_info) { return AVCU_CDM_API_STATUS_NOT_SUPPORTED; }

            virtual SYSTEM_STATUS GetDecryptionParams(AVCU_CDM_API_SESSION_DECRYPTION_PARAMS * decryptionParams) { return AVCU_CDM_API_STATUS_NOT_SUPPORTED; }

            virtual bool IsKIDSupported(const ACVU_CDM_RAW_DATA *kid) { return AVCU_CDM_API_STATUS_NOT_SUPPORTED; }

            virtual ~CdmDecrypterSession(){};
    };

    class CdmFactoryInfo
    {
        public:
            CdmDecrypterSession             *m_cdmDecrypterSessionObj;
            AVCU_CDM_API_INSTANCE_HANDLE    m_cdmInstanceHandle;
            AVCU_CDM_API_DECRYPTER_HANDLE   m_sessionHandle;
            CdmMediaKeySystemType           m_mediaKeySystemType;

            CdmFactoryInfo()
            {
                m_cdmDecrypterSessionObj = NULL;
                m_cdmInstanceHandle = 0;
                m_sessionHandle = 0;
                m_mediaKeySystemType = CdmMediaKeySystemType_Invalid;
            }
    };

    /* CDM Decrypter factory which is uses singleton pattern.
     */
    class CdmDecrypterFactory
    {
        public:
            static CdmDecrypterFactory *GetCdmDecrypterFactoryInstance(void);
            static SYSTEM_STATUS DestroyCdmDecrypterFactoryInstance(void);
            SYSTEM_STATUS GetCdmDecrypterFactorySession(const AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                                        const CdmMediaKeySystemType mediaKeySystemType,
                                                        const uint8_t* initData,
                                                        uint32_t initDataLength,
                                                        const SYSTEMSTRING_Handle appDataHandle,
                                                        AVCU_CDM_API_DECRYPTER_HANDLE *pDecrypterHandle);
            SYSTEM_STATUS DeleteCdmDecrypterFactorySession(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle);
            SYSTEM_STATUS DeleteDecrypterSessionAtIndex(uint32_t index);
            SYSTEM_STATUS GetSessionInstance(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle, CdmDecrypterSession **pDecrypterSession, AVCU_CDM_API_INSTANCE_HANDLE *pcdmInstanceHandle);
            virtual ~CdmDecrypterFactory();

        private:
            static CdmDecrypterFactory *m_factoryInstance;
            uint32_t m_numOfsessionObj;
            CdmFactoryInfo m_factoryInfoObj[MAX_CDM_SESSION_INSTANCES];
            CdmDecrypterFactory(){m_numOfsessionObj=0U;};
            CdmDecrypterFactory (CdmDecrypterFactory const&){m_numOfsessionObj=0U;}; /* Copy constructor is private */
            SYSTEM_STATUS CreateAndSaveSessionHandle(const AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                                    CdmDecrypterSession *decrypterSessionObj,
                                                    CdmMediaKeySystemType mediaKeySystemType,
                                                    AVCU_CDM_API_DECRYPTER_HANDLE *pcdmDecrypterHandle);
    };

    class CdmInstance;

    typedef void (*CdmInstanceCallback)(CdmInstance *cdmInstanceObject, SYSTEM_EXCEPTION_Type exception, SYSTEMOBJECT_HANDLE objectHandle, void *priv);

    class CdmInstance
    {
        public:
            CdmInstance(uint32_t avcuSessionHandle, CdmInstanceCallback cb, void *cbPrivData, AVCU_API_SESSION_TYPE sessionType = AVCU_API_SESSION_TYPE_UNDEF);
            SYSTEM_STATUS GetCdmDecrypterSession(const AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                                    const SYSTEMSTRING_Handle mediaKeySystemHandle,
                                                    const uint8_t* initData,
                                                    uint32_t initDataLength,
                                                    const SYSTEMSTRING_Handle appDataHandle,
                                                    AVCU_CDM_API_DECRYPTER_HANDLE *pDecrypterHandle);
            SYSTEM_STATUS DeleteCdmDecrypterSession(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle);
            SYSTEM_STATUS DeleteAllCdmDecrypterSessions(void);
            virtual ~CdmInstance();
            SYSTEM_STATUS CreateVgcDrmObject();
            SYSTEM_STATUS DestroyVgcDrmObject();
            SYSTEM_STATUS PrepareVgcDrmService(VGC_DRM_HANDLE obj_handle);
            SYSTEM_STATUS PrepareVgcDrmService(void);
            SYSTEM_STATUS SetVgcDrmContentProperties(VGC_DRM_HANDLE obj_handle);
            SYSTEM_STATUS SetVgcDrmIntermediateBuffer(VGC_DRM_HANDLE obj_handle);
            SYSTEM_STATUS DecryptData(  const ACVU_CDM_RAW_DATA *kid,
                                        uint8_t           *pCiphertext,
                                        const uint32_t          ciphertextLen,
                                        const ACVU_CDM_RAW_DATA *iv,
                                        uint8_t                 *pCleartext);

            SYSTEM_STATUS CreateKeyTable();
            SYSTEMUTIL_DLIST_List_t getKeyTable(){return m_cdmKeyTable;};
            SYSTEM_STATUS DestroyKeyTable();
            uint32_t      GetAvcuSessionHandle(void) { return m_avcuSessionHandle; }
            void          HandleErrorNotification(SYSTEM_EXCEPTION_Type exception, SYSTEMOBJECT_HANDLE objectHandle);
            SYSTEM_STATUS SetAvcuSessionHandle(uint32_t avcuSessionHandle);
            SYSTEM_STATUS SetSessionCallback(void *cbPrivData,AVCU_CDM_API_SessionCallback sessionCallback);
            void GetSessionCallback( AVCU_CDM_API_SessionCallback *sessionCallback);
            void GetSessionCallbackData( void **sessionCbPrivData);
            SYSTEM_STATUS UnsetKeyInVgcDrm(AVCU_CDM_KeyTable_Entry *pKeyTblEntryKeyToUnset);
            void SetMediaKeySystemType(CdmMediaKeySystemType mediaKeySystemType){ m_mediaKeySystemType=mediaKeySystemType;}
            CdmMediaKeySystemType GetMediaKeySystemType(void){return m_mediaKeySystemType;}
            SYSTEM_STATUS GetCdmDecrypterSession(const ACVU_CDM_RAW_DATA *kid, CdmDecrypterSession **pCdmDecrypterSessionInstance);
            SYSTEM_STATUS GetCdmDecrypterSession(CdmDecrypterSession **pCdmDecrypterSessionInstance);
            SYSTEM_STATUS InitCDMDecrypterSessionMutex();
            SYSTEM_STATUS LockCDMDecrypterSessionMutex();
            SYSTEM_STATUS UnLockCDMDecrypterSessionMutex();
            SYSTEM_STATUS DestroyCDMDecrypterSessionMutex();
            SYSTEM_STATUS SetCacheDirectory(SYSTEMLOCATOR_Handle cacheDirLocatorHandle);
            SYSTEM_STATUS SetCacheFsAccessor(AbrWrapper::CacheFileSystemAccessor *fileAccessor);
            SYSTEMUTIL_THR_Mutex_t GetCDMDecrypterSessionMutex(void) { return m_cdmDecrypterSessionMutex; }
            AVCU_API_SESSION_TYPE GetAvcuSessionType(void) { return m_avcuSessionType; }
            SYSTEM_STATUS SetCacheDirHandle(SYSTEMLOCATOR_Handle cacheDirLocatorHandle);
            SYSTEMLOCATOR_Handle GetCacheDirHandle();
            AbrWrapper::CacheFileSystemAccessor *GetCacheFsAccessor(void);
            void SetSecureOutputType(uint8_t avcuSessionSecureOutputType){ m_avcuSessionSecureOutputType=avcuSessionSecureOutputType;}
            uint8_t IsOutputSecure(void){return m_avcuSessionSecureOutputType;}

#ifdef FEATURE_NETFLIX_PLAYREADY_DRM
            SYSTEM_STATUS PlayReadyDRMInitialize_Netflix(void);
            void          PlayReadyDRMUninitialize_Netflix(void);
            SYSTEM_STATUS CDM_HandleSecureStop_Services(const uint8_t *pEventData, uint32_t eventDataLen);
#endif
        private:
            CdmMediaKeySystemType m_mediaKeySystemType;
            VGC_DRM_HANDLE m_vgcDrmObject; /* VGC DRM Object */
            CdmVgcDrmObjectState m_cdmVgcDrmObjectState;
            uint32_t            m_cdmDecrypterSessionCount;
            CdmDecrypterFactory *m_cdmDecrypterFactoryInstance;
            AVCU_CDM_API_DECRYPTER_HANDLE m_cdmDecrypterSessionObj[MAX_CDM_DECRYPTER_SESSION];
            SYSTEMUTIL_DLIST_List_t m_cdmKeyTable; /* Dynamic List for storing KID, Key, VGC DRM Key handle mapping */
            SYSTEMUTIL_THR_Mutex_t   m_cdmDecrypterSessionMutex; 
            CdmInstanceCallback m_cdmInstanceCb;
            void               *m_cdmInstanceCbPrivData;
            uint32_t            m_avcuSessionHandle;
            uint8_t             m_avcuSessionSecureOutputType;
            uint16_t            m_vgcNumKeysSet;
            uint16_t            m_decryptionTimestamp;
            bool                m_DrmPlatformInitialized;
            AVCU_CDM_API_SessionCallback m_sessionCallback;
            void               *m_sessionCbPrivData;
            AVCU_API_SESSION_TYPE m_avcuSessionType;
            SYSTEMLOCATOR_Handle m_cacheDirHandle;
            AbrWrapper::CacheFileSystemAccessor *m_cacheFsAccessor;

#ifdef FEATURE_NETFLIX_PLAYREADY_DRM
            void                *m_poAppContext;
            uint8_t             *m_pbOpaqueBuffer;
            uint8_t             *m_pbRevocationBuffer;
            char                *m_drmStoragePath;
#endif
            SYSTEM_STATUS CreateCdmDecrypterInstance();
            SYSTEM_STATUS SetKeyInVgcDrm(AVCU_CDM_KeyTable_Entry *pKeyTblEntryKeyToSet);
            SYSTEM_STATUS EnsureKeyIsSetInVgcDrm(AVCU_CDM_KeyTable_Entry *pKeyTblEntryToSetInVgc);
            SYSTEM_STATUS DecryptDataVgcDrm(AVCU_CDM_KeyTable_Entry    *pKeyTblEntryToDecrypt,
                                            const uint8_t               *pCiphertext,
                                            const uint32_t              ciphertextLen,
                                            const ACVU_CDM_RAW_DATA     *iv,
                                            uint8_t                     *pCleartext);

    };

    SYSTEM_STATUS GetCdmDecrypterSessionInstance(const AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle, CdmDecrypterSession ** cdmDecrypterSessionInstance);
    SYSTEM_STATUS GetCdmDecrypterSessionInstanceAndCdmInstance(const AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle, CdmDecrypterSession ** cdmDecrypterSessionInstance,
    AVCU_CDM_API_INSTANCE_HANDLE *pcdmInstanceHandle);
    CdmInstance* GetCdmInstance(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle);
    SYSTEM_STATUS GetCdmInstanceFromAvcuSession(uint32_t avcuSessionHandle, CdmInstance **ppCdmInstance);
};

#endif   /* _cplusplus_ */
#endif /* _AVCU_CDM_DECRYPTER_HPP_ */

