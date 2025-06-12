extern "C"
{
#include "diag_log.h"
#include "abrdiagnostics.h"
}

#include "abr_wrapper_pre_processor.hpp"
#include "abr_wrapper_worker_controller.hpp"
#include "abr_wrapper_EVPDecrypter_worker.hpp"
#include "avcu_common.h"
#include "avcu_cdm_api.h"
#include "avcu_cdm_config.h"
#include "avcu_cdm_common.h"

#define KEYID_LENGTH 16
#define EXT_X_KEY_AES_128 "#EXT-X-KEY:METHOD=AES-128"

/* NOTE:: This should be taken from the scheme_type field of the "schm" box in the future
 * from manifest to ABR-C and same data will be paased from ABR-C to AVCU. As of now, we
 * hardcode this value.
 */
#define PSSH_APP_DATA         "cenc"
#define PSSH_APP_DATA_LENGTH    4

#define DRM_KEY_TYPE_WIDEVINE      "widevine"
#define DRM_KEY_TYPE_PLAYREADY     "playready"
#define DRM_KEY_TYPE_CLEARKEY      "clearkey"

using namespace AbrWrapper;

extern "C"{
extern AVCU_ABR_DIAGNOSTICS g_avcu_diagnostics;
}

PreProcessor::PreProcessor(uint32_t avcu_session, WorkerController * p_worker_controller,EVPDecrypter * p_EVPDecrypter_worker) :
    m_abr_session(NULL),
    m_avcu_session(avcu_session),
    m_worker_controller(p_worker_controller),
    m_EVPDecrypter_worker(p_EVPDecrypter_worker),
    m_pssh_request(NULL),
    m_decrypt_handler(NULL),
    m_license_handler(NULL),
    m_eof_handled_cb(NULL),
    m_key_uri_data(NULL)
    {
    }

PreProcessor::~PreProcessor() {
    Utils::Lock::ScopedLock lock(m_lock);
    for (porting::map<unsigned char *, Request *>::iterator it = m_outstanding_requests.begin();
            it != m_outstanding_requests.end();
            it++) {
        delete it->second;
    }
    m_outstanding_requests.clear();

    if(m_pssh_request!=NULL)
    {
        delete m_pssh_request;
    }
    if(m_key_uri_data!=NULL){
        if(m_key_uri_data->pData!=NULL) {
            delete[] m_key_uri_data->pData;
        }
        delete m_key_uri_data;
    }
}

#include <iostream>

void PreProcessor::handle_key_uri_change_abr_cb(
                    ABR_SESSION session,
                    const char* uri)
{
    unsigned char *keyUri;
    uint32_t keyUriLen;

    DIAG_DECLARE_FUNCTION("handle_key_uri_change_abr_cb");

    if(uri != NULL)
    {
        DIAG_LOG_INFO(gAvcuSegmentId, ("PreProcessor::handle_key_uri_change_abr_cb called m_avcu_session: %d keyUri [%s]", m_avcu_session, uri));

        Utils::Lock::ScopedLock lock(m_lock);

        keyUriLen = strlen(uri);
        keyUri = new unsigned char[keyUriLen+1];

        if(keyUri != NULL)
        {
            strcpy((char *)keyUri, uri);
            set_key_uri((char *)keyUri,keyUriLen);
            m_EVPDecrypter_worker->handle_key_uri_change(this, static_cast<unsigned char *>(keyUri));
        }
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Key URI is NULL. Key download and decryption will fail"));
    }
}

int PreProcessor::handle_pre_process(
        ABR_SESSION session,
        const ABR_PREPROCESS_INFO *const preProcessInfo,
        const unsigned char *const sourceData,
        unsigned char *const intermediateBuffer,
        unsigned char *const destinationBuffer,
        const unsigned long dataLength,
        ABR_PREPROCESS_RESULT *const result)
{
    DIAG_DECLARE_FUNCTION("handle_pre_process");
    int ret_val = PREPROCESSING_SUCCESSFUL;
    char* enc_type = NULL;
    bool is_aes_128_enc = false;

#ifdef ABR_INTERNAL_DRM_HANDLING
    DIAG_LOG_ERROR(gAvcuSegmentId, ("ABR_INTERNAL_DRM_HANDLING defined"));
    ret_val = PREPROCESSING_FAILED;
    *result = ABR_PREPROCESS_RESULT_FAILED;
#else
    if(g_avcu_diagnostics.content_type == AVCU_API_CONTENT_TYPE_HLS)
    {
        if(preProcessInfo->drmMetadataEntriesCount > 0)
        {
            for(int i =0; i < preProcessInfo->drmMetadataEntriesCount; i++)
            {
                enc_type = strstr(preProcessInfo->drmMetadataEntries[i], EXT_X_KEY_AES_128);
                if(enc_type != NULL)
                {
                    DIAG_LOG_INFO(gAvcuSegmentId, ("Encryption type is AES-128"));
                    is_aes_128_enc = true;
                    break;
                }
            }

            Utils::Lock::ScopedLock lock(m_lock);
            m_outstanding_requests[static_cast<unsigned char *>(destinationBuffer)] =
                new Request(
                        session,
                        preProcessInfo->sectionInfoFlag,
                        preProcessInfo->streamId,
                        preProcessInfo->referencePts,
                        preProcessInfo->initialisationVectorOverride,
                        preProcessInfo->initialisationVectorOverrideLength,
                        dataLength,
                        sourceData,
                        intermediateBuffer,
                        destinationBuffer,
                        is_aes_128_enc);

            m_EVPDecrypter_worker->handle_pre_process(this, static_cast<unsigned char *>(destinationBuffer));
            ret_val = PREPROCESSING_SUCCESSFUL;
            *result = ABR_PREPROCESS_RESULT_PENDING;
        }
        else
        {
            ret_val = PREPROCESSING_FAILED;
            *result = ABR_PREPROCESS_RESULT_FAILED;
        }
    }
    else
    {
        uint8_t * keyid = NULL;

        // Search ABR_PREPROCESS_INFO for a suitable Key ID
        int i;
        for (i = 0; i < preProcessInfo->drmMetadataEntriesCount; ++i) {
            if (preProcessInfo->drmMetadataTypes[i] == ABR_DRM_METADATA_CENC_KEYID &&
                preProcessInfo->drmMetadataLengths[i] == KEYID_LENGTH)
            {
                keyid = (uint8_t *) preProcessInfo->drmMetadataEntries[i];
                break;
            }
        }

        // Check for a valid Key ID
        if (keyid == NULL) {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("No Key ID supplied - DATA WILL NOT BE DECRYPTED!"));
            ret_val = PREPROCESSING_FAILED;
            *result = ABR_PREPROCESS_RESULT_FAILED;
        }
        // Check for a valid IV
        else if (!preProcessInfo->initialisationVectorOverride) {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("NULL IV supplied - DATA WILL NOT BE DECRYPTED!"));
            ret_val = PREPROCESSING_FAILED;
            *result = ABR_PREPROCESS_RESULT_FAILED;
        }
        // Check for in-place decrypt (since it is all we support)
        else if (sourceData != destinationBuffer) {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Only in-place decrypt is supported (%p != %d) - DATA WILL NOT BE DECRYPTED!", sourceData, destinationBuffer));
            ret_val = PREPROCESSING_FAILED;
            *result = ABR_PREPROCESS_RESULT_FAILED;
        }
        else if (!m_decrypt_handler)
        {
            // No decrypt handler will be set for clear content - this is not an error case.
            ret_val = PREPROCESSING_NOT_DONE;
            *result = ABR_PREPROCESS_RESULT_SUCCESS;
        }
        else {
            {
                Utils::Lock::ScopedLock lock(m_lock);
                m_outstanding_requests[static_cast<unsigned char *>(destinationBuffer)] =
                    new Request(
                            session,
                            preProcessInfo->sectionInfoFlag,
                            preProcessInfo->streamId,
                            preProcessInfo->referencePts,
                            keyid,
                            KEYID_LENGTH,
                            preProcessInfo->initialisationVectorOverride,
                            preProcessInfo->initialisationVectorOverrideLength,
                            dataLength);
            }
            m_worker_controller->handle_pre_process(this, static_cast<unsigned char *>(destinationBuffer));
        }
    }
#endif

    return ret_val;
}

void PreProcessor::handle_key_uri_change_wc(unsigned char * keyUri)
{
    DIAG_DECLARE_FUNCTION("handle_key_uri_change_wc");

    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    if(keyUri != NULL)
    {
         status = m_key_download_handler(m_avcu_session,
                                               (const uint8_t*)MEDIA_KEY_SYSTEM_CLEARKEY_NAME,
                                               (const uint8_t*)keyUri);

         delete[] keyUri;
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId,("Invalid KeyUri"));
    }
}

void PreProcessor::handle_pre_process(unsigned char * decryptBuffer)
{
    DIAG_DECLARE_FUNCTION("handle_pre_process");

    Utils::Lock::ScopedLock lock(m_lock);

    if(g_avcu_diagnostics.content_type == AVCU_API_CONTENT_TYPE_HLS)
    {
        /* Invoke the handler to propogate the playback error */
        if (m_license_handler != NULL)
        {
            m_license_handler(m_avcu_session,
                            NULL,
                            NULL,
                            0,
                            NULL,
                            0);
        }
    }
    else
    {
        // Locate the pre processing info struct for this piece of clear content.
        porting::map<unsigned char *, Request *>::iterator it = m_outstanding_requests.find(decryptBuffer);

        if (it == m_outstanding_requests.end())
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Unable to locate preProcess request for content (%p) - PLAYBACK MAY STALL!", decryptBuffer));
        }
        else
        {
            SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
            ABR_PREPROCESS_RESULT result = ABR_PREPROCESS_RESULT_FAILED;

            if (!m_decrypt_handler)
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("No decrypt handler set for encrypted content (%p) - DATA WILL NOT BE DECRYPTED!", decryptBuffer));
            }
            else
            {
                Request * p_request = it->second;
                status = m_decrypt_handler(m_avcu_session,
                                           p_request->m_sectionInfoFlag,
                                           decryptBuffer,
                                           p_request->m_dataLength,
                                           p_request->m_keyId,
                                           p_request->m_keyIdLength,
                                           p_request->m_initialisationVectorOverride);
            }

            if (SYSTEM_STATUS_IS_OK(status))
            {
                result = ABR_PREPROCESS_RESULT_SUCCESS;
            }

            // Call ABR with the result of the pre processing
            // For now, assume that all the data was decrypted so the resultant length is
            // the same as the original length
            ABR_PREPROCESS_INFO info;
            memset(&info, 0, sizeof(info));
            Request * p_request = it->second;
            info.sectionInfoFlag = p_request->m_sectionInfoFlag;
            info.streamId = p_request->m_streamId;
            info.referencePts = p_request->m_referencePts;
#ifndef ABR_INTERNAL_DRM_HANDLING
            info.initialisationVectorOverride = p_request->m_initialisationVectorOverride;
            info.initialisationVectorOverrideLength = p_request->m_initialisationVectorOverrideLength;
#endif
            AbrNotifyPreProcessingComplete(p_request->m_session, result, &info, p_request->m_dataLength);


            // Delete the request now that we're done with it
            delete it->second;
            m_outstanding_requests.erase(it);
        }
    }
}

void PreProcessor::prepare_license_acquistion_request(
                                        ABR_SESSION session,
                                        const ABR_PREPROCESS_INFO *const preProcessInfo,
                                        int numberOfPreProcessInfo)
{
    DIAG_DECLARE_FUNCTION("prepare_license_acquistion_request");

    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    uint8_t * psshkeyAudio = NULL;
    uint8_t * psshkeyVideo = NULL;
    const char *drmKeySystemTypeFromAbr = NULL;
    char *drmKeySystemTypeFromConfig = NULL;

    int psshAudioLength=0,psshVideoLength=0,drmKeySystemTypeLengthFromAbr=0;
    int i,j,k,cencKeySystemIndex = 0,psshKeyIndex = 0;
    uint32_t drmKeySystemCount = 0;
    bool reqDrmKeyFound = false;

#ifdef ABR_INTERNAL_DRM_HANDLING
    DIAG_LOG_ERROR(gAvcuSegmentId, ("ABR_INTERNAL_DRM_HANDLING defined"));
#else  // Search ABR_PREPROCESS_INFO for a suitable Key ID

    // 1. Read "avcu_cdm.cfg" and get project config supported DRM key system details.
    if(AVCU_CDM_API_STATUS_OK != (status = AVCU_CDM_CONFIG_API_GetNumberOfKeySystemsSupported(&drmKeySystemCount)))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_CDM_CONFIG_API_GetNumberOfKeySystemsSupported failed with status (0x%X)", status));
    }
    else
    {
        for (i = 0; i < numberOfPreProcessInfo; ++i)
        {
            // 2. Receive Only DRM system ID info. from drmMetadataEntries.
            for (j = 0; j < preProcessInfo[i].drmMetadataEntriesCount; ++j)
            {
                if (preProcessInfo[i].drmMetadataTypes[j] == ABR_DRM_METADATA_CENC_SYSTEM_ID)
                {
                    ++cencKeySystemIndex;

                    // A. Get DRM system ID info from "preProcessInfo->drmMetadataEntries".
                    drmKeySystemTypeFromAbr = preProcessInfo[i].drmMetadataEntries[j];
                    drmKeySystemTypeLengthFromAbr=preProcessInfo[i].drmMetadataLengths[j];

                    // B. Case-insensitive comparison b/w drmkeysystem type from Project config and from ABR both.
                    for(uint32_t index=0; index < drmKeySystemCount; ++index)
                    {
                        if(AVCU_CDM_API_STATUS_OK != (status = AVCU_CDM_CONFIG_API_GetKeySystemTypeByIndex(index, &drmKeySystemTypeFromConfig)))
                        {
                            DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_CDM_CONFIG_API_GetKeySystemTypeByIndex failed with status (0x%X) for idx (%u)", status, index));
                            break;
                        }
                        else
                        {
                            // C. If both drmkeysystem type matches only then break both inner and outer loop.
                            if(strncasecmp(drmKeySystemTypeFromAbr, drmKeySystemTypeFromConfig, drmKeySystemTypeLengthFromAbr) == 0)
                            {
                                reqDrmKeyFound = true;
                                AVCU_LockDiagnosticsMutex();
                                /* Store DRM type for OTT playback statistics. */
                                if(strncasecmp(drmKeySystemTypeFromAbr, DRM_KEY_TYPE_WIDEVINE, drmKeySystemTypeLengthFromAbr) == 0)
                                {
                                    g_avcu_diagnostics.drm_type= AVCU_API_DRM_TYPE_WIDEVINE;
                                }
                                else if(strncasecmp(drmKeySystemTypeFromAbr, DRM_KEY_TYPE_PLAYREADY, drmKeySystemTypeLengthFromAbr) == 0)
                                {
                                    g_avcu_diagnostics.drm_type= AVCU_API_DRM_TYPE_PLAYREADY;
                                }
                                else if(strncasecmp(drmKeySystemTypeFromAbr, DRM_KEY_TYPE_CLEARKEY, drmKeySystemTypeLengthFromAbr) == 0)
                                {
                                    g_avcu_diagnostics.drm_type = AVCU_API_DRM_TYPE_CLEARKEY;
                                }
                                AVCU_UnlockDiagnosticsMutex();
                                break;
                            }
                        }
                    }

                    if(reqDrmKeyFound)
                    {
                        break;
                    }
                }
                else
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("This CENCkey format not supported !"));
                }
            }

            // NOTE:: If drmkey does not match, then no need to parse PsshBox info.
            if(!reqDrmKeyFound)
            {
                break;
            }
            else
            {
                // 3. Receive Only PSSHBox info. for same DRM system ID from drmMetadataEntries.
                for (j = 0; j < preProcessInfo[i].drmMetadataEntriesCount; ++j)
                {
                    if (preProcessInfo[i].drmMetadataTypes[j] == ABR_DRM_METADATA_CENC_PSSH_BOX)
                    {
                        psshKeyIndex ++;

                        // A. If drmkeysystem matches then store psshkey of corresponding drmkeysystem only.
                        if(psshKeyIndex == cencKeySystemIndex)
                        {
                            if(i==PSSH_BOX_VIDEO)
                            {
                                psshkeyVideo = (uint8_t *) preProcessInfo[i].drmMetadataEntries[j];
                                psshVideoLength=preProcessInfo[i].drmMetadataLengths[j];
                            }
                            else if(i==PSSH_BOX_AUDIO)
                            {
                                psshkeyAudio = (uint8_t *) preProcessInfo[i].drmMetadataEntries[j];
                                psshAudioLength=preProcessInfo[i].drmMetadataLengths[j];
                            }
                            else
                            {
                                DIAG_LOG_ERROR(gAvcuSegmentId, ("DataEntry for this key not configured !"));
                            }
                            break;
                        }
                    }
                    else
                    {
                        DIAG_LOG_ERROR(gAvcuSegmentId, ("This CENCkey format not supported !"));
                    }
                }
            }

            cencKeySystemIndex = psshKeyIndex = 0;
        }


        if (psshkeyAudio == NULL) {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("No psshkeyAudio supplied - DATA WILL NOT BE DECRYPTED!"));
        }
        if (psshkeyVideo == NULL) {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("No psshkeyAudio supplied - DATA WILL NOT BE DECRYPTED!"));
        }
        if (!reqDrmKeyFound) {
            /* Reset drmKeySystemTypeFromAbr params. */
            drmKeySystemTypeFromAbr = NULL;
            drmKeySystemTypeLengthFromAbr = 0;
            AVCU_LockDiagnosticsMutex();
            g_avcu_diagnostics.drm_type = AVCU_API_DRM_TYPE_INVALID;
            AVCU_UnlockDiagnosticsMutex();
            DIAG_LOG_ERROR(gAvcuSegmentId, ("No supported DRM Keysystem found - DATA WILL NOT BE DECRYPTED!"));
        }

        if(m_pssh_request==NULL)
        {
            m_pssh_request = new Request(
                        session,
                        PSSH_APP_DATA,
                        PSSH_APP_DATA_LENGTH,
                        drmKeySystemTypeFromAbr,
                        drmKeySystemTypeLengthFromAbr,
                        psshkeyAudio,
                        psshkeyVideo,
                        psshAudioLength,
                        psshVideoLength);
        }
   }
#endif //ABR_INTERNAL_DRM_HANDLING
}

void PreProcessor::handle_eof_for_download(EofHandledCb cb)
{
    m_eof_handled_cb = cb;

    m_worker_controller->handle_eof_for_download(this);
}

ABR_LICENSE_ACQUISITION_STATUS PreProcessor::handle_license_acquistion_for_download(
                                                                ABR_SESSION session,
                                                                const ABR_PREPROCESS_INFO *const preProcessInfo,
                                                                int numberOfPreProcessInfo)
{
    Utils::Lock::ScopedLock lock(m_lock);

    if (m_pssh_request == NULL)
    {
        /*  Create license request but do not send it yet. The request will be send after all of the content for the asset has been downloaded to disk. This will ensure that
         *  the license is valid for the user for as long as possible.
         *
         *  Licences has an expiration that will start counting down once the licence request has been made. In the scenario that a download takes a long time to
         *  complete (if it is paused for some reason, or if there are network connectivity issues) we don't want the licence to expire before the user gets a chance to
         *  to play back the content so we will delay sending the request for the licence until all content has been downloaded (i.e. until the asset is ready to play back).
         */
        prepare_license_acquistion_request(session, preProcessInfo, numberOfPreProcessInfo);
    }

    return ABR_LICENSE_ACQUISITION_NOT_NEEDED;
}

ABR_LICENSE_ACQUISITION_STATUS PreProcessor::handle_license_acquistion(
                                                                ABR_SESSION session,
                                                                const ABR_PREPROCESS_INFO *const preProcessInfo,
                                                                int numberOfPreProcessInfo)
{
    Utils::Lock::ScopedLock lock(m_lock);

    if (m_pssh_request == NULL)
    {
        prepare_license_acquistion_request(session, preProcessInfo, numberOfPreProcessInfo);

        if (m_pssh_request != NULL)
        {
            m_worker_controller->handle_license_acquistion(this);
        }
    }

    return ABR_LICENSE_ACQUISITION_NOT_NEEDED;
}

void PreProcessor::handle_license_acquistion()
{
    DIAG_DECLARE_FUNCTION("handle_license_acquistion");

    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    uint32_t drmKeySystemCount = 0;
    char *drmKeySystemType = NULL;
    char *drmKeySystemName = NULL;


    if(AVCU_CDM_API_STATUS_OK != (status = AVCU_CDM_CONFIG_API_GetNumberOfKeySystemsSupported(&drmKeySystemCount)))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_CDM_CONFIG_API_GetNumberOfKeySystemsSupported failed with status (0x%X)", status));
    }
    else
    {
        if ((m_pssh_request!=NULL) &&
             (m_pssh_request->m_drmKeySystemType!=NULL))
        {
            for(int indx=0; indx < drmKeySystemCount; ++indx)
            {
                // 1. Get Key System Type.
                if(AVCU_CDM_API_STATUS_OK != (status = AVCU_CDM_CONFIG_API_GetKeySystemTypeByIndex(indx, &drmKeySystemType)))
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_CDM_CONFIG_API_GetKeySystemTypeByIndex failed with status (0x%X) for idx (%u)", status, indx));
                    break;
                }
                else
                {
                    // 2. If it is supported with project config Key System Type
                    if ((strncasecmp(drmKeySystemType, m_pssh_request->m_drmKeySystemType, strlen(drmKeySystemType)) == 0))
                    {
                        // 3. Get KeySystem Name for corresponding matched keysystem type from Config.
                        if(AVCU_CDM_API_STATUS_OK != (status = AVCU_CDM_CONFIG_API_GetKeySystemNameByIndex(indx, &drmKeySystemName)))
                        {
                            DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_CDM_CONFIG_API_GetKeySystemNameByIndex failed with status (0x%X) for idx (%u)", status, indx));
                        }
                        else
                        {
                            break;
                        }
                    }
                }
            }
        }

        if (m_license_handler != NULL)
        {
            m_license_handler(m_avcu_session,
                    (const uint8_t *)drmKeySystemName,
                     m_pssh_request->m_psshBox[PSSH_BOX_VIDEO],
                     m_pssh_request->m_psshKeyLength[PSSH_BOX_VIDEO],
                     m_pssh_request->m_psshappData,
                     m_pssh_request->m_psshappDataLength);
        }
    }
}

void PreProcessor::handle_eof_for_download()
{
    handle_license_acquistion();

    //For encprypted content download, MSP will internally generate download complete with success or failure status
    //depending on the license acquistion status. Hence, suppressing download complete notification for encrypted content download.
    if ((m_eof_handled_cb != NULL) &&
        (m_pssh_request == NULL))
    {
        m_eof_handled_cb(m_abr_session);
    }
}
