#ifndef _ABR_WRAPPER_PRE_PROCESSOR_
#define _ABR_WRAPPER_PRE_PROCESSOR_
#include <stdio.h>
#include <unistd.h>

#include "ABR.h"
#include "abr_wrapper_api.h"
#include "abr_wrapper_utils.hpp"
#include "avcu_common_porting_stl.h"
#include "avcu_cdm_api.h"
#include "avcu_mem.h"
#include <iostream>

#define MAX_IV_LENGTH   (16)

/**
* Enumeration of PSSH boxes
*/
typedef enum _PSSH_BOXES{
    PSSH_BOX_VIDEO = 0,
    PSSH_BOX_AUDIO = 1,
    PSSH_BOX_SUBTITLE = 2,
    PSSH_BOX_MAX
} PSSH_BOXES;

using namespace avcu;

namespace AbrWrapper {
    class WorkerController;
    class EVPDecrypter;

    class PreProcessor : public AVCUAllocation {
        public:
            PreProcessor(uint32_t avcu_session, WorkerController * p_worker_controller,EVPDecrypter * p_EVPDecrypter_worker);
            ~PreProcessor();

            // Called from ABR thread context to set up the parameters
            // required to perform pre processing
            int handle_pre_process(
                    ABR_SESSION session,
                    const ABR_PREPROCESS_INFO *const preProcessInfo,
                    const unsigned char *const sourceData,
                    unsigned char *const intermediateBuffer,
                    unsigned char *const destinationBuffer,
                    const unsigned long dataLength,
                    ABR_PREPROCESS_RESULT *const result);
            ABR_LICENSE_ACQUISITION_STATUS handle_license_acquistion(
                    ABR_SESSION session,
                    const ABR_PREPROCESS_INFO *const preProcessInfo,
                    int numberOfPreProcessInfo);
            ABR_LICENSE_ACQUISITION_STATUS handle_license_acquistion_for_download(
                    ABR_SESSION session,
                    const ABR_PREPROCESS_INFO *const preProcessInfo,
                    int numberOfPreProcessInfo);
            void handle_key_uri_change_abr_cb(
                    ABR_SESSION session,
                    const char* uri);
            void handle_license_acquistion();

            typedef void (*EofHandledCb)(ABR_SESSION session);
            void handle_eof_for_download(EofHandledCb cb);
            void handle_eof_for_download();

            // Register the handler method that will call out to AVCU_CDM
            // to actually perform the decryption
            void register_decrypt_handler(AVCU_ABR_WRAPPER_API_DecryptHandler decryptHandler) {
                m_decrypt_handler = decryptHandler;

            }

            void register_license_handler(AVCU_ABR_WRAPPER_API_LicenseHandler licenseHandler) {
                m_license_handler = licenseHandler;
            }

            void register_key_download_handler(AVCU_ABR_WRAPPER_API_KeyDownloadHandler keyDownloadHandler) {
                m_key_download_handler = keyDownloadHandler;
            }
            // Called from worker thread context to perform decryption via AVCU_CDM
            void handle_pre_process(unsigned char * decryptBuffer);
            void handle_key_uri_change_wc(unsigned char *uri);
            void set_abr_session(ABR_SESSION session) { m_abr_session = session; }

            void set_key_uri(char *keyUri,uint32_t keyUriLen){

                if (m_key_uri_data == NULL){
                    m_key_uri_data = new ACVU_CDM_RAW_DATA;
                    m_key_uri_data->pData = new uint8_t [keyUriLen];
                }
                memset(m_key_uri_data->pData, 0, keyUriLen);
                memcpy((void*)m_key_uri_data->pData,(void*)keyUri,keyUriLen);

                m_key_uri_data->size = (uint32_t)keyUriLen;
                DIAG_LOG_MIL(gAvcuSegmentId, ("keyUri=%s and strlen[uri]=%d",m_key_uri_data->pData , m_key_uri_data->size));
            }

            const ACVU_CDM_RAW_DATA * get_key_uri(){
                return (const ACVU_CDM_RAW_DATA *)m_key_uri_data;
            }

            struct Request {
                ABR_SESSION m_session;
                int m_sectionInfoFlag;
                int m_streamId;
                ABR_PTS_90_KHZ m_referencePts;
                unsigned char * m_keyId;
                int m_keyIdLength;
                unsigned char * m_initialisationVectorOverride;
                int m_initialisationVectorOverrideLength;
                char *m_drmKeySystemType;
                int m_drmKeySystemTypeLength;
                unsigned char * m_psshappData;
                unsigned long m_dataLength;
                int m_psshappDataLength;
                unsigned char *m_psshBox[PSSH_BOX_MAX];
                unsigned int m_psshKeyLength[PSSH_BOX_MAX];
                char* m_source_buffer;
                unsigned char* m_intermediate_buffer;
                unsigned char* m_destination_buffer;
                bool m_is_aes_128;

                Request(ABR_SESSION session,
                        int sectionInfoFlag,
                        int streamId,
                        ABR_PTS_90_KHZ referencePts,
                        const unsigned char * keyId,
                        int keyIdLength,
                        const unsigned char * initialisationVectorOverride,
                        int initialisationVectorOverrideLength,
                        unsigned long dataLength) :
                    m_session(session),
                    m_sectionInfoFlag(sectionInfoFlag),
                    m_streamId(streamId),
                    m_referencePts(referencePts),
                    m_keyId(NULL),
                    m_keyIdLength(keyIdLength),
                    m_initialisationVectorOverride(NULL),
                    m_initialisationVectorOverrideLength(initialisationVectorOverrideLength),
                    m_psshappData(NULL),
                    m_dataLength(dataLength) {
                    for(int i=0;i<PSSH_BOX_MAX;i++)
                    {
                        m_psshBox[i]=NULL;
                    }
                    m_keyId = new unsigned char[keyIdLength];
                    if (m_keyId) {
                        memcpy(m_keyId, keyId, keyIdLength);
                    }
                    m_initialisationVectorOverride = new unsigned char[initialisationVectorOverrideLength];
                    if (m_initialisationVectorOverride) {
                        memcpy(m_initialisationVectorOverride, initialisationVectorOverride, initialisationVectorOverrideLength);
                    }


                }

                Request(ABR_SESSION session,
                        const char * appdata,
                        int appdatalen,
                        const char *drmkeytype,
                        int drmkeytypelen,
                        const unsigned char * psshAudioKey,
                        const unsigned char * psshVideoKey,
                        int psshAudioKeyLength,
                        int psshVideoKeyLength) :
                    m_session(session),
                    m_keyId(NULL),
                    m_initialisationVectorOverride(NULL),
                    m_psshappData(NULL),
                    m_psshappDataLength(appdatalen),
                    m_drmKeySystemType(NULL),
                    m_drmKeySystemTypeLength(drmkeytypelen){
                    m_psshKeyLength[PSSH_BOX_AUDIO]=psshAudioKeyLength;

                    for(int i=0;i<PSSH_BOX_MAX;i++)
                    {
                        m_psshBox[i]=NULL;
                    }

                    m_psshappData = new unsigned char[appdatalen];
                    if (m_psshappData) {
                        memset(m_psshappData, 0, m_psshappDataLength);
                        memcpy(m_psshappData, appdata, appdatalen);
                    }
                    m_drmKeySystemType = new char[drmkeytypelen];
                    if (m_drmKeySystemType) {
                        memset(m_drmKeySystemType, 0, drmkeytypelen);
                        memcpy(m_drmKeySystemType, drmkeytype, drmkeytypelen);
                    }
                    m_psshBox[PSSH_BOX_VIDEO] = new unsigned char[psshVideoKeyLength*2+1];
                    if (m_psshBox[PSSH_BOX_VIDEO]) {

                        int bufferLength = psshVideoKeyLength*2 +1;
                        char  destBuffer[bufferLength];
                        memset(destBuffer,0,bufferLength);
                        if(psshVideoKey!=NULL)
                        {
                             int i=0;
                            /*Convert and put in buffer the hexa decimal output in string */
                             while(i<psshVideoKeyLength)
                             {
                                  sprintf(&destBuffer[i*2],"%02X",psshVideoKey[i]);
                                  i++;
                             }
                                 destBuffer[(i*2)+1]='\0';
                         }
                        memcpy(m_psshBox[PSSH_BOX_VIDEO], destBuffer, bufferLength);

                        m_psshKeyLength[PSSH_BOX_VIDEO]=strlen(destBuffer);
                    }
                    m_psshBox[PSSH_BOX_AUDIO] = new unsigned char[psshAudioKeyLength];
                    if (m_psshBox[PSSH_BOX_AUDIO]) {
                        memcpy(m_psshBox[PSSH_BOX_AUDIO], psshAudioKey, psshAudioKeyLength);
                    }
                }

                /* This Request will save the IV and copy the Source buffer pointers which will be used
                 * further used for in place decryption and send the decrypted data will be sent back to
                 * ABR via AbrNotifyPreProcessingComplete for further demultiplexing
                 */
                Request(ABR_SESSION session,
                        int sectionInfoFlag,
                        int streamId,
                        ABR_PTS_90_KHZ referencePts,
                        const unsigned char * initialisationVectorOverride,
                        int initialisationVectorOverrideLength,
                        unsigned long dataLength,
                        const unsigned char *const sourceData,
                        unsigned char *const intermediateBuffer,
                        unsigned char *const destinationBuffer,
                        bool is_aes_128) :
                    m_session(session),
                    m_sectionInfoFlag(sectionInfoFlag),
                    m_streamId(streamId),
                    m_referencePts(referencePts),
                    m_initialisationVectorOverride(NULL),
                    m_initialisationVectorOverrideLength(initialisationVectorOverrideLength),
                    m_dataLength(dataLength),
                    m_keyId(NULL),
                    m_psshappData(NULL),
                    m_drmKeySystemType(NULL),
                    m_is_aes_128(is_aes_128){
                        for(int i=0;i<PSSH_BOX_MAX;i++)
                        {
                            m_psshBox[i] = NULL;
                        }
                        m_source_buffer = (char *)sourceData;
                        m_intermediate_buffer = (unsigned char *) intermediateBuffer;
                        m_destination_buffer = (unsigned char *) destinationBuffer;
                        m_initialisationVectorOverride = new unsigned char[initialisationVectorOverrideLength];
                        if (m_initialisationVectorOverride) {
                            memcpy(m_initialisationVectorOverride, initialisationVectorOverride, initialisationVectorOverrideLength);
                        }
                    }

                ~Request() {
                    if (m_keyId) {
                        delete[] m_keyId;
                    }
                    if (m_psshappData) {
                        delete[] m_psshappData;
                    }
                    if (m_drmKeySystemType) {
                        delete[] m_drmKeySystemType;
                    }
                    if (m_psshBox[PSSH_BOX_AUDIO]) {
                        delete[] m_psshBox[PSSH_BOX_AUDIO];
                    }
                    if (m_psshBox[PSSH_BOX_VIDEO]) {
                        delete[] m_psshBox[PSSH_BOX_VIDEO];
                    }
                    if (m_psshBox[PSSH_BOX_SUBTITLE]) {
                        delete[] m_psshBox[PSSH_BOX_SUBTITLE];
                    }
                    if (m_initialisationVectorOverride) {
                        delete[] m_initialisationVectorOverride;
                    }
                }

            };
        porting::map<unsigned char *, Request *> m_outstanding_requests; // Map of decrypt requests that are in progress
        uint32_t m_avcu_session; // Session handle - needed for decrypt callback
        private:
            ABR_SESSION m_abr_session; // Handle to the ABR session.
            WorkerController * m_worker_controller; // Pointer to worker thread, to delegate decrypt to
            EVPDecrypter * m_EVPDecrypter_worker; //Pointer to EVP worker thread, to delegate clearcase decrypt
            Request  *m_pssh_request; // pssh request received from mpd file
            AVCU_ABR_WRAPPER_API_DecryptHandler m_decrypt_handler; // Function pointer to call in order to perform decrypt
            AVCU_ABR_WRAPPER_API_LicenseHandler m_license_handler;
            AVCU_ABR_WRAPPER_API_KeyDownloadHandler m_key_download_handler;
            EofHandledCb m_eof_handled_cb;
            Utils::Lock m_lock;
            ACVU_CDM_RAW_DATA *m_key_uri_data;

            void prepare_license_acquistion_request(ABR_SESSION session, const ABR_PREPROCESS_INFO *const preProcessInfo, int numberOfPreProcessInfo);

    };
}

#endif

