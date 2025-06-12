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
#include "vg_cadrm_types.h"
#include "vgc_drm_content.h"
#ifdef __cplusplus
}
#endif

#include "avcu_cdm_utils.hpp"
#include "avcu_cdm_decrypter.hpp"
#include "avcu_cdm_statemachine.hpp"
#include "avcu_common_porting_stl.h"

#define MAX_CDM_DECRYPTER_STATES  CdmDecrypterStateId_Last

/***************************************************************************** \
  \Class
\*****************************************************************************/
#ifdef __cplusplus

using namespace avcu;

namespace CDMCPP
{
    class CdmVGCDRMData
    {
        public:
        uint8_t* m_initData;
        uint32_t m_initDataLength;
        SYSTEMSTRING_Handle m_appDataHandle;

        uint8_t* m_licenseData;
        uint32_t m_licenseLength;
        AVCU_CDM_API_SessionCallback    m_cdmSessionCallback;
        bool           m_clientIdValid;
        VG_ULONG       m_clientId;
        bool           m_sessionHandleValid;
        VG_ULONG       m_sessionHandle;

        /* Decryption Object */
        bool                             m_decryptionObjectHandleValid; // true if m_contentObjectHandle is valid
        VGC_DRM_HANDLE                   m_decryptionObjectHandle;      // handle returned by VGC_DRM_CONTENT_CreateObject
        uint32_t                         m_decryptionObjectStatusFlags;
        VGC_DRM_CONTENT_DRIVERS_PARAMS   m_decryptionObjectDrvParams;
        VGC_DRM_CONTENT_OPERATION_PARAMS m_decryptionObjectOpParams;
    };

    class CdmVGCDRMSession : public CdmDecrypterSession
    {
        public:
            CdmVGCDRMSession();
            SYSTEM_STATUS CreateSession(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                        const uint8_t* initData,
                                        uint32_t initDataLength,
                                        const SYSTEMSTRING_Handle appDataHandle);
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
                                        ACVU_CDM_RAW_DATA               *pLicenseRequest,
                                        uint32_t                        *cdmStatus);
            SYSTEM_STATUS TriggerSessionResponseCb(
                                        AVCU_CDM_API_EventType eventType,
                                        uint8_t *cdmResponseMsg,
                                        uint32_t cdmResponseMsgSize);
            SYSTEM_STATUS RequestLicense(
                                         uint8_t                             ui8LDL,
                                         const AVCU_CDM_API_SessionCallback   cdmSessionCallback,
                                         AVCU_CDM_API_EventType         *pEventType,
                                         ACVU_CDM_RAW_DATA *pLicenseRequestHandle);
            SYSTEM_STATUS UpdateDecrypter(const uint8_t*                 licenseData,
                                          uint32_t                       licenseLength,
                                          AVCU_CDM_API_SessionCallback   cdmSessionCallback,
                                          AVCU_CDM_API_EventType         *pEventType,
                                          ACVU_CDM_RAW_DATA              *pSessionID,
                                          uint32_t                       *cdmStatus);

            SYSTEM_STATUS UpdateDecrypterDeviceInstance(uint32_t   deviceInstance);

            /**
             * @brief Encodes a set of descriptors to be passed to VGC_SESSION_Open.
             *
             * Note that the asset_id and token_id should be null-terminated strings.  The complete
             * string including null terminator is written to the descriptor list.  This seems to
             * be a requirement of the VGC API.
             *
             * @param[out] buffer Pointer to a buffer in to which the encoded descriptors should be written
             * @param[in] buffer_length Total size of buffer in bytes
             * @param[in] asset_id Null-terminated asset_id string
             * @param[in] asset_id_length Length of asset_id including null terminator (i.e. not strlen)
             * @param[in] token_id Null-terminated token_id string
             * @param[in] token_id_length Length of token_id including null terminator (i.e. not strlen)
             * @param[out] descriptor_list_length Total length of encoded descriptor list will be written to this variable
             *
             * @retval #AVCU_CDM_API_STATUS_OK on success
             *         #AVCU_CDM_API_STATUS_ERROR in the event of a failure
             */
            SYSTEM_STATUS EncodeSessionDescriptorList(uint8_t * buffer,
                                                      uint32_t buffer_length,
                                                      uint8_t * asset_id,
                                                      uint32_t asset_id_length,
                                                      uint8_t * token_id,
                                                      uint32_t token_id_length,
                                                      uint32_t * descriptor_list_length);

            /**
             * @brief Decrypts a chunk.
             *
             * @param[in] sectionInfoFlag Section flags as received from ABRlibrary.
             * @param[in] buffer Pointer to the buffer containing the data to decrypt.
             * @param[in] length Size of the buffer in bytes.
             * @param[in/out] iv Initialisation vector to use when decrypting.  If decryption
             *                   is successful the next initialisation vector to use will be
             *                   written to this location.
             *
             * @retval #AVCU_CDM_API_STATUS_OK if successful
             *         #AVCU_CDM_API_STATUS_ERROR in the event of an error
             */
            SYSTEM_STATUS Decrypt(int sectionInfoFlag,
                                  uint8_t * buffer,
                                  uint32_t bufferLen,
                                  const uint8_t * keyId,
                                  uint32_t keyIdLen,
                                  uint8_t * iv);

            /**
             * @brief Retrieve decryption parameters.
             *
             * @param[out] decryptionParams Structure to receive the decryption params.
             * @retval #AVCU_CDM_API_STATUS_OK if successful
             *         #AVCU_CDM_API_STATUS_ERROR in the event of an error
             */
            SYSTEM_STATUS GetDecryptionParams(AVCU_CDM_API_SESSION_DECRYPTION_PARAMS * decryptionParams);

            bool SessionExists(const uint8_t *initData, uint32_t initDataLength);

            SYSTEM_STATUS ReCreateSession();

            SYSTEM_STATUS CloseDecrypter();
            SYSTEM_STATUS RemoveDecrypter();

            CdmDecrypterStateId GetCurrentState() { return m_currentStateId; }

            void SetCurrentState(CdmDecrypterStateId  stateId)
            {
                m_currentStateId = stateId;
            }

            static VGC_DRM_STATUS vgc_drm_client_notify_callback(VGC_DRM_HANDLE obj_handle);

            SYSTEM_EXCEPTION_Type vgcDrmOpStatusToSysException(uint32_t op_status);

            void handleVgcLicenseIdUpdate(uint32_t vgc_status, uint8_t *license_id, uint16_t license_id_length);

            void handleVgcErrorNotification(uint32_t vgc_status, uint8_t *blob, uint16_t blob_length);

            void relayErrorNotificationToCdmInstance(SYSTEM_EXCEPTION_Type exception, SYSTEMOBJECT_HANDLE object_handle);

            // Creates a VGC DRM Content Object and configures it for decryption.
            SYSTEM_STATUS CreateDecryptionObject();

            // Destroy a VGC DRM Content Object
            SYSTEM_STATUS DestroyDecryptionObject();

            // Handler for Content Operations
            VGC_DRM_STATUS handleContentOperationNotification(uint32_t operation_id, uint32_t op_status, uint32_t cookie, uint32_t dest_length, uint8_t* next_iv);

            void handleEvent(CdmDecrypterSessionEvent event, const uint8_t *pEventData, uint32_t eventDataLen);

            SYSTEM_STATUS SetDecrypterHandle (uint32_t decrypterHandle)
            {
            	decrypterHandle;
            	return AVCU_CDM_API_STATUS_OK;
            }

            virtual ~CdmVGCDRMSession();

        private:
            AVCU_CDM_API_INSTANCE_HANDLE m_cdmInstanceHandle;

            Utils::Lock m_VgcMutex;
            Utils::Condition m_VgcCondition;

            Utils::Lock m_contentOperationMutex;
            Utils::Condition m_contentOperationCondition;
            uint32_t m_contentOperationStatus;
            // Cookie value is passed to ProcessChunk call and returned in corresponding
            // OperationNotify callback.  Mainly useful for debug.
            uint32_t m_contentOperationCookie;
            // Set to true immediately before a call to VGC_DRM_CONTENT_ProcessChunk(),
            // and set to false when the OperationNotify callback indicates the
            // operation has completed.
            bool m_processChunkPending;

            // Will have memory allocated after iv_length is known (i.e. after
            // calling VGC_DRM_CONTENT_GetDrmParameters)
            // This pointer will be passed back to the ABR library, so must
            // remain valid for as long as that needs it for.  It should be
            // deleted by the destructor.
            uint8_t * m_next_iv;

            CdmVGCDRMData     m_VGCDRMData;
            CdmDecrypterStateId m_currentStateId;
            CdmDecrypterState   *m_StateList[MAX_CDM_DECRYPTER_STATES];
            SYSTEM_STATUS handleRequestLicense(CdmVGCDRMData    keyData);
            SYSTEM_STATUS handleUpdateDecrypter(CdmVGCDRMData   keyData);
            SYSTEM_STATUS handleCloseDecrypter();
            SYSTEM_STATUS handleRemoveDecrypter();

    };

};


#endif   /* _cplusplus_ */
#endif /* _AVCU_CDM_CLEARKEY_HPP_ */

