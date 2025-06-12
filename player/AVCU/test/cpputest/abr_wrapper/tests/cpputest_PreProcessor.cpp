#include "abr_wrapper_pre_processor.hpp"
#include "abr_wrapper_worker_controller.hpp"
#include "abr_api.fff.h"
#include "systemitc_api.fff.h"
#include "avcu_cdm_api.h"
#include "CppUTest/TestHarness.h"

using namespace AbrWrapper;

template<typename Tag, typename Tag::type M>
struct AccessPrivates {
    friend typename Tag::type get(Tag) {
        return M;
    }
};

struct OutstandingRequests {
    typedef std::map<unsigned char *, PreProcessor::Request *> PreProcessor::*type;
    friend type get(OutstandingRequests);
};
template struct AccessPrivates<OutstandingRequests , &PreProcessor::m_outstanding_requests>;

struct LicenseRequest {
    typedef PreProcessor::Request * PreProcessor::*type;
    friend type get(LicenseRequest);
};
template struct AccessPrivates<LicenseRequest , &PreProcessor::m_pssh_request>;

SYSTEM_STATUS testDecryptHandler (uint32_t avcu_session,
                                  int sectionInfoFlag,
                                  uint8_t *pCiphertext,
                                  uint32_t pCiphertextLen,
                                  const uint8_t *keyId,
                                  uint32_t keyIdLen,
                                  uint8_t *iv);

class TEST_GROUP_CppUTestGroupPreProcessor * preProcessorTestInstance;

static uint32_t licenseHandlerCallsCount;
static uint32_t eofHandledCbCallsCount;
void eof_handled_cb(ABR_SESSION session)
{
    eofHandledCbCallsCount++;
}

TEST_GROUP(PreProcessor)
{
    WorkerController m_worker_controller;
    PreProcessor * m_pre_processor;
    ABR_PREPROCESS_INFO m_pre_process_result;
    uint32_t m_wrapper_session;

    ABR_PREPROCESS_INFO m_pre_process_info;
    ABR_PREPROCESS_INFO *m_exp_pre_process_info;
    unsigned char m_buffer[32];
    unsigned char * m_expDecryptBuffer;
    unsigned char m_IV[16];

    bool m_decrypt_called;

    ABR_SESSION m_abr_session;

    void setup()
    {
        licenseHandlerCallsCount = 0u;
        eofHandledCbCallsCount = 0u;

        m_wrapper_session = 123456;
        m_abr_session = (void *)0xDEA2DEA2;

        m_pre_processor = new PreProcessor(m_wrapper_session, &m_worker_controller);
        preProcessorTestInstance = this;

        m_pre_process_result.initialisationVectorOverride = NULL;

        static char drmMetadataEntry[] = { '0', 'f', '1', 'e', '2', 'd', '3', 'c', '4', 'b', '5', 'a', '6', '9', '7', '8' };
        static char * drmMetadataEntries[] = { drmMetadataEntry };
        static int drmMetadataLengths[] = { sizeof(drmMetadataEntry) };
        static int drmMetadataTypes[] = { ABR_DRM_METADATA_CENC_KEYID };

        m_pre_process_info.drmMetadataEntries = drmMetadataEntries;
        m_pre_process_info.drmMetadataEntriesCount = 1;
        m_pre_process_info.drmMetadataLengths = drmMetadataLengths;
        m_pre_process_info.drmMetadataTypes = drmMetadataTypes;

        m_pre_process_info.initialisationVectorOverrideLength = 16;
        for (int i = 0; i < m_pre_process_info.initialisationVectorOverrideLength; i++)
        {
            m_IV[i] = i;
        }
        m_pre_process_info.initialisationVectorOverride = m_IV;
        m_pre_process_info.sectionInfoFlag = ABR_FIRST_ENCRYPTED_SECTION;
        m_decrypt_called = false;

        m_expDecryptBuffer = m_buffer;
        m_exp_pre_process_info = &m_pre_process_info;

        // Register a handler for the decrypt call
        m_pre_processor->register_decrypt_handler(testDecryptHandler);
    }

    void teardown()
    {
        if (m_pre_process_result.initialisationVectorOverride) {
            delete[] m_pre_process_result.initialisationVectorOverride;
        }
        RESET_FAKE(AbrNotifyPreProcessingComplete);
        RESET_FAKE(SYSTEMITC_API_PostEvent);
        delete m_pre_processor;
    }

    void make_pre_process_call(ABR_PREPROCESS_INFO *pre_process_info,
            unsigned char *buffer,
            unsigned int stream_id = 1)
    {
        ABR_PREPROCESS_RESULT pre_process_result;
        ABR_PTS_90_KHZ pts = 0xDEADBEEF;

        pre_process_info->streamId = stream_id;
        pre_process_info->referencePts = pts;

        // Call pre_processor with a pre_process request and check that
        // the correct return value is returned.
        CHECK_EQUAL(PREPROCESSING_SUCCESSFUL, m_pre_processor->handle_pre_process(
                    m_abr_session,
                    pre_process_info,
                    buffer,
                    buffer,
                    buffer,
                    32,
                    &pre_process_result));
    }

    void check_pre_process_results(ABR_SESSION session, ABR_PREPROCESS_INFO * pre_process_info, ABR_PREPROCESS_RESULT expResult = ABR_PREPROCESS_RESULT_SUCCESS)
    {
        POINTERS_EQUAL(session, AbrNotifyPreProcessingComplete_fake.arg0_val);
        LONGS_EQUAL(expResult, AbrNotifyPreProcessingComplete_fake.arg1_val);
        LONGS_EQUAL(32, AbrNotifyPreProcessingComplete_fake.arg3_val);
        LONGS_EQUAL(pre_process_info->streamId, m_pre_process_result.streamId);
        CHECK_EQUAL(pre_process_info->referencePts, m_pre_process_result.referencePts);
        LONGS_EQUAL(pre_process_info->initialisationVectorOverrideLength, m_pre_process_result.initialisationVectorOverrideLength);
        MEMCMP_EQUAL(pre_process_info->initialisationVectorOverride, m_pre_process_result.initialisationVectorOverride, pre_process_info->initialisationVectorOverrideLength);
        delete[] m_pre_process_result.initialisationVectorOverride;
        m_pre_process_result.initialisationVectorOverride = NULL;
    }
};

static SYSTEM_STATUS license_handler( const uint32_t avcuSessionHandle, const uint8_t *mediaKeySystem, const uint8_t *initData, uint32_t initDataLen, const uint8_t *appData, uint32_t appDataLen)
{
    CHECK_EQUAL(preProcessorTestInstance->m_wrapper_session, avcuSessionHandle);
    licenseHandlerCallsCount++;
    return AVCU_API_STATUS_OK;
}


void CapturePreProcessCompleteFake(const ABR_SESSION session,
        const ABR_PREPROCESS_RESULT result,
        const ABR_PREPROCESS_INFO *const preProcessingResultInfo,
        const unsigned long resultantDataLength)
{
    preProcessorTestInstance->m_pre_process_result = *preProcessingResultInfo;
    preProcessorTestInstance->m_pre_process_result.initialisationVectorOverride = new unsigned char[preProcessingResultInfo->initialisationVectorOverrideLength];
    memcpy((void*)preProcessorTestInstance->m_pre_process_result.initialisationVectorOverride, preProcessingResultInfo->initialisationVectorOverride, preProcessingResultInfo->initialisationVectorOverrideLength);
}

SYSTEM_STATUS testDecryptHandler(uint32_t avcu_session,
                                 int sectionInfoFlag,
                                 uint8_t *pCiphertext,
                                 uint32_t pCiphertextLen,
                                 const uint8_t *keyId,
                                 uint32_t keyIdLen,
                                 uint8_t *iv)
{
    LONGS_EQUAL(preProcessorTestInstance->m_wrapper_session, avcu_session);
    LONGS_EQUAL(preProcessorTestInstance->m_exp_pre_process_info->sectionInfoFlag, sectionInfoFlag);
    POINTERS_EQUAL(preProcessorTestInstance->m_expDecryptBuffer, pCiphertext);
    LONGS_EQUAL(32, pCiphertextLen);
    MEMCMP_EQUAL(preProcessorTestInstance->m_exp_pre_process_info->initialisationVectorOverride, iv, preProcessorTestInstance->m_exp_pre_process_info->initialisationVectorOverrideLength);

    // Verify that the Key Id passed to the decrypt handlers is the same
    // as present in the original pre-process info struct.
    LONGS_EQUAL(preProcessorTestInstance->m_pre_process_info.drmMetadataLengths[0], keyIdLen);
    MEMCMP_EQUAL(preProcessorTestInstance->m_pre_process_info.drmMetadataEntries[0], keyId, keyIdLen);

    preProcessorTestInstance->m_decrypt_called = true;

    return AVCU_CDM_API_STATUS_OK;
}

TEST(PreProcessor, handleLicenseAcquistionForDownload_VideoAndAudioPsshBox)
{
    m_pre_processor->register_license_handler(license_handler);

    /* Prepare ABR_PREPROCESS_INFO structure.
     */
    char* drmMetadataEntries[] = {
        "fake PSSH box 1", /* PSSH_BOX_VIDEO */
        "fake PSSH box 2", /* PSSH_BOX_AUDIO */
    };
    int drmMetadataLengths[] = {
        sizeof(drmMetadataEntries[0]),
        sizeof(drmMetadataEntries[1])
    };
    int drmMetadataTypes[] = {
        ABR_DRM_METADATA_CENC_PSSH_BOX,
        ABR_DRM_METADATA_CENC_PSSH_BOX
    };

    ABR_PREPROCESS_INFO info[1];

    info[0].drmMetadataEntriesCount = 2u;
    info[0].drmMetadataTypes = drmMetadataTypes;
    info[0].drmMetadataEntries = drmMetadataEntries;
    info[0].drmMetadataLengths = drmMetadataLengths;

    /* Check no license request has been stored yet.
     */
    CHECK(NULL == m_pre_processor->*get(LicenseRequest()));

    /* ABR calls license callback (ABR_PREPROCESS_INFO contains 2 pssh boxes, so expect request to be created).
     */
    CHECK_EQUAL(ABR_LICENSE_ACQUISITION_NOT_NEEDED, m_pre_processor->handle_license_acquistion_for_download(m_abr_session, info, 1));
    CHECK(NULL != m_pre_processor->*get(LicenseRequest()));


    /* Check lisence request hasn't been sent (it is expected to be just stored).
     */
    CHECK_EQUAL(0, licenseHandlerCallsCount);

    /* ABR signals EOF.
     *
     * Expect EOF handling to be delegated to the worker thread.
     */
    m_pre_processor->handle_eof_for_download(eof_handled_cb);

    CHECK_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);
    CHECK_EQUAL(AbrWrapper::WorkerController::ITC_MSG_ID_HANDLE_EOF_FOR_DOWNLOAD, SYSTEMITC_API_PostEvent_fake.arg1_val);

    /* Worker thread calls handle_eof_for_download(). Handler is expected to acquire the license and call complete cb.
     */
    CHECK_EQUAL(0, licenseHandlerCallsCount);
    CHECK_EQUAL(0, eofHandledCbCallsCount);

    m_pre_processor->handle_eof_for_download();

    CHECK_EQUAL(1, licenseHandlerCallsCount);
    CHECK_EQUAL(0, eofHandledCbCallsCount);
}

TEST(PreProcessor, handleLicenseAcquistionForDownload_EofSignalledButNoLicanseRequestFound)
{
    m_pre_processor->register_license_handler(license_handler);

    /* Check there's no license request stored.
     */
    CHECK(NULL == m_pre_processor->*get(LicenseRequest()));

    /* ABR signals EOF.
     *
     * Expect EOF handling to be delegated to the worker thread.
     */
    m_pre_processor->handle_eof_for_download(eof_handled_cb);

    CHECK_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);
    CHECK_EQUAL(AbrWrapper::WorkerController::ITC_MSG_ID_HANDLE_EOF_FOR_DOWNLOAD, SYSTEMITC_API_PostEvent_fake.arg1_val);

    /* Worker thread calls handle_eof_for_download().
     */
    CHECK_EQUAL(0, licenseHandlerCallsCount);
    CHECK_EQUAL(0, eofHandledCbCallsCount);

    m_pre_processor->handle_eof_for_download();

    CHECK_EQUAL(0, licenseHandlerCallsCount); // Make sure license request has not been sent.
    CHECK_EQUAL(1, eofHandledCbCallsCount);   // Expect callback to be called (EOF has been handled).
}


TEST(PreProcessor, handleLicenseAcquistionForDownload_EofCbIsNull)
{
    m_pre_processor->register_license_handler(license_handler);

    /* Check there's no license request stored.
     */
    CHECK(NULL == m_pre_processor->*get(LicenseRequest()));

    /* ABR signals EOF.
     *
     * Expect EOF handling to be delegated to the worker thread.
     */
    m_pre_processor->handle_eof_for_download(NULL);

    CHECK_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);
    CHECK_EQUAL(AbrWrapper::WorkerController::ITC_MSG_ID_HANDLE_EOF_FOR_DOWNLOAD, SYSTEMITC_API_PostEvent_fake.arg1_val);

    /* Worker thread calls handle_eof_for_download().
     *
     * Expect no crash.
     */
    m_pre_processor->handle_eof_for_download();
}

TEST(PreProcessor, handleLicenseAcquistion_validRequestGetsDelegatedToWorkerThread_VideoAndAudioPsshBox)
{
    /* Prepare ABR_PREPROCESS_INFO structure.
     */
    char* drmMetadataEntries[] = {
        "fake PSSH box 1", /* PSSH_BOX_VIDEO */
        "fake PSSH box 2", /* PSSH_BOX_AUDIO */
    };
    int drmMetadataLengths[] = {
        sizeof(drmMetadataEntries[0]),
        sizeof(drmMetadataEntries[1])
    };
    int drmMetadataTypes[] = {
        ABR_DRM_METADATA_CENC_PSSH_BOX,
        ABR_DRM_METADATA_CENC_PSSH_BOX
    };

    ABR_PREPROCESS_INFO info[1];

    info[0].drmMetadataEntriesCount = 2u;
    info[0].drmMetadataTypes = drmMetadataTypes;
    info[0].drmMetadataEntries = drmMetadataEntries;
    info[0].drmMetadataLengths = drmMetadataLengths;

    /* ABR_PREPROCESS_INFO contains 2 pssh boxes (one for audio one for video) - expect request to be send to the worker thread.
     */
    CHECK_EQUAL(ABR_LICENSE_ACQUISITION_NOT_NEEDED, m_pre_processor->handle_license_acquistion(m_abr_session, info, 1));
    CHECK_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);
    CHECK_EQUAL(AbrWrapper::WorkerController::ITC_MSG_ID_HANDLE_LICENSE_ACQUISTION, SYSTEMITC_API_PostEvent_fake.arg1_val);

    /* Repeat - request should be ignored.
     */
    CHECK_EQUAL(ABR_LICENSE_ACQUISITION_NOT_NEEDED, m_pre_processor->handle_license_acquistion(m_abr_session, info, 1));
    CHECK_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);
}

TEST(PreProcessor, handleLicenseAcquistion_validRequestGetsDelegatedToWorkerThread_JustVideoPsshBox)
{
    /* Prepare ABR_PREPROCESS_INFO structure.
     */
    char* drmMetadataEntries[] = {
        "fake PSSH box 1" /* PSSH_BOX_VIDEO */
    };
    int drmMetadataLengths[] = {
        sizeof(drmMetadataEntries[0])
    };
    int drmMetadataTypes[] = {
        ABR_DRM_METADATA_CENC_PSSH_BOX
    };

    ABR_PREPROCESS_INFO info[1];

    info[0].drmMetadataEntriesCount = 1u;
    info[0].drmMetadataTypes = drmMetadataTypes;
    info[0].drmMetadataEntries = drmMetadataEntries;
    info[0].drmMetadataLengths = drmMetadataLengths;

    /* ABR_PREPROCESS_INFO contains 1 pssh box (video) - expect request to be send to the worker thread.
     */
    info[0].drmMetadataEntriesCount = 1u;

    CHECK_EQUAL(ABR_LICENSE_ACQUISITION_NOT_NEEDED, m_pre_processor->handle_license_acquistion(m_abr_session, info, 1));
    CHECK_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);
    CHECK_EQUAL(AbrWrapper::WorkerController::ITC_MSG_ID_HANDLE_LICENSE_ACQUISTION, SYSTEMITC_API_PostEvent_fake.arg1_val);
}

TEST(PreProcessor, handleLicenseAcquistion_invalidRequestsDoNotGetDelegatedToWorkerThread_NoPsshBox)
{
    /* Prepare ABR_PREPROCESS_INFO structure.
     */
   char* drmMetadataEntries[] = {
        "fake CENC_KEYID"
    };
    int drmMetadataLengths[] = {
        sizeof(drmMetadataEntries[0])
    };
    int drmMetadataTypes[] = {
        ABR_DRM_METADATA_CENC_KEYID
    };

    ABR_PREPROCESS_INFO info[1];

    info[0].drmMetadataEntriesCount = 1u;
    info[0].drmMetadataTypes = drmMetadataTypes;
    info[0].drmMetadataEntries = drmMetadataEntries;
    info[0].drmMetadataLengths = drmMetadataLengths;

    /* ABR_PREPROCESS_INFO contains 0 pssh boxes - expect request to be ignored.
     */
    CHECK_EQUAL(ABR_LICENSE_ACQUISITION_NOT_NEEDED, m_pre_processor->handle_license_acquistion(m_abr_session, info, 1));
    CHECK_EQUAL(0, SYSTEMITC_API_PostEvent_fake.call_count);
}

TEST(PreProcessor, store_and_forward_request_and_return_ok_to_abr)
{
    make_pre_process_call(&m_pre_process_info, m_buffer);

   // Check that the streamId, PTS and IV have been stored for the request
    PreProcessor::Request * stored_request = (m_pre_processor->*get(OutstandingRequests())).begin()->second;
    LONGS_EQUAL(m_pre_process_info.streamId, stored_request->m_streamId);
    CHECK_EQUAL(m_pre_process_info.referencePts, stored_request->m_referencePts);
    MEMCMP_EQUAL(m_pre_process_info.initialisationVectorOverride,
            stored_request->m_initialisationVectorOverride,
            m_pre_process_info.initialisationVectorOverrideLength);
    LONGS_EQUAL(32, stored_request->m_dataLength);
    LONGS_EQUAL(m_pre_process_info.initialisationVectorOverrideLength, stored_request->m_initialisationVectorOverrideLength);

    // Check that the correct event was posted to the worker thread
    CHECK_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);
    CHECK_EQUAL(AbrWrapper::WorkerController::ITC_MSG_ID_HANDLE_PREPROCESS, SYSTEMITC_API_PostEvent_fake.arg1_val);
}

TEST(PreProcessor, invalid_IV_pointer_is_caught)
{
    ABR_PREPROCESS_INFO pre_process_info;
    ABR_PREPROCESS_RESULT pre_process_result;

    // Copy default valid values
    pre_process_info = m_pre_process_info;

    // And then clear out the IV pointer
    pre_process_info.initialisationVectorOverride = NULL;

    // Call pre_processor with a pre_process request and check that
    // the correct return value is returned.
    CHECK_EQUAL(PREPROCESSING_FAILED, m_pre_processor->handle_pre_process(
                m_abr_session,
                &pre_process_info,
                m_buffer,
                m_buffer,
                m_buffer,
                32,
                &pre_process_result));
    CHECK_EQUAL(ABR_PREPROCESS_RESULT_FAILED, pre_process_result);
}


TEST(PreProcessor, invalid_keyid_type_is_caught)
{
    ABR_PREPROCESS_INFO pre_process_info;
    ABR_PREPROCESS_RESULT pre_process_result;

    // Copy default values for pre-process info
    pre_process_info = m_pre_process_info;

    // And set up DRM paramaters with HLS key type - ABR
    // wrapper expects CENC_KEYID type, so should reject this.
    char drmMetadataEntry[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };
    char *drmMetadataEntries[] = { drmMetadataEntry };
    int drmMetadataLengths[] = { sizeof(drmMetadataEntry) };
    int drmMetadataTypes[] = { ABR_DRM_METADATA_HLS_KEY };
    pre_process_info.drmMetadataEntries = drmMetadataEntries;
    pre_process_info.drmMetadataEntriesCount = 1;
    pre_process_info.drmMetadataLengths = drmMetadataLengths;
    pre_process_info.drmMetadataTypes = drmMetadataTypes;

    // Call pre_processor with a pre_process request and check that
    // the correct return value is returned.
    CHECK_EQUAL(PREPROCESSING_FAILED, m_pre_processor->handle_pre_process(
                m_abr_session,
                &pre_process_info,
                m_buffer,
                m_buffer,
                m_buffer,
                32,
                &pre_process_result));
    CHECK_EQUAL(ABR_PREPROCESS_RESULT_FAILED, pre_process_result);
}

TEST(PreProcessor, invalid_keyid_length_is_caught)
{
    ABR_PREPROCESS_INFO pre_process_info;
    ABR_PREPROCESS_RESULT pre_process_result;

    // Copy default values for pre-process info
    pre_process_info = m_pre_process_info;

    // And set up a CENC_KEYID with the wrong length.  ABR wrapper
    // expects a 16 byte key, so should reject a 15 byte key.
    char drmMetadataEntry[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14 };
    char *drmMetadataEntries[] = { drmMetadataEntry };
    int drmMetadataLengths[] = { sizeof(drmMetadataEntry) };
    int drmMetadataTypes[] = { ABR_DRM_METADATA_HLS_KEY };
    pre_process_info.drmMetadataEntries = drmMetadataEntries;
    pre_process_info.drmMetadataEntriesCount = 1;
    pre_process_info.drmMetadataLengths = drmMetadataLengths;
    pre_process_info.drmMetadataTypes = drmMetadataTypes;

    // Call pre_processor with a pre_process request and check that
    // the correct return value is returned.
    int status = m_pre_processor->handle_pre_process(
                m_abr_session,
                &pre_process_info,
                m_buffer,
                m_buffer,
                m_buffer,
                32,
                &pre_process_result);
    CHECK_EQUAL(PREPROCESSING_FAILED, status);

    CHECK_EQUAL(ABR_PREPROCESS_RESULT_FAILED, pre_process_result);
}

TEST(PreProcessor, pre_process_callback_without_decrypt_handler_gives_not_done_response_to_ABR)
{
    m_pre_processor->register_decrypt_handler(NULL);
    ABR_PREPROCESS_RESULT pre_process_result;
    LONGS_EQUAL(PREPROCESSING_NOT_DONE, m_pre_processor->handle_pre_process(
                m_abr_session,
                &m_pre_process_info,
                m_buffer,
                m_buffer,
                m_buffer,
                32,
                &pre_process_result));
    CHECK_EQUAL(ABR_PREPROCESS_RESULT_SUCCESS, pre_process_result);
}

TEST(PreProcessor, pre_processor_can_track_requests_for_multiple_streams)
{
    // Put three requests on for three different streams
    ABR_PREPROCESS_INFO pre_process_info[3];
    unsigned char buffer1[32];
    unsigned char buffer2[32];
    unsigned char buffer3[32];

    unsigned char IV1[] = {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15};
    unsigned char IV2[] = {15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0};
    unsigned char IV3[] = {0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7};

    // Initialise all drm metadata to the normal defaults
    for (int i = 0; i < 3; ++i)
    {
        pre_process_info[i].drmMetadataEntries = m_pre_process_info.drmMetadataEntries;
        pre_process_info[i].drmMetadataEntriesCount = m_pre_process_info.drmMetadataEntriesCount;
        CHECK_EQUAL(1, pre_process_info[i].drmMetadataEntriesCount);
        pre_process_info[i].drmMetadataLengths = m_pre_process_info.drmMetadataLengths;
        pre_process_info[i].drmMetadataTypes = m_pre_process_info.drmMetadataTypes;
    }

    pre_process_info[0].initialisationVectorOverride = IV1;
    pre_process_info[0].initialisationVectorOverrideLength = 16;

    make_pre_process_call(&pre_process_info[0], buffer1, 1);

    CHECK_EQUAL(1, (m_pre_processor->*get(OutstandingRequests())).size());

    pre_process_info[1].initialisationVectorOverride = IV2;
    pre_process_info[1].initialisationVectorOverrideLength = 16;

    make_pre_process_call(&pre_process_info[1], buffer2, 2);

    CHECK_EQUAL(2, (m_pre_processor->*get(OutstandingRequests())).size());

    pre_process_info[2].initialisationVectorOverride = IV3;
    pre_process_info[2].initialisationVectorOverrideLength = 16;

    make_pre_process_call(&pre_process_info[2], buffer3, 3);

    CHECK_EQUAL(3, (m_pre_processor->*get(OutstandingRequests())).size());

    // Now pull the requests off (in a different order to how they were put on)
    // and check that the correct parameters are passed to the ABR API calls
    AbrNotifyPreProcessingComplete_fake.custom_fake = CapturePreProcessCompleteFake;

    // Call pre process to perform the decrypt
    m_expDecryptBuffer = buffer2;
    m_exp_pre_process_info = &pre_process_info[1];
    m_pre_processor->handle_pre_process(buffer2);

    // Check that ABR has been called to signal that the request has completed
    LONGS_EQUAL(1, AbrNotifyPreProcessingComplete_fake.call_count);
    check_pre_process_results(m_abr_session, &pre_process_info[1]);

    CHECK_EQUAL(2, (m_pre_processor->*get(OutstandingRequests())).size());

    m_expDecryptBuffer = buffer3;
    m_exp_pre_process_info = &pre_process_info[2];
    m_pre_processor->handle_pre_process(buffer3);
    // Check that ABR has been called to signal that the request has completed
    LONGS_EQUAL(2, AbrNotifyPreProcessingComplete_fake.call_count);
    check_pre_process_results(m_abr_session, &pre_process_info[2]);

    CHECK_EQUAL(1, (m_pre_processor->*get(OutstandingRequests())).size());

    m_expDecryptBuffer = buffer1;
    m_exp_pre_process_info = &pre_process_info[0];
    m_pre_processor->handle_pre_process(buffer1);
    // Check that ABR has been called to signal that the request has completed
    LONGS_EQUAL(3, AbrNotifyPreProcessingComplete_fake.call_count);
    check_pre_process_results(m_abr_session, &pre_process_info[0]);

    CHECK_TRUE((m_pre_processor->*get(OutstandingRequests())).empty());
}

TEST(PreProcessor, pre_processor_fails_if_decrypt_not_in_place)
{
    unsigned char buffer1[32];
    unsigned char buffer2[32];
    unsigned char buffer3[32];

    ABR_PREPROCESS_RESULT pre_process_result;

    // Call pre_processor with a pre_process request and check that
    // the correct return value is returned.
    CHECK_EQUAL(PREPROCESSING_FAILED, m_pre_processor->handle_pre_process(
                m_abr_session,
                &m_pre_process_info,
                buffer1,
                buffer2,
                buffer3,
                32,
                &pre_process_result));

    CHECK_EQUAL(ABR_PREPROCESS_RESULT_FAILED, pre_process_result);
}

TEST(PreProcessor, pre_process_calls_decrypt_handler_and_passes_result_to_ABR)
{
    AbrNotifyPreProcessingComplete_fake.custom_fake = CapturePreProcessCompleteFake;
    // Set up pre process request
    make_pre_process_call(&m_pre_process_info, m_buffer);

    // Call pre process to perform the decrypt
    m_pre_processor->handle_pre_process(m_buffer);

    CHECK_TRUE(m_decrypt_called);
    LONGS_EQUAL(1, AbrNotifyPreProcessingComplete_fake.call_count);
    check_pre_process_results(m_abr_session, &m_pre_process_info);
    // Check that the request has been removed from the list.
    CHECK_TRUE((m_pre_processor->*get(OutstandingRequests())).empty());
}

TEST(PreProcessor, pre_process_without_decrypt_handler_fails_gracefully)
{
    // Set up pre process request
    make_pre_process_call(&m_pre_process_info, m_buffer);

    m_pre_processor->register_decrypt_handler(NULL);
    // Call pre process to perform the decrypt
    m_pre_processor->handle_pre_process(m_buffer);

    // Expect ABR to have been called with a "PREPROCESSING_FAILED" status.
    LONGS_EQUAL(1, AbrNotifyPreProcessingComplete_fake.call_count);
    LONGS_EQUAL(ABR_PREPROCESS_RESULT_FAILED, AbrNotifyPreProcessingComplete_fake.arg1_val);
}

TEST(PreProcessor, pre_process_without_request_fails_gracefully)
{

    // Call pre process to perform the decrypt
    m_pre_processor->handle_pre_process(m_buffer);

    LONGS_EQUAL(0, AbrNotifyPreProcessingComplete_fake.call_count);
    CHECK_FALSE(m_decrypt_called);
}

SYSTEM_STATUS testFailDecryptHandler(uint32_t avcu_session,
                                     int sectionInfoFlag,
                                     uint8_t *pCiphertext,
                                     uint32_t pCiphertextLen,
                                     const uint8_t *keyId,
                                     uint32_t keyIdLen,
                                     uint8_t *iv)
{
    LONGS_EQUAL(preProcessorTestInstance->m_wrapper_session, avcu_session);
    LONGS_EQUAL(preProcessorTestInstance->m_pre_process_info.sectionInfoFlag, sectionInfoFlag);
    POINTERS_EQUAL(preProcessorTestInstance->m_buffer, pCiphertext);
    LONGS_EQUAL(32, pCiphertextLen);
    MEMCMP_EQUAL(preProcessorTestInstance->m_pre_process_info.initialisationVectorOverride, iv, preProcessorTestInstance->m_pre_process_info.initialisationVectorOverrideLength);

    // Verify that the Key Id passed to the decrypt handlers is the same
    // as present in the original pre-process info struct.
    LONGS_EQUAL(preProcessorTestInstance->m_pre_process_info.drmMetadataLengths[0], keyIdLen);
    MEMCMP_EQUAL(preProcessorTestInstance->m_pre_process_info.drmMetadataEntries[0], keyId, keyIdLen);

    preProcessorTestInstance->m_decrypt_called = true;

    return AVCU_CDM_API_STATUS_ERROR;
}


TEST(PreProcessor, pre_process_failure_from_decrypt_handler_passed_to_ABR)
{
    AbrNotifyPreProcessingComplete_fake.custom_fake = CapturePreProcessCompleteFake;
    // Set up pre process request
    make_pre_process_call(&m_pre_process_info, m_buffer);

    // Register a handler for the decrypt call
    m_pre_processor->register_decrypt_handler(testFailDecryptHandler);
    // Call pre process to perform the decrypt
    m_pre_processor->handle_pre_process(m_buffer);

    CHECK_TRUE(m_decrypt_called);
    LONGS_EQUAL(1, AbrNotifyPreProcessingComplete_fake.call_count);
    check_pre_process_results(m_abr_session, &m_pre_process_info, ABR_PREPROCESS_RESULT_FAILED);
}

const unsigned char next_iv[] = { 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0 };

SYSTEM_STATUS testDecryptHandlerThatMutatesIv(uint32_t avcu_session,
                                              int sectionInfoFlag,
                                              uint8_t *pCiphertext,
                                              uint32_t pCiphertextLen,
                                              const uint8_t *keyId,
                                              uint32_t keyIdLen,
                                              uint8_t *iv)
{
    memcpy(iv, next_iv, sizeof(next_iv));

    preProcessorTestInstance->m_decrypt_called = true;

    return AVCU_CDM_API_STATUS_OK;
}

TEST(PreProcessor, pre_process_success_sends_next_iv_back_to_ABR)
{
    AbrNotifyPreProcessingComplete_fake.custom_fake = CapturePreProcessCompleteFake;

    ABR_PREPROCESS_INFO pre_process_info;

    pre_process_info = m_pre_process_info;

    unsigned char iv[] = { 0, 1, 2, 3, 8, 9, 10, 11, 4, 5, 6, 7, 12, 13, 14, 15 };
    pre_process_info.initialisationVectorOverride = iv;

    // Register a handler for the decrypt call.  This custom handler
    // writes a new IV to the IV field.
    m_pre_processor->register_decrypt_handler(testDecryptHandlerThatMutatesIv);

    // Do the pre-processing - first the simulated call from ABR to put
    // the request on the worker queue, then the call to process it in
    // the simulated worker thread context.  This should call the ABR
    // notification callback.  In here, we check that the next_iv is
    // passed back to the ABR library correctly.
    make_pre_process_call(&pre_process_info, m_buffer);
    m_pre_processor->handle_pre_process(m_buffer);

    CHECK_TRUE(m_decrypt_called);
    LONGS_EQUAL(1, AbrNotifyPreProcessingComplete_fake.call_count);

    MEMCMP_EQUAL(next_iv, preProcessorTestInstance->m_pre_process_result.initialisationVectorOverride, sizeof(next_iv));
}
