
extern "C" {
#include "diag_log.h"
#include "abrdiagnostics.h"
#include "avcu_api.h"
#include "avcu_ipc_common.h"
#include "avcu_cdm_api.h"
}

#include "abr_wrapper_EVPDecrypter_worker.hpp"
#include "avcu_cdm_config.h"

/*
 * Private defines
 */
#define THREAD_NAME "AVCU_EVP_DECRYPTER_WORKER_THREAD"

using namespace AbrWrapper;
/*
 * Prototypes
 */
extern "C"{
SYSTEM_STATUS AVCU_CDM_API_DecryptData( uint32_t                    avcuSessionHandle,
                                        const ACVU_CDM_RAW_DATA     *kid,
                                        uint8_t               *pCiphertext,
                                        const uint32_t              CiphertextLen,
                                        const ACVU_CDM_RAW_DATA     *iv,
                                        uint8_t                     *pCleartext);
void AVCU_API_ABRContentRetrievalErrorNotifyEx(uint32_t avcu_session_handle, AVCU_API_ERROR_STATUS *error_status);

}

// Cyper block length of AES_128
#define AES_128_CYPHER_BLOCK_LENGTH 16
static void *EVP_DECRYPTER_WORKER_Thread(void *data);

/*
 * Public methods
 */
EVPDecrypter::EVPDecrypter()
    :
    m_thread_running(false),
    m_queue_created(false),
    m_iv(NULL)
{
    memset(&m_thread, 0, sizeof(m_thread));
    memset(&m_itc_queue, 0, sizeof(m_itc_queue));
    memset(&m_thread_private_data, 0, sizeof(m_thread_private_data));
    if (m_iv == NULL){
        m_iv = new uint8_t[AES_128_CYPHER_BLOCK_LENGTH];
    }
}

EVPDecrypter::~EVPDecrypter()
{
    if (m_thread_running) {
        thread_destroy();
    }

    if (m_queue_created) {
        itc_queue_destroy();
    }
    if (m_iv != NULL){
        delete[] m_iv;
        m_iv = NULL;
    }
}

void EVPDecrypter::start(void)
{
    SYSTEM_STATUS status = itc_queue_create();
    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = thread_create();
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            itc_queue_destroy();
        }
    }
    return;
}

void EVPDecrypter::stop(void)
{
    thread_destroy();

    itc_queue_destroy();

    return;
}

SYSTEM_STATUS EVPDecrypter::handle_pre_process(AbrWrapper::PreProcessor * p_preProcessor, unsigned char * decryptBuffer)
{
    DIAG_DECLARE_FUNCTION("handle_pre_process");
    ITC_Payload payload;
    payload.handle_pre_process_payload.p_preProcessor = p_preProcessor;
    payload.handle_pre_process_payload.decryptBuffer = decryptBuffer;
    DIAG_LOG_MIL(gAvcuSegmentId, ("EVPDecrypter::handle_pre_process"));
    /* Delegate the request to the worker thread. */
    return SYSTEMITC_API_PostEvent(&m_itc_queue, EVP_ITC_MSG_ID_HANDLE_PREPROCESS, &payload, sizeof(payload));
}

SYSTEM_STATUS EVPDecrypter::handle_key_uri_change(AbrWrapper::PreProcessor * p_preProcessor,unsigned char * keyUri)
{
    DIAG_DECLARE_FUNCTION("handle_key_uri_change");
    ITC_Payload payload;
    payload.handle_key_uri_change_payload.p_preProcessor = p_preProcessor;
    payload.handle_key_uri_change_payload.keyUri = keyUri;
    DIAG_LOG_MIL(gAvcuSegmentId, ("EVPDecrypter::handle_key_uri_change"));
    /* Delegate the request to the worker thread. */
    return SYSTEMITC_API_PostEvent(&m_itc_queue, EVP_ITC_MSG_ID_HANDLE_KEY_URI_CHANGE, &payload, sizeof(payload));
}

/*
 * Private methods
 */
SYSTEM_STATUS EVPDecrypter::itc_queue_create(void)
{
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("itc_queue_create");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    status = SYSTEMITC_API_Init();
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("SYSTEMITC_API_Init() failed, status = 0x%x", status));
    }
    else
    {
        status = SYSTEMITC_API_CreateEventQueue(&m_itc_queue);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("SYSTEMITC_API_CreateEventQueue() failed, status = 0x%x", status));

            (void) SYSTEMITC_API_Term();
        }
        else
        {
            DIAG_LOG_INFO(gAvcuSegmentId, ("ITC queue %p created successfully", &m_itc_queue));
            m_queue_created = true;
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

void EVPDecrypter::itc_queue_destroy(void)
{
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("itc_queue_destroy");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    status = SYSTEMITC_API_DeleteEventQueue(&m_itc_queue);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("SYSTEMITC_API_DeleteEventQueue() failed, status = 0x%x", status));
    }
    else
    {
        m_queue_created = false;
    }

    status = SYSTEMITC_API_Term();
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("SYSTEMITC_API_Term() failed, status = 0x%x", status));
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return;
}

SYSTEM_STATUS EVPDecrypter::thread_create(void)
{
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("thread_create");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    status = SYSTEMUTIL_THR_Init();
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("SYSTEMUTIL_THR_Init() failed, status = 0x%x", status));
    }
    else
    {
        status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&m_thread, AVCU_CONFIG_FILE_NAME, THREAD_NAME);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("SYSTEMUTIL_THR_InitThreadParamFromConfigFile(..., %s, %s) failed, status = 0x%x",
                     AVCU_CONFIG_FILE_NAME, THREAD_NAME, status));
        }
        else
        {
            m_thread_private_data.p_itc_queue = &m_itc_queue;
            m_thread_private_data.p_worker_controller = this;

            status = SYSTEMUTIL_THR_Create(&m_thread, THREAD_NAME, EVP_DECRYPTER_WORKER_Thread, &m_thread_private_data, NULL);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("SYSTEMUTIL_THR_Create() failed, status = 0x%x", status));
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_INFO(gAvcuSegmentId, ("%s created successfully", THREAD_NAME));
            m_thread_running = true;
        }
        else
        {
            (void) SYSTEMUTIL_THR_Term();
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

void EVPDecrypter::thread_destroy(void)
{
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("thread_destroy");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    status = SYSTEMITC_API_PostEvent(&m_itc_queue, EVP_ITC_MSG_ID_EXIT_THREAD, NULL, 0);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("SYSTEMITC_API_PostEvent(EVP_ITC_MSG_ID_EXIT_THREAD, ...) failed, status = 0x%x", status));
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_Join(&m_thread, NULL)))
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to join %s thread", THREAD_NAME));
        }
        else
        {
            m_thread_running = false;
        }
    }

    status = SYSTEMUTIL_THR_Term();
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("SYSTEMUTIL_THR_Term() failed, status = 0x%x", status));
    }
    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
}

void EVPDecrypter::handle_key_uri_change(ITC_HandleKeyUriChangePayload* p_handlekeyUriChangePayload)
{
    DIAG_DECLARE_FUNCTION("handle_key_uri_change");
    p_handlekeyUriChangePayload->p_preProcessor->handle_key_uri_change_wc(p_handlekeyUriChangePayload->keyUri);
}

//clearkey decryption is done in context of EVP decryptor worker thread instead of abr worker controller.
//abr worker controller thread is doing many tasks which can affect due to clear key decryption opearation with openSSL.

void EVPDecrypter::handle_pre_process(ITC_HandlePreProcessPayload * p_handlePreProcessPayload)
{
    DIAG_DECLARE_FUNCTION("handle_pre_process");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);
    AVCU_API_ERROR_STATUS error_status = {0};

    Utils::Lock::ScopedLock lock(m_lock);

    SYSTEM_STATUS status;

    unsigned char * decryptBuffer = p_handlePreProcessPayload->decryptBuffer;

    // Locate the pre processing info struct for this piece of clear content.
    porting::map<unsigned char *, PreProcessor::Request *>::iterator it = p_handlePreProcessPayload->p_preProcessor->m_outstanding_requests.find(decryptBuffer);

    if (it == p_handlePreProcessPayload->p_preProcessor->m_outstanding_requests.end())
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Unable to locate preProcess request for content (%p) - PLAYBACK MAY STALL!", decryptBuffer));
    }
    else
    {
        status = AVCU_CDM_API_STATUS_ERROR;
        ABR_PREPROCESS_RESULT result = ABR_PREPROCESS_RESULT_FAILED;
        PreProcessor::Request * p_request = it->second;
        ACVU_CDM_RAW_DATA *IV_data = new ACVU_CDM_RAW_DATA;

        /* In case of circular buffer wrap around case ABR will make first and last section for main and aux data respectively
           ABR will not pass IV data for last Section so need to store last 16 bytes of main data to use the same as IV for
           aux data decryption. refer ABR_LAST_ENCRYPTED_SECTION = 0x04 in abr.h
        */
        if(!(p_request->m_sectionInfoFlag & 0x04) && (p_request->m_dataLength > AES_128_CYPHER_BLOCK_LENGTH)){
            DIAG_LOG_MIL(gAvcuSegmentId,("Store IV if Received Data has only First Section"));
            const unsigned long offsetFromEnd = p_request->m_dataLength-AES_128_CYPHER_BLOCK_LENGTH;
            memset(m_iv,0,AES_128_CYPHER_BLOCK_LENGTH);
            memcpy(m_iv,decryptBuffer+offsetFromEnd,AES_128_CYPHER_BLOCK_LENGTH);
            for(int i = 0; i < AES_128_CYPHER_BLOCK_LENGTH; i++)
            {
                DIAG_LOG_INFO(gAvcuSegmentId,("%02X ", *(m_iv + i)));
            }
        }

        // If last section data (circular buffer aux data) received and IV size is 0 use m_iv.
        if ((p_request->m_initialisationVectorOverrideLength == 0) && (p_request->m_sectionInfoFlag & 0x04))
        {
            DIAG_LOG_MIL(gAvcuSegmentId,("Use local stored IV if last section is received without IV value"));
            IV_data->size = (uint32_t)AES_128_CYPHER_BLOCK_LENGTH;
            IV_data->pData = new uint8_t [IV_data->size];
            memset(IV_data->pData, 0, IV_data->size);
            memcpy((void*)IV_data->pData,(void*)m_iv,IV_data->size);
        }
        else
        {
            IV_data->size = (uint32_t)p_request->m_initialisationVectorOverrideLength;
            IV_data->pData = new uint8_t [IV_data->size];
            memset(IV_data->pData, 0, IV_data->size);
            memcpy((void*)IV_data->pData,(void*)p_request->m_initialisationVectorOverride,IV_data->size);
        }

        DIAG_LOG_MIL(gAvcuSegmentId,("----IV: IV_data->size = %d ----", IV_data->size));
        for(int i = 0; i < IV_data->size; i++)
        {
            DIAG_LOG_INFO(gAvcuSegmentId,("%02X ", *(IV_data->pData + i)));
        }

        if(p_request->m_is_aes_128)
        {
            status = AVCU_CDM_API_DecryptData(  p_handlePreProcessPayload->p_preProcessor->m_avcu_session,
                                                p_handlePreProcessPayload->p_preProcessor->get_key_uri(),
                                                decryptBuffer,
                                                p_request->m_dataLength,
                                                (const ACVU_CDM_RAW_DATA*)IV_data,
                                                decryptBuffer);

            DIAG_LOG_MIL(gAvcuSegmentId,("AVCU_CDM_API_Decrypt-status = 0x%x", status));

            if (SYSTEM_STATUS_IS_OK(status))
            {
                result = ABR_PREPROCESS_RESULT_SUCCESS;
            }
            else
            {
                result = ABR_PREPROCESS_RESULT_FAILED;
                error_status.status = AVCU_API_STATUS_CONTENT_DECRYPTION_FAILED;
                DIAG_LOG_INFO(gAvcuSegmentId, ("EVPDecrypter::handle_pre_process failed. Reporting decryption failure error"));
                AVCU_API_ABRContentRetrievalErrorNotifyEx(p_handlePreProcessPayload->p_preProcessor->m_avcu_session, &error_status);
            }
        }
        else
        {
            result = ABR_PREPROCESS_RESULT_FAILED;
            error_status.status = AVCU_API_STATUS_UNSUPPORTED_MEDIA_KEYSYSTEM;
            DIAG_LOG_ERROR(gAvcuSegmentId, ("PreProcessor::handle_pre_process Encryption type is not AES-128. Reporting unsupported media key system error"));
            AVCU_API_ABRContentRetrievalErrorNotifyEx(p_handlePreProcessPayload->p_preProcessor->m_avcu_session, &error_status);
        }
        DIAG_LOG_MIL(gAvcuSegmentId,("ABR_PREPROCESS_RESULT-result = 0x%x", result));
        // Call ABR with the result of the pre processing
        // For now, assume that all the data was decrypted so the resultant length is
        // the same as the original length
        ABR_PREPROCESS_INFO info;
        memset(&info, 0, sizeof(info));
        info.sectionInfoFlag = p_request->m_sectionInfoFlag;
        info.streamId = p_request->m_streamId;
        info.referencePts = p_request->m_referencePts;
#ifndef ABR_INTERNAL_DRM_HANDLING
        info.initialisationVectorOverride = p_request->m_initialisationVectorOverride;
        info.initialisationVectorOverrideLength = p_request->m_initialisationVectorOverrideLength;
#endif
        AbrNotifyPreProcessingComplete(p_request->m_session, result, &info, p_request->m_dataLength);

        delete[] IV_data->pData;
        delete IV_data;
        // Delete the request now that we're done with it
        delete it->second;
        p_handlePreProcessPayload->p_preProcessor->m_outstanding_requests.erase(it);
    }
    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
}

static void *EVP_DECRYPTER_WORKER_Thread(void *data){
    EVPDecrypter::ITC_Payload payload;
#ifdef ENABLE_LP64_SUPPORT
    size_t payload_size = sizeof(EVPDecrypter::ITC_Payload);
    uintptr_t event = 0U;
#else
    uint32_t payload_size = sizeof(EVPDecrypter::ITC_Payload);
    uint32_t event = 0U;
#endif

    SYSTEM_STATUS status;

    SYSTEMITC_API_QUEUE *itc_queue = ((EVPDecrypter::ThreadPrivateData *)data)->p_itc_queue;
    EVPDecrypter *p_EVPDecrypter_worker = ((EVPDecrypter::ThreadPrivateData *)data)->p_worker_controller;

    DIAG_DECLARE_FUNCTION("EVP_DECRYPTER_WORKER_Thread");
    DIAG_LOG_MIL(gAvcuSegmentId, ("thread started with arg %p", data));

    do {
        status = SYSTEMITC_API_PendEvent(itc_queue, SYSTEMITC_API_PEND_FOREVER);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            //TBD
        }
        else
        {
            status = SYSTEMITC_API_ReadEvent(itc_queue, &event, &payload, &payload_size);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("SYSTEMITC_API_ReadEvent() failed, status = 0x%x", status));
            }
            else
            {
                switch (event) {
                    DIAG_LOG_MIL(gAvcuSegmentId, ("Received event: %u", event));
                    case EVPDecrypter::EVP_ITC_MSG_ID_EXIT_THREAD :
                        break;
                    case EVPDecrypter::EVP_ITC_MSG_ID_HANDLE_PREPROCESS :
                        {
                            p_EVPDecrypter_worker->handle_pre_process(&payload.handle_pre_process_payload);
                        }
                        break;
                    case EVPDecrypter::EVP_ITC_MSG_ID_HANDLE_KEY_URI_CHANGE :
                        {
                            p_EVPDecrypter_worker->handle_key_uri_change(&payload.handle_key_uri_change_payload);
                        }
                        break;
                    default :
                        {
                            DIAG_LOG_WARN(gAvcuSegmentId, ("Received unknown event: %u", event));
                        }
                        break;
                }
            }
        }
    } while(SYSTEM_STATUS_IS_OK(status) && (event != EVPDecrypter::EVP_ITC_MSG_ID_EXIT_THREAD));

    DIAG_LOG_MIL(gAvcuSegmentId, ("thread is exiting"));

    SYSTEMUTIL_THR_Exit(NULL);
    return NULL;
}

