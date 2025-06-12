/*
 * Copyright (c) 2012: NDS Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#include "platTypes.h"
#include "wintypes.h"
#include "pkResult.h"
#include "IXDrm.h"
#include "IPTVPhysMemMgr.h"

#include "gtest/gtest.h"

#include "ABR.h"
#include "ABRBridgeBase.h"
#include "ABRBridgeSmoothStream.h"
#include "WorkThread.h"
#include "DelivererContextLoop.h"

#include "SSPKWrapperTest.h"
#include "vgcdrm_mock.h"

#include "AutoLock.h"
#include "vgc_drm.h"
#include "CXDrm.h"

#include <map>


void testHandlePes(ABR_SESSION, const ABR_PES *const pes);
ABR_PTS_90_KHZ testWrappingPts(ABR_SESSION);

#define LOWER_33_BITS(x) ((x) & 0x1FFFFFFFFULL)
#define PTS_90KHZ_WRAP (0x100000000ULL)

namespace abr {

#define DEFAULT_IV_OFFSET   (13 * AES_BLOCK_SIZE)
#define CIPHERTEXT_SIZE     (14U)

porting::condition SSPKWrapperTest::m_TestCondition;
porting::mutex SSPKWrapperTest::m_TestMutex;
bool SSPKWrapperTest::m_newDecryptData = false;
bool SSPKWrapperTest::m_PreProcessingActive = false;
porting::condition SSPKWrapperTest::m_pesCBCondition;
porting::mutex SSPKWrapperTest::m_pesCBMutex;
bool SSPKWrapperTest::m_pesReceived = false;
ABR_PTS_90_KHZ SSPKWrapperTest::m_currentPts;

uint8_t expectedSource[128];

static void *m_pfnXDrmPolicyCallbackContext = NULL;
static ABR_CALLBACKS call;
static ABR_SESSION_CONFIG config;
static unsigned char drm_license_id[8] = {1, 2, 3, 4, 5, 6, 7, 8};
static unsigned char f_drm_decrypt_buffer[128] = {'\0'};

typedef struct {
    porting::string testName;
    unsigned long blockSizeMax;
    unsigned long blockSizeMin;
    unsigned long blockSizeStep;
    short blockAddressAlignment;
    char *destBuff;
    unsigned long destBuffLength;
    short inPlace;
    unsigned char drm_license_id[8];
    unsigned long drm_license_id_len;
    unsigned char * drm_decrypt_buffer;
    unsigned long drm_decrypt_buffer_len;
    uint8_t source_data[128];
    size_t source_data_len;
    bool fIsAES;
    uint64_t qwSampleID;
    uint64_t qwOffset;
    IXDRM_HRESULT expected_return_status;
} decryptData_t;

typedef std::map<porting::string, decryptData_t> decryptDataMap_t;

typedef struct
{
    struct { uint8_t rgb [16]; } oKID;
    uint32_t crc32PSSH;
}decrypt_context_t;

// Static variable to track the expected offset held in IVs
uint64_t f_IVOffset;
// Static variable to track the cumulative number of bytes of data
// processed on subsequent
unsigned long f_bytesProcessed;
// Static variable holding the exepcted IV - it should always arrive in big endian fomat.
char f_expectedIV[16] = {19, 17, 13, 11, 7, 5, 3, 2, 0, 0, 0, 0, 0, 0, 0, 0};

// these are the parameters passed into each parameterised run of testDecrypt
static decryptData_t decryptdata[] = {

/* 0    Decrypt buffer is larger than the source buffer and multiples of blockSize Max, Min, Step and AddressAlignment */
        {"dTest0", 32ul, 16ul, 4ul, 2, NULL, 0, 1, {1, 2, 3, 4, 5, 6, 7, 8}, 8ul, f_drm_decrypt_buffer, 128,
         "* A 64 byte array of text to be used as an example data buffer *", 64, true, 0x13110D0B07050302ll, DEFAULT_IV_OFFSET, pkS_OK},

/* 1    Same as dTest1 but with source array increased in size by blockSizeMin */
        {"dTest1", 32ul, 16ul, 4ul, 2, NULL, 0, 1, {1, 2, 3, 4, 5, 6, 7, 8}, 8ul, f_drm_decrypt_buffer, 128,
         "* A 80 byte array of text to be used as an example data buffer slightly longer *", 80, true, 0x13110D0B07050302ll, DEFAULT_IV_OFFSET, pkS_OK},

/* 2    Same as dTest1 but with source array increased in size by a little less than blockSizeMin but still a multiple of blockSizeStep
 *      Will still pass as AES-CTR is stream based so final block can be less than the step size. */
        {"dTest2", 32ul, 16ul, 4ul, 2, NULL, 0, 1, {1, 2, 3, 4, 5, 6, 7, 8}, 8ul, f_drm_decrypt_buffer, 128,
         "* A 76 byte array of text to be used as an example data buffer slightly long", 76, true, 0x13110D0B07050302ll, DEFAULT_IV_OFFSET, pkS_OK},

/* 3    Same as dTest1 but with source array increased in size by a little more than blockSizeMin but still a multiple of blockSizeStep */
        {"dTest3", 32ul, 16ul, 4ul, 2, NULL, 0, 1, {1, 2, 3, 4, 5, 6, 7, 8}, 8ul, f_drm_decrypt_buffer, 128,
         "* A 84 byte array of text to be used as an example data buffer slightly longer 123 *", 84, true, 0x13110D0B07050302ll, DEFAULT_IV_OFFSET, pkS_OK},

/* 4    Same as dTest1 but with source array increased in size by a little more than blockSizeMin and not a multiple of blockSizeStep
 *      Will still pass as AES-CTR is stream based so final block can be less than the step size */
        {"dTest4", 32ul, 16ul, 4ul, 2, NULL, 0, 1, {1, 2, 3, 4, 5, 6, 7, 8}, 8ul, f_drm_decrypt_buffer, 128,
         "* A 83 byte array of text to be used as an example data buffer slightly longer 12 *", 83, true, 0x13110D0B07050302ll, DEFAULT_IV_OFFSET, pkS_OK},

/* 5    Decrypt buffer is smaller than the source buffer but remains multiples of blockSize Max, Min, Step and AddressAlignment */
        {"dTest5", 32ul, 16ul, 4ul, 2, NULL, 0, 1, {1, 2, 3, 4, 5, 6, 7, 8}, 8ul, f_drm_decrypt_buffer, 32,
         "* A 64 byte array of text to be used as an example data buffer *", 64, true, 0x13110D0B07050302ll, DEFAULT_IV_OFFSET, pkS_OK},

/* 6    Decrypt buffer is equal in size to the source buffer and both remain multiples of blockSize Max, Min, Step and AddressAlignment */
        {"dTest6", 32ul, 16ul, 4ul, 2, NULL, 0, 1, {1, 2, 3, 4, 5, 6, 7, 8}, 8ul, f_drm_decrypt_buffer, 64,
         "* A 64 byte array of text to be used as an example data buffer *", 64, true, 0x13110D0B07050302ll, DEFAULT_IV_OFFSET, pkS_OK},

/* 7    Decrypt buffer is smaller in size than blockSizeMax but remains multiples of blockSizeStep and AddressAlignment
         */
        {"dTest7", 32ul, 16ul, 4ul, 2, NULL, 0, 1, {1, 2, 3, 4, 5, 6, 7, 8}, 8ul, f_drm_decrypt_buffer, 28,
         "* A 64 byte array of text to be used as an example data buffer *", 64, true, 0x13110D0B07050302ll, DEFAULT_IV_OFFSET, pkS_OK},

/* 8    Decrypt buffer is a little bigger than blockSizeMax but by less than blockSizeMin but remains multiples of blockSizeStep and AddressAlignment */
        {"dTest8", 32ul, 16ul, 4ul, 2, NULL, 0, 1, {1, 2, 3, 4, 5, 6, 7, 8}, 8ul, f_drm_decrypt_buffer, 36,
         "* A 64 byte array of text to be used as an example data buffer *", 64, true, 0x13110D0B07050302ll, DEFAULT_IV_OFFSET, pkS_OK},

/* 9    Source buffer is not Address Aligned
 *      expect ABRBridgeSmoothStream Decrypt configuration ERROR: _drm_decrypt_buffer is not aligned to config->_blockAddressAlignment */
        {"dTest9", 32ul, 16ul, 4ul, 2, NULL, 0, 1, {1, 2, 3, 4, 5, 6, 7, 8}, 8ul, f_drm_decrypt_buffer+1, 64,
         "* At least a 64 byte array of text to be used as an example data buffer *", 64, true, 0x13110D0B07050302ll, DEFAULT_IV_OFFSET, pkE_FAIL},

/* 10   Set block size step to zero
*       expect ABRBridgeSmoothStream Decrypt configuration ERROR: _blockSizeStep must be non-zero */
        {"dTest10", 32ul, 16ul, 0ul, 2, NULL, 0, 1, {1, 2, 3, 4, 5, 6, 7, 8}, 8ul, f_drm_decrypt_buffer, 128,
         "* A 64 byte array of text to be used as an example data buffer *", 64, true, 0x13110D0B07050302ll, DEFAULT_IV_OFFSET, pkE_FAIL},

/* 11   Set blockAddressAlignment to zero
*       expect ABRBridgeSmoothStream Decrypt configuration ERROR: _blockAddressAlignment must be non-zero */
        {"dTest11", 32ul, 16ul, 4ul, 0, NULL, 0, 1, {1, 2, 3, 4, 5, 6, 7, 8}, 8ul, f_drm_decrypt_buffer, 128,
         "* A 64 byte array of text to be used as an example data buffer *", 64, true, 0x13110D0B07050302ll, DEFAULT_IV_OFFSET, pkE_FAIL},

/* 12   Set blockSizeMax to zero
*       expect ABRBridgeSmoothStream Decrypt configuration ERROR: _blockSizeMax must be non-zero */
        {"dTest12", 0ul, 16ul, 4ul, 2, NULL, 0, 1, {1, 2, 3, 4, 5, 6, 7, 8}, 8ul, f_drm_decrypt_buffer, 128,
         "* A 64 byte array of text to be used as an example data buffer *", 64, true, 0x13110D0B07050302ll, DEFAULT_IV_OFFSET, pkE_FAIL},

/* 13   Set inPlace to zero
*       expect ABRBridgeSmoothStream Decrypt configuration ERROR: _inPlace must be non-zero */
        {"dTest13", 32ul, 16ul, 4ul, 2, NULL, 0, 0, {1, 2, 3, 4, 5, 6, 7, 8}, 8ul, f_drm_decrypt_buffer, 128,
         "* A 64 byte array of text to be used as an example data buffer *", 64, true, 0x13110D0B07050302ll, DEFAULT_IV_OFFSET, pkE_FAIL},

/* 14   blockSizeMax not an exact multiple of blockSizeStep
*       expect ABRBridgeSmoothStream Decrypt configuration ERROR: _blockSizeMax must be an exact multiple of _blockSizeStep */
        {"dTest14", 33ul, 16ul, 4ul, 2, NULL, 0, 1, {1, 2, 3, 4, 5, 6, 7, 8}, 8ul, f_drm_decrypt_buffer, 128,
         "* A 64 byte array of text to be used as an example data buffer *", 64, true, 0x13110D0B07050302ll, DEFAULT_IV_OFFSET, pkE_FAIL},

/* 15   blockSizeMin not an exact multiple of blockSizeStep
*       expect ABRBridgeSmoothStream Decrypt configuration ERROR: _blockSizeMin must be an exact multiple of _blockSizeStep */
        {"dTest15", 32ul, 17ul, 4ul, 2, NULL, 0, 1, {1, 2, 3, 4, 5, 6, 7, 8}, 8ul, f_drm_decrypt_buffer, 128,
         "* A 64 byte array of text to be used as an example data buffer *", 64, true, 0x13110D0B07050302ll, DEFAULT_IV_OFFSET, pkE_FAIL},

/* 16   drm_decrypt_buffer_len not an exact multiple of blockSizeStep
*       expect ABRBridgeSmoothStream Decrypt configuration ERROR: _drm_decrypt_buffer_len must be an exact multiple of _blockSizeStep */
        {"dTest16", 32ul, 16ul, 4ul, 2, NULL, 0, 1, {1, 2, 3, 4, 5, 6, 7, 8}, 8ul, f_drm_decrypt_buffer, 127,
         "* A 64 byte array of text to be used as an example data buffer *", 64, true, 0x13110D0B07050302ll, DEFAULT_IV_OFFSET, pkE_FAIL},

/* 17   blockAddressAlignment not an exact multiple of blockSizeStep
*       expect ABRBridgeSmoothStream Decrypt configuration ERROR: _blockSizeStep must be an exact multiple of _blockAddressAlignment */
        {"dTest17", 32ul, 16ul, 4ul, 3, NULL, 0, 1, {1, 2, 3, 4, 5, 6, 7, 8}, 8ul, f_drm_decrypt_buffer, 128,
         "* A 64 byte array of text to be used as an example data buffer *", 64, true, 0x13110D0B07050302ll, DEFAULT_IV_OFFSET, pkE_FAIL}
};

static const decryptDataMap_t::value_type rawData[] = {
        decryptDataMap_t::value_type("dTest0",  decryptdata[0]),
        decryptDataMap_t::value_type("dTest1",  decryptdata[1]),
        decryptDataMap_t::value_type("dTest2",  decryptdata[2]),
        decryptDataMap_t::value_type("dTest3",  decryptdata[3]),
        decryptDataMap_t::value_type("dTest4",  decryptdata[4]),
        decryptDataMap_t::value_type("dTest5",  decryptdata[5]),
        decryptDataMap_t::value_type("dTest6",  decryptdata[6]),
        decryptDataMap_t::value_type("dTest7",  decryptdata[7]),
        decryptDataMap_t::value_type("dTest8",  decryptdata[8]),
        decryptDataMap_t::value_type("dTest9",  decryptdata[9]),
        decryptDataMap_t::value_type("dTest10", decryptdata[10]),
        decryptDataMap_t::value_type("dTest11", decryptdata[11]),
        decryptDataMap_t::value_type("dTest12", decryptdata[12]),
        decryptDataMap_t::value_type("dTest13", decryptdata[13]),
        decryptDataMap_t::value_type("dTest14", decryptdata[14]),
        decryptDataMap_t::value_type("dTest15", decryptdata[15]),
        decryptDataMap_t::value_type("dTest16", decryptdata[16]),
        decryptDataMap_t::value_type("dTest17", decryptdata[17])
};

static const int numElems = sizeof rawData / sizeof rawData[0];
static decryptDataMap_t decrypt_params(rawData, rawData + numElems);

static AbrBridgeBase *bridge = NULL;

static IXDRM_HRESULT pfnCallback( XDRM_OPL_DATA *f_pOPLData, const void *f_pvContext ) {
    return pkS_OK;
}

static struct preProcessParamsType{
    ABR_SESSION s;
    ABR_PREPROCESS_INFO preProcessInfo;
    const unsigned char *sourceData;
    unsigned char *intermediateBuffer;
    unsigned char *destinationBuffer;
    unsigned long dataLength;
    ABR_PREPROCESS_RESULT preProcessAsync_result;
    unsigned char IV[16];
} f_preProcessParamsPtr;

enum processing_direction {PROCESS_FORWARDS, PROCESS_BACKWARDS};

static void mock_preProcess(processing_direction direction, unsigned char *dest_buffer, const unsigned char *source_buffer, unsigned long buffer_length)
{
    // just change the data in some way to simulate 'pre processing'
    for (unsigned long i=0; i < buffer_length; i++) {
        dest_buffer[i] = (direction == PROCESS_FORWARDS) ? source_buffer[i]+1 : source_buffer[i]-1;
    }
}

/**
 * Asynchronously process a smaller section of a chunk.
 *
 * @param[in] preProcessInfo        Information required to allow preprocessing.
 * @param[in] sourceData            The incoming data for preprocessing.
 * @param[in] intermediateBuffer    The intermediate buffer used by the host for holding data during preprocessing
 *                                  (if the host platform requires it).
 * @param[in] destinationBuffer     The output buffer for preprocessed data.
 * @param[in] dataLength            The caller specifies the number of bytes in sourceData.
 * @param[out] result               Host application may set this value where pre-processing is not successful.
 *                                  This is ignored where the return value is PREPROCESSING_SUCCESSFUL.
 *
 * @return One of PREPROCESSSING_FAILED, PREPROCESSING_NOT_DONE, PREPROCESSING_SUCCESSFUL.
 *         In the latter case, the preprocessing request has been issued but hasn't yet completed.
 *         The host will call AbrNotifyPreProcessingComplete() once it has completed.
 */
static int preProcessAsync(ABR_SESSION s,
                    const ABR_PREPROCESS_INFO *const preProcessInfo,
                    const unsigned char *const sourceData,
                    unsigned char *const intermediateBuffer,
                    unsigned char *const destinationBuffer,
                    const unsigned long dataLength,
                    ABR_PREPROCESS_RESULT *const preProcessAsync_result)
{
    // this is the call back supplied to ABRBridgeSmoothStream, it gets called from the SSPK wrapper

    // grab the mutex
    porting::mutex::scoped_lock lock(SSPKWrapperTest::m_TestMutex);

    // set a predicate to prevent spurious wake ups
    SSPKWrapperTest::m_newDecryptData = true;

    // set up the parameters to allow the completion of the pre-processing action in the main test thread
    f_preProcessParamsPtr.s = s;
    f_preProcessParamsPtr.preProcessInfo = *preProcessInfo;
    memcpy(f_preProcessParamsPtr.IV, preProcessInfo->initialisationVector, sizeof(f_preProcessParamsPtr.IV));
    f_preProcessParamsPtr.preProcessInfo.initialisationVector = f_preProcessParamsPtr.IV;
    f_preProcessParamsPtr.sourceData = sourceData;
    f_preProcessParamsPtr.intermediateBuffer = intermediateBuffer;
    f_preProcessParamsPtr.destinationBuffer = destinationBuffer;
    f_preProcessParamsPtr.dataLength = dataLength;

    *preProcessAsync_result = ABR_PREPROCESS_RESULT_PENDING;

    // signal the AsyncPreProcessor thread to do the PreProcessAction
    static_cast<porting::condition&>(SSPKWrapperTest::m_TestCondition).notify_all();

    return PREPROCESSING_SUCCESSFUL;
}

static int completePreProcessAsync(void)
{
    char debug_string[200];
    int status = PREPROCESSING_SUCCESSFUL;
    uint64_t ivOffset = (DEFAULT_IV_OFFSET + f_bytesProcessed) / AES_BLOCK_SIZE;

    f_preProcessParamsPtr.preProcessAsync_result = ABR_PREPROCESS_RESULT_SUCCESS;

    EXPECT_EQ(16, f_preProcessParamsPtr.preProcessInfo.initialisationVectorLength);

    // initialisationVector should contain the qwSampleID followed by the qwOffset presented in big endian format
    // I.e. bits 0-7 contain the qwSampleID and bits 8-15 contain the qwOffset
#ifdef IS_LITTLE_ENDIAN
    for (int i=8; i<16; i++) {
        memcpy(&f_expectedIV[i], (char *)&ivOffset + 15 - i, sizeof(char));
    }
#else
    for (int i=8; i<16; i++) {
        memcpy(&f_expectedIV[i], (char *)&ivOffset + i - 8, sizeof(char));
    }
#endif

    for (int i=0; i<16; i++) {
        EXPECT_EQ(f_expectedIV[i], f_preProcessParamsPtr.preProcessInfo.initialisationVector[i]);
    }

    unsigned long padding;
    static bool firstTime = true;
    if (firstTime || f_preProcessParamsPtr.dataLength <= AES_BLOCK_SIZE) {
        padding = 0;
    } else {
        padding = f_preProcessParamsPtr.dataLength - CIPHERTEXT_SIZE;
    }
    firstTime = false;

    memset(debug_string, 0, sizeof debug_string);
    memcpy(debug_string, (char *)(f_preProcessParamsPtr.sourceData + (size_t)padding), (size_t)CIPHERTEXT_SIZE);
    LOG_MESSAGE( "AsyncPreProcessor received: [" + porting::string((const char *)debug_string).c_str() + "] padded by " + porting::lexical_cast<porting::string>(padding) + " bytes");

    // perform a 'pre_process' operation on the buffer
    mock_preProcess(PROCESS_BACKWARDS, f_preProcessParamsPtr.destinationBuffer, f_preProcessParamsPtr.sourceData, f_preProcessParamsPtr.dataLength);

    memset(debug_string, 0, sizeof debug_string);
    memcpy(debug_string, (char *)(f_preProcessParamsPtr.destinationBuffer + (size_t)padding), (size_t)CIPHERTEXT_SIZE);
    LOG_MESSAGE( "AsyncPreProcessor result:   [" + porting::string((const char *)debug_string).c_str() + "] padded by " + porting::lexical_cast<porting::string>(padding) + " bytes");

    f_bytesProcessed += CIPHERTEXT_SIZE * (f_preProcessParamsPtr.dataLength / CIPHERTEXT_SIZE);

    return status;
}

SSPKWrapperTest::SSPKWrapperTest() : m_thread(new WorkThread<porting::shared_ptr<WorkFunctor> >) {

    // start a separate test thread for asynchronous tests
    m_thread->start();

    // initialise callback and configuration data
    memset(&call, 0, sizeof(call));
    memset(&config, 0, sizeof(config));

    f_IVOffset = 13;
    f_bytesProcessed = 0;

}

void SSPKWrapperTest::AsyncPreProcessor(void) {
    while (m_PreProcessingActive) {
        // wait until signalled by the main thread to do some decrypt preprocessing
        {
            // lock the mutex
            porting::mutex::scoped_lock lock(m_TestMutex);

            // this while loop is necessary because
            // - spurious wake ups could occur on the condition
            // - if new decrypt data has arrived already the wait will be skipped
            while(!m_newDecryptData) {
                static_cast<porting::condition&>(m_TestCondition).wait(lock);
            }

            // toggle the predicate
            m_newDecryptData = false;

        } // going out of scope to release the mutex here

        if (m_PreProcessingActive)
        {
            // complete the pre-process actions on the new data that has arrived

            // a delay can be simulated here but is not necessary
            //abr::porting::sleep(200);

            completePreProcessAsync();

            ABR_PREPROCESS_RESULT result = f_preProcessParamsPtr.preProcessAsync_result;
            ABR_SESSION session = bridge;
            const ABR_PREPROCESS_INFO *const preProcessingResultInfo = &f_preProcessParamsPtr.preProcessInfo;
            unsigned long resultantDataLength = f_preProcessParamsPtr.dataLength;

            AbrNotifyPreProcessingComplete(session, result, preProcessingResultInfo, resultantDataLength);
        }
    }
}

void SSPKWrapperTest::doAsyncPreProcessRequest::operator()() {
    getSSPKWrapperTest()->AsyncPreProcessor();
}

void SSPKWrapperTest::ActivateAsyncPreProcessor() {
    // run these actions in a separate worker thread
    porting::shared_ptr<WorkFunctor> functor(new doAsyncPreProcessRequest(this));
    m_thread->post(functor);
}

void SSPKWrapperTest::SetNextSource(const porting::string &uri) {
    const int seekPosition = 12;
    const ABR_POSITION_TYPE positionMode = ABR_POSITION_START_POINT;
    bool flushBuffer = false;
    static_cast<AbrBridgeSmoothStream *>(bridge)->setNextSource(uri, seekPosition, positionMode, flushBuffer);
}

const char * SSPKWrapperTest::getPlayreadyCustomData(void) {
    return static_cast<AbrBridgeSmoothStream *>(bridge)->m_playreadyCustomData.c_str();
}

static void create_bridge(ABR_SESSION_TYPE sessionType) {
    call._network._preProcessAsync = &preProcessAsync;
    config._protocolType = ABR_PROTOCOL_TYPE_MS_SMOOTH_STREAMING;
    config._sessionType = sessionType;
    // No need to set a logger, since the main test harness will already have set one
    bridge = CreateAbrBridgeSmoothStream(call, config);
    fp_current_instance = (abr::AbrBridgeSmoothStream *)bridge;
}

static void setup_config (void) {
    config._decrypt._blockSizeMax = 32ul;
    config._decrypt._blockSizeMin = 16ul;
    config._decrypt._blockSizeStep = 4ul;
    config._decrypt._blockAddressAlignment = 2;
    config._decrypt._destBuff = NULL;
    config._decrypt._destBuffLength = 0;
    config._decrypt._inPlace = 1;
    config._decrypt._drm_license_id = drm_license_id;
    config._decrypt._drm_license_id_len = sizeof drm_license_id;
    config._decrypt._drm_decrypt_buffer = f_drm_decrypt_buffer;
    config._decrypt._drm_decrypt_buffer_len = 128;
}

TEST_F(SSPKWrapperTest, testInit) {
    setup_config();

    create_bridge(ABR_SESSION_TYPE_DOWNLOAD);

    IXDrm* drm;
    (void)CXDrm::_CreateInstance( &drm );

    EXPECT_EQ(pkS_OK, drm->Init(&pfnCallback, m_pfnXDrmPolicyCallbackContext));

    (void)CXDrm::_DestroyInstance( drm );
    delete bridge;


    create_bridge(ABR_SESSION_TYPE_PLAYBACK);

    (void)CXDrm::_CreateInstance( &drm );

    EXPECT_EQ(pkS_OK, drm->Init(&pfnCallback, m_pfnXDrmPolicyCallbackContext));

    (void)CXDrm::_DestroyInstance( drm );
    delete bridge;

}

TEST_F(SSPKWrapperTest, testSetEnhancedData) {
    setup_config();

    size_t cbHdr = 6;
    const uint8_t pbHdr[6] = {'h', 'e', 'a', 'd', 'e', 'r'};
    size_t cbKeyID = 5;
    const uint8_t pbKeyID[5] = {'k', 'e', 'y', 'I', 'D'};

    create_bridge(ABR_SESSION_TYPE_DOWNLOAD);

    IXDrm* drm;
    (void)CXDrm::_CreateInstance( &drm );

    EXPECT_EQ(pkS_OK, drm->Init(&pfnCallback, m_pfnXDrmPolicyCallbackContext));
    EXPECT_EQ(pkS_OK, drm->SetEnhancedData( cbHdr, pbHdr, cbKeyID, pbKeyID ));

    (void)CXDrm::_DestroyInstance( drm );
    delete bridge;


    create_bridge(ABR_SESSION_TYPE_PLAYBACK);

    changeStatus(VGC_DRM_PLAYREADY_STATUS_FLAGS_OK, false);

    // Now actually set the query strings on a valid (encrypted) manifest to ensure that we get called correctly through SSPK
    SetNextSource("http://172.20.113.16/pr/asset_pr_np/asset_pr_np.ism/Manifest?media_pointer=666&media_type=newspaper");
    EXPECT_STREQ("&media_type=newspaper&media_pointer=666", mock_get_custom_data());

    (void)CXDrm::_CreateInstance( &drm );

    // Stick things in the expected order
    SetNextSource("http://Example/media/environment/media_type/media_pointer/Manifest?environment=cold&media_type=newspaper&media_pointer=666");
    EXPECT_EQ(pkS_OK, drm->Init(&pfnCallback, m_pfnXDrmPolicyCallbackContext));
    EXPECT_EQ(pkS_OK, drm->SetEnhancedData( cbHdr, pbHdr, cbKeyID, pbKeyID ));
    EXPECT_STREQ("&environment=cold&media_type=newspaper&media_pointer=666", mock_get_custom_data());

    // Stick things in the expected order, with fake strings around too..
    SetNextSource("http://Example/media/environment/media_type/media_pointer/Manifest?environment=cold&media_type=newspaper&media_pointer=666&banana=yes");
    EXPECT_EQ(pkS_OK, drm->Init(&pfnCallback, m_pfnXDrmPolicyCallbackContext));
    EXPECT_EQ(pkS_OK, drm->SetEnhancedData( cbHdr, pbHdr, cbKeyID, pbKeyID ));
    EXPECT_STREQ("&environment=cold&media_type=newspaper&media_pointer=666", mock_get_custom_data());

    // Jumble up the order in the URL, and it should still come out in the right order
    SetNextSource("http://Example/media/environment/media_type/media_pointer/Manifest?media_type=newspaper&environment=cold&banana=yes&media_pointer=666");
    EXPECT_EQ(pkS_OK, drm->Init(&pfnCallback, m_pfnXDrmPolicyCallbackContext));
    EXPECT_EQ(pkS_OK, drm->SetEnhancedData( cbHdr, pbHdr, cbKeyID, pbKeyID ));
    EXPECT_STREQ("&environment=cold&media_type=newspaper&media_pointer=666", mock_get_custom_data());

    // try the special customdata query string
    SetNextSource("http://Example/media/environment/media_type/media_pointer/Manifest?customdata=my opaque custom data string");
    EXPECT_EQ(pkS_OK, drm->Init(&pfnCallback, m_pfnXDrmPolicyCallbackContext));
    EXPECT_EQ(pkS_OK, drm->SetEnhancedData( cbHdr, pbHdr, cbKeyID, pbKeyID ));
    EXPECT_STREQ("my opaque custom data string", mock_get_custom_data());

    // the special customdata query string may not be the first token following the '?'
    SetNextSource("http://Example/media/environment/media_type/media_pointer/Manifest?environment=cold&media_type=newspaper&media_pointer=666&customdata=my opaque custom data string");
    EXPECT_EQ(pkS_OK, drm->Init(&pfnCallback, m_pfnXDrmPolicyCallbackContext));
    EXPECT_EQ(pkS_OK, drm->SetEnhancedData( cbHdr, pbHdr, cbKeyID, pbKeyID ));
    EXPECT_STREQ("my opaque custom data string", mock_get_custom_data());

    // even if the special customdata query string is preceded with an unrecognised query it should be recognised
    SetNextSource("http://Example/media/environment/media_type/media_pointer/Manifest?banana=yes&customdata=my opaque custom data string");
    EXPECT_EQ(pkS_OK, drm->Init(&pfnCallback, m_pfnXDrmPolicyCallbackContext));
    EXPECT_EQ(pkS_OK, drm->SetEnhancedData( cbHdr, pbHdr, cbKeyID, pbKeyID ));
    EXPECT_STREQ("my opaque custom data string", mock_get_custom_data());

    // the special customdata query string is taken to be all characters that follow the token name in the url, or up to but not including the next ampersand
    SetNextSource("http://Example/media/environment/media_type/media_pointer/Manifest?customdata=my opaque custom data string&environment=cold&media_type=newspaper&media_pointer=666");
    EXPECT_EQ(pkS_OK, drm->Init(&pfnCallback, m_pfnXDrmPolicyCallbackContext));
    EXPECT_EQ(pkS_OK, drm->SetEnhancedData( cbHdr, pbHdr, cbKeyID, pbKeyID ));
    EXPECT_STREQ("my opaque custom data string", mock_get_custom_data());

    // the WPDS implies we should support double-quotes in the custom data?
    SetNextSource("http://Example/media/environment/media_type/media_pointer/Manifest?customdata=\"my opaque custom data string\"");
    EXPECT_EQ(pkS_OK, drm->Init(&pfnCallback, m_pfnXDrmPolicyCallbackContext));
    EXPECT_EQ(pkS_OK, drm->SetEnhancedData( cbHdr, pbHdr, cbKeyID, pbKeyID ));
    EXPECT_STREQ("\"my opaque custom data string\"", mock_get_custom_data());

    // ampersands in the custom data are NOT supported
    SetNextSource("http://Example/media/environment/media_type/media_pointer/Manifest?customdata=\"my opaque custom &data string\"");
    EXPECT_EQ(pkS_OK, drm->Init(&pfnCallback, m_pfnXDrmPolicyCallbackContext));
    EXPECT_EQ(pkS_OK, drm->SetEnhancedData( cbHdr, pbHdr, cbKeyID, pbKeyID ));
    EXPECT_STREQ("\"my opaque custom ", mock_get_custom_data()); // expect truncation in this case!

    (void)CXDrm::_DestroyInstance( drm );
    delete bridge;
}

#define INVALID_E_PROPERTY 42

TEST_F(SSPKWrapperTest, testGetContentProperty) {
    setup_config();

    // prepare to get a property
    XDRM_CONTENT_PROPERTY eProperty;
    uint8_t pbProperty[10] = {'f', 'a', 'i', 'l', 'u', 'r', 'e', '\0'};
    uint32_t pcbProperty = 10;

    create_bridge(ABR_SESSION_TYPE_DOWNLOAD);

    IXDrm* drm;
    (void)CXDrm::_CreateInstance(&drm);

    EXPECT_EQ(pkS_OK, drm->Init(&pfnCallback, m_pfnXDrmPolicyCallbackContext));
    eProperty = (XDRM_CONTENT_PROPERTY)INVALID_E_PROPERTY;
    EXPECT_EQ(pkE_INVALID_REQUEST, drm->GetContentProperty(eProperty, pbProperty, &pcbProperty));
    EXPECT_STREQ("failure", (const char *)pbProperty);
    eProperty = XDRM_PROP_DECRYPTORSETUP;
    EXPECT_EQ(pkS_OK, drm->GetContentProperty(eProperty, pbProperty, &pcbProperty));
    EXPECT_STREQ("failure", (const char *)pbProperty);

    (void)CXDrm::_DestroyInstance(drm);
    delete bridge;


    create_bridge(ABR_SESSION_TYPE_PLAYBACK);

    (void)CXDrm::_CreateInstance(&drm);

    EXPECT_EQ(pkS_OK, drm->Init(&pfnCallback, m_pfnXDrmPolicyCallbackContext));
    eProperty = (XDRM_CONTENT_PROPERTY)INVALID_E_PROPERTY;
    EXPECT_EQ(pkE_INVALID_REQUEST, drm->GetContentProperty(eProperty, pbProperty, &pcbProperty));
    EXPECT_STREQ("failure", (const char *)pbProperty);
    eProperty = XDRM_PROP_DECRYPTORSETUP;
    EXPECT_EQ(pkS_OK, drm->GetContentProperty(eProperty, pbProperty, &pcbProperty));
    EXPECT_STREQ("success", (const char *)pbProperty);

    (void)CXDrm::_DestroyInstance(drm);
    delete bridge;
}

TEST_F(SSPKWrapperTest, testCanDecrypt) {
    setup_config();

    create_bridge(ABR_SESSION_TYPE_DOWNLOAD);

    bool abortPlayback = true;

    struct {
        struct _tagDRM_ID {
            uint8_t rgb [16];
        } oKID;
        uint32_t crc32PSSH;
        abr::AbrBridgeSmoothStream * pBridge;
    } decryptContext;

    decryptContext.pBridge = static_cast<AbrBridgeSmoothStream *>(bridge);

    IXDrm* drm;
    (void)CXDrm::_CreateInstance(&drm);

    EXPECT_EQ(pkS_OK, drm->Init(&pfnCallback, m_pfnXDrmPolicyCallbackContext));
    EXPECT_EQ(pkS_OK, drm->CanDecrypt(&decryptContext, abortPlayback));

    (void)CXDrm::_DestroyInstance(drm);
    delete bridge;


    create_bridge(ABR_SESSION_TYPE_PLAYBACK);

    abortPlayback = true;

    (void)CXDrm::_CreateInstance(&drm);

    EXPECT_EQ(pkS_OK, drm->Init(&pfnCallback, m_pfnXDrmPolicyCallbackContext));

    // supply a key to acquire a decrypt context
    size_t cbKeyID = 16;
    const uint8_t pbKeyID[16] = {0x0, 0x1, 0x2, 0x3, 0x4, 0x5, 0x6, 0x7, 0x8, 0x9, 0xA, 0xB, 0xC, 0xD, 0xE, 0xF};

    LOG_MESSAGE( " *** pbKeyID = ");
    for (int i=0; i<16; i++) {
        LOG_MESSAGE( "[" + porting::lexical_cast<porting::string>( (int)pbKeyID[i] ) +  "]");
    }

    decrypt_context_t *pvDecryptContext;
    EXPECT_EQ(pkS_OK, drm->AcquireDecryptContext(cbKeyID, pbKeyID, (void **)&pvDecryptContext));

    changeStatus(VGC_DRM_PLAYREADY_STATUS_FLAGS_ERROR,false);
    EXPECT_EQ(pkE_FAIL, drm->CanDecrypt(pvDecryptContext, abortPlayback));

    changeStatus(VGC_DRM_PLAYREADY_STATUS_FLAGS_OK, true);
    EXPECT_EQ(pkS_OK, drm->CanDecrypt(pvDecryptContext, abortPlayback));

    uint32_t returned_value;
    memcpy(&returned_value, pvDecryptContext->oKID.rgb, 4);
    EXPECT_EQ(42u, returned_value);

    EXPECT_EQ(pkS_OK, drm->ReleaseDecryptContext(cbKeyID, pbKeyID));

    (void)CXDrm::_DestroyInstance(drm);
    delete bridge;
}

TEST_F(SSPKWrapperTest, testGenerateChallenge) {
    setup_config();

    // prepare for GenerateChallenge call
    char** ppszUrl = NULL;
    const char* pszCustomData = NULL;
    char** ppszChallenge = NULL;
    bool fAllowCustomDataOverride = false;

    // Note that this method will not get called for ABR_SESSION_TYPE_DOWNLOAD
    // Because CanDecrypt will always return pkS_OK

    create_bridge(ABR_SESSION_TYPE_PLAYBACK);
    IXDrm* drm;
    (void)CXDrm::_CreateInstance(&drm);
    EXPECT_EQ(pkS_OK, drm->Init(&pfnCallback, m_pfnXDrmPolicyCallbackContext));
    EXPECT_EQ(pkS_OK, drm->GenerateChallenge(ppszUrl, pszCustomData, ppszChallenge, fAllowCustomDataOverride));
    (void)CXDrm::_DestroyInstance(drm);
    delete bridge;
}

TEST_P(SSPKWrapperTest, testDecrypt) {
    IXDrm* drm;
    (void)CXDrm::_CreateInstance(&drm);

    // initialise thread synchronisation variables
    {
        porting::mutex::scoped_lock lock(m_TestMutex);
        m_newDecryptData = false;
        m_PreProcessingActive = true;
    }

    /* Prepare the separate worker thread to handle the next asynchronous
     * preprocessAsync request generated from this thread */
    ActivateAsyncPreProcessor();

    // set up the parameterised decrypt configuration settings:
    config._decrypt._blockSizeMax = decrypt_params[GetParam()].blockSizeMax;
    config._decrypt._blockSizeMin = decrypt_params[GetParam()].blockSizeMin;
    config._decrypt._blockSizeStep = decrypt_params[GetParam()].blockSizeStep;
    config._decrypt._blockAddressAlignment = decrypt_params[GetParam()].blockAddressAlignment;
    config._decrypt._destBuff = decrypt_params[GetParam()].destBuff;
    config._decrypt._destBuffLength = decrypt_params[GetParam()].destBuffLength;
    config._decrypt._inPlace = decrypt_params[GetParam()].inPlace;
    config._decrypt._drm_license_id = decrypt_params[GetParam()].drm_license_id;
    config._decrypt._drm_license_id_len = decrypt_params[GetParam()].drm_license_id_len;
    config._decrypt._drm_decrypt_buffer = decrypt_params[GetParam()].drm_decrypt_buffer;
    config._decrypt._drm_decrypt_buffer_len = decrypt_params[GetParam()].drm_decrypt_buffer_len;

    call._smoothStreaming._handlePes = testHandlePes;

    create_bridge(ABR_SESSION_TYPE_PLAYBACK);

    IXDRM_HRESULT expected_return_status;

    expected_return_status = drm->Init(&pfnCallback, m_pfnXDrmPolicyCallbackContext);

    decrypt_context_t *pvDecryptContext;
    size_t cbKeyID = 16;
    const uint8_t pbKeyID[16] = {0x0, 0x1, 0x2, 0x3, 0x4, 0x5, 0x6, 0x7, 0x8, 0x9, 0xA, 0xB, 0xC, 0xD, 0xE, 0xF};
    EXPECT_EQ(pkS_OK, drm->AcquireDecryptContext(cbKeyID, pbKeyID, (void **)&pvDecryptContext));

    if (expected_return_status != pkS_OK) {
        EXPECT_EQ(expected_return_status, decrypt_params[GetParam()].expected_return_status);
    } else {
        uint8_t *source_data = decrypt_params[GetParam()].source_data;
        size_t source_data_length = decrypt_params[GetParam()].source_data_len;
        bool fIsAES = decrypt_params[GetParam()].fIsAES;
        uint64_t qwSampleID = decrypt_params[GetParam()].qwSampleID;
        uint64_t qwOffset = decrypt_params[GetParam()].qwOffset;

        memset(&expectedSource, 0, sizeof(expectedSource));
        memcpy(&expectedSource, decrypt_params[GetParam()].source_data, source_data_length);

        LOG_MESSAGE( "test buffer = [" + porting::string((const char *)source_data).c_str() + "]");

        unsigned char * bufferData = static_cast<unsigned char *>(malloc(source_data_length + 1));
        memset(bufferData, 0, sizeof bufferData);
        PIPTV_HAL_BUFFER dummyBuffer = new IPTV_HAL_BUFFER;
        // handlePes will free the payload buffer, so we need to ensure it is an allocated pointer...
        dummyBuffer->pBuf = bufferData;
        memcpy(dummyBuffer->pBuf, source_data, source_data_length);
        dummyBuffer->pNext = NULL;
        dummyBuffer->u32DataStart = 0;
        dummyBuffer->u32DataEnd = source_data_length;
        dummyBuffer->u32Size = source_data_length;

        mock_preProcess(PROCESS_FORWARDS, (unsigned char *)dummyBuffer->pBuf, (unsigned char *)dummyBuffer->pBuf, source_data_length);
        dummyBuffer->pBuf [source_data_length] = '\0';
        LOG_MESSAGE( "processed   = [" + porting::string((const char *)dummyBuffer->pBuf).c_str() + "]");

        expected_return_status = decrypt_params[GetParam()].expected_return_status;

        // calling drm->Decrypt will not block until the AsyncPreProcessor thread has serviced the callback request.
        // If we call to decode some data we should expect a handle PES callback to pop out once the preprocess has
        // finished.

        EXPECT_EQ(expected_return_status, drm->Decrypt(pvDecryptContext, dummyBuffer->pBuf, source_data_length, fIsAES, qwSampleID, qwOffset));

        if (expected_return_status == pkS_OK) {
            static_cast<AbrBridgeSmoothStream*>(bridge)->handleEncryptedPes(ABR_PTS_90_KHZ_UNDEFINED, 1, dummyBuffer, 0x3);

            // Wait for the callback to get called.
            {
                // lock the mutex
                porting::mutex::scoped_lock lock(m_pesCBMutex);

                // this while loop is necessary because
                // - spurious wake ups could occur on the condition
                while(!m_pesReceived) {
                    static_cast<porting::condition&>(m_pesCBCondition).wait(lock);
                }

                m_pesReceived = false;
            } // going out of scope to release the mutex here
        }
        free(bufferData);
    }

    // cleanup
    {
        // Notify that the callback has been received.
        porting::mutex::scoped_lock lock(m_TestMutex);
        m_newDecryptData = true;
        m_PreProcessingActive = false;
        static_cast<porting::condition&>(m_TestCondition).notify_all();
    }
    // allow the AsyncPreProcessor to finish
    abr::porting::sleep(1);

    delete bridge;
    (void)CXDrm::_DestroyInstance(drm);
}

TEST_F(SSPKWrapperTest, testDecryptBufferChain) {
    IXDrm* drm;
    (void)CXDrm::_CreateInstance(&drm);

    // initialise thread synchronisation variables
    {
        porting::mutex::scoped_lock lock(m_TestMutex);
        m_newDecryptData = false;
        m_PreProcessingActive = true;
    }

    /* Prepare the separate worker thread to handle the next asynchronous
     * preprocessAsync request generated from this thread */
    ActivateAsyncPreProcessor();

    /* In each case the size of the test data payload must be CIPHERTEXT_SIZE (14) bytes long
     * The clear block test data includes the angle brackets and the null termination character.
     * The buffer chain test data is made up of text only and does not include the angle brackets */
    unsigned char unencryptedBlock[] = "<clear block>";
    uint8_t sourcebufferchain[129] = "<source text 01><source text 02><source text 03><source text 04>"
                                     "<source text 05><source text 06><source text 07><source text 08>";
    uint8_t expectedOutput[129];

    memcpy(expectedOutput, sourcebufferchain, sizeof(expectedOutput));

    LOG_MESSAGE( "test buffer = " + porting::string((const char *)sourcebufferchain).c_str() );
    mock_preProcess(PROCESS_FORWARDS, (unsigned char *)&sourcebufferchain[(16 * 0)+1], (unsigned char *)&sourcebufferchain[(16 * 0)+1], 14u);
    mock_preProcess(PROCESS_FORWARDS, (unsigned char *)&sourcebufferchain[(16 * 1)+1], (unsigned char *)&sourcebufferchain[(16 * 1)+1], 14u);
    mock_preProcess(PROCESS_FORWARDS, (unsigned char *)&sourcebufferchain[(16 * 2)+1], (unsigned char *)&sourcebufferchain[(16 * 2)+1], 14u);
    mock_preProcess(PROCESS_FORWARDS, (unsigned char *)&sourcebufferchain[(16 * 3)+1], (unsigned char *)&sourcebufferchain[(16 * 3)+1], 14u);
    mock_preProcess(PROCESS_FORWARDS, (unsigned char *)&sourcebufferchain[(16 * 4)+1], (unsigned char *)&sourcebufferchain[(16 * 4)+1], 14u);
    mock_preProcess(PROCESS_FORWARDS, (unsigned char *)&sourcebufferchain[(16 * 5)+1], (unsigned char *)&sourcebufferchain[(16 * 5)+1], 14u);
    mock_preProcess(PROCESS_FORWARDS, (unsigned char *)&sourcebufferchain[(16 * 6)+1], (unsigned char *)&sourcebufferchain[(16 * 6)+1], 14u);
    mock_preProcess(PROCESS_FORWARDS, (unsigned char *)&sourcebufferchain[(16 * 7)+1], (unsigned char *)&sourcebufferchain[(16 * 7)+1], 14u);
    LOG_MESSAGE( "processed   = " + porting::string((const char *)sourcebufferchain).c_str() );

    // A buffer list with a mix of clear and encrypted blocks.
    IPTV_HAL_BUFFER clearBlock2 = {unencryptedBlock, sizeof(unencryptedBlock), 0U, NULL, 0, sizeof(unencryptedBlock), (IPTV_HAL_BUFFER_FLAGS)0U};
    IPTV_HAL_BUFFER segment7 = {&sourcebufferchain[16*7], 16u, 0u, &clearBlock2,      1, 15, IPTV_HAL_BUFFER_FLAG_DECRYPT};
    IPTV_HAL_BUFFER segment6 = {&sourcebufferchain[16*6], 16u, 0u, &segment7, 1, 15, IPTV_HAL_BUFFER_FLAG_DECRYPT};
    IPTV_HAL_BUFFER segment5 = {&sourcebufferchain[16*5], 16u, 0u, &segment6, 1, 15, IPTV_HAL_BUFFER_FLAG_DECRYPT};
    IPTV_HAL_BUFFER segment4 = {&sourcebufferchain[16*4], 16u, 0u, &segment5, 1, 15, IPTV_HAL_BUFFER_FLAG_DECRYPT};
    IPTV_HAL_BUFFER clearBlock1 = {unencryptedBlock, sizeof(unencryptedBlock), 0U, &segment4, 0, sizeof(unencryptedBlock), (IPTV_HAL_BUFFER_FLAGS)0U};
    IPTV_HAL_BUFFER segment3 = {&sourcebufferchain[16*3], 16u, 0u, &clearBlock1, 1, 15, IPTV_HAL_BUFFER_FLAG_DECRYPT};
    IPTV_HAL_BUFFER segment2 = {&sourcebufferchain[16*2], 16u, 0u, &segment3, 1, 15, IPTV_HAL_BUFFER_FLAG_DECRYPT};
    IPTV_HAL_BUFFER segment1 = {&sourcebufferchain[16*1], 16u, 0u, &segment2, 1, 15, IPTV_HAL_BUFFER_FLAG_DECRYPT};
    IPTV_HAL_BUFFER segment0 = {&sourcebufferchain[16*0], 16u, 0u, &segment1, 1, 15, IPTV_HAL_BUFFER_FLAG_DECRYPT};
    IPTV_HAL_BUFFER clearBlock0 = {unencryptedBlock, sizeof(unencryptedBlock), 0U, &segment0, 0, sizeof(unencryptedBlock), (IPTV_HAL_BUFFER_FLAGS)0U};

    PIPTV_HAL_BUFFER segmentList = &clearBlock0;

    PIPTV_HAL_BUFFER copiedList;

    // set up the decrypt configuration settings:;
    config._decrypt._blockSizeMax = 32ul;
    config._decrypt._blockSizeMin = 16ul;
    config._decrypt._blockSizeStep = 16ul;
    config._decrypt._blockAddressAlignment = 1;
    config._decrypt._destBuff = NULL;
    config._decrypt._destBuffLength = 0;
    config._decrypt._inPlace = 1;
    config._decrypt._drm_license_id = drm_license_id;
    config._decrypt._drm_license_id_len = sizeof drm_license_id;
    config._decrypt._drm_decrypt_buffer = NULL;
    config._decrypt._drm_decrypt_buffer_len = 128;

    config._decrypt._blockSizeStep = 2ul;

    call._smoothStreaming._handlePes = testHandlePes;

    create_bridge(ABR_SESSION_TYPE_PLAYBACK);

    EXPECT_EQ(pkS_OK, drm->Init(&pfnCallback, m_pfnXDrmPolicyCallbackContext));

    decrypt_context_t *pvDecryptContext;
    size_t cbKeyID = 16;
    const uint8_t pbKeyID[16] = {0x0, 0x1, 0x2, 0x3, 0x4, 0x5, 0x6, 0x7, 0x8, 0x9, 0xA, 0xB, 0xC, 0xD, 0xE, 0xF};
    EXPECT_EQ(pkS_OK, drm->AcquireDecryptContext(cbKeyID, pbKeyID, (void **)&pvDecryptContext));

    bool fIsAES = true;
    uint64_t qwSampleID = 0x13110D0B07050302ll;
    uint64_t qwOffset = 13 * AES_BLOCK_SIZE;

    IXDRM_HRESULT expected_return_status = pkS_OK;

    // calling drm->DecryptBufferChain will not block until the AsyncPreProcessor thread has serviced the callback request.
    // If we call to decode some data we should expect a handle PES callback to pop out once the preprocess has
    // finished.
    uint32_t cumulativeOffset = 1;

    // copyBufferList will add padding to align to block boundaries among other things
    static_cast<AbrBridgeSmoothStream*>(bridge)->copyBufferList(true, segmentList, &copiedList);

    EXPECT_EQ(expected_return_status, drm->DecryptBufferChain(pvDecryptContext, copiedList, copiedList, fIsAES, qwSampleID, qwOffset));

    if (expected_return_status == pkS_OK) {

        PIPTV_HAL_BUFFER toHandle = copiedList;
        unsigned long pesCount = 0;


        PIPTV_HAL_BUFFER nextBuffer;
        while (toHandle) {
            nextBuffer = toHandle->pNext;
            memset(&expectedSource, 0, sizeof(expectedSource));

            if ((pesCount % 5) == 0) {
                memcpy(&expectedSource, unencryptedBlock, sizeof(unencryptedBlock));

                static_cast<AbrBridgeSmoothStream*>(bridge)->handleEncryptedPes(ABR_PTS_90_KHZ_UNDEFINED, 1, toHandle, 0x1);
            }
            else {
                memcpy(&expectedSource, expectedOutput + cumulativeOffset, toHandle->u32DataEnd - toHandle->u32DataStart);

                static_cast<AbrBridgeSmoothStream*>(bridge)->handleEncryptedPes(ABR_PTS_90_KHZ_UNDEFINED, 1, toHandle, 0x3);

            }

            // Wait for the callback to get called.
            {
                // lock the mutex
                porting::mutex::scoped_lock lock(m_pesCBMutex);

                // this while loop is necessary because
                // - spurious wake ups could occur on the condition
                while(!m_pesReceived) {
                    static_cast<porting::condition&>(m_pesCBCondition).wait(lock);
                }

                m_pesReceived = false;
            } // going out of scope to release the mutex here

            if (pesCount % 5) {
                cumulativeOffset += AES_BLOCK_SIZE;
            }

            toHandle = nextBuffer;
            pesCount++;
        }
    }

    delete bridge;

    // cleanup

    // wake up the AsyncPreProcessor thread to deactivate it
    {
        porting::mutex::scoped_lock lock(m_TestMutex);
        m_newDecryptData = true;
        m_PreProcessingActive = false;
        static_cast<porting::condition&>(m_TestCondition).notify_all();
    }

    // allow the AsyncPreProcessor to finish
    abr::porting::sleep(1);

    (void)CXDrm::_DestroyInstance(drm);
}

INSTANTIATE_TEST_CASE_P(DecryptTests,
                        SSPKWrapperTest,
                        ::testing::Values("dTest0",  "dTest1",  "dTest2",  "dTest3",
                                          "dTest4",  "dTest5",  "dTest6",  "dTest7",
                                          "dTest8",  "dTest9",  "dTest10", "dTest11",
                                          "dTest12", "dTest13", "dTest14", "dTest15",
                                          "dTest16", "dTest17"));


TEST_F(SSPKWrapperTest, testLicenceAcquireSequence) {

    IXDrm* drm;
    size_t cbHdr = 6;
    const uint8_t pbHdr[6] = {'h', 'e', 'a', 'd', 'e', 'r'};
    XDRM_CONTENT_PROPERTY eProperty = (XDRM_CONTENT_PROPERTY)42;
    uint8_t pbProperty[10] = {'f', 'a', 'i', 'l', 'u', 'r', 'e', '\0'};
    uint32_t pcbProperty = 10;
    size_t cbKeyID = 16;
    const uint8_t pbKeyID[16] = {0x0, 0x1, 0x2, 0x3, 0x4, 0x5, 0x6, 0x7, 0x8, 0x9, 0xA, 0xB, 0xC, 0xD, 0xE, 0xF};
    decrypt_context_t *pvDecryptContext;
    char** ppszUrl = NULL;
    const char* pszCustomData = NULL;
    char** ppszChallenge = NULL;
    bool fAllowCustomDataOverride = false;

    setup_config();
    create_bridge(ABR_SESSION_TYPE_PLAYBACK);

    (void)CXDrm::_CreateInstance( &drm );

    SetNextSource("http://exampleURI?clientId=5&environment=cold&media_type=newspaper&media_pointer=666");

    EXPECT_EQ(pkS_OK, drm->Init(&pfnCallback, m_pfnXDrmPolicyCallbackContext));

    EXPECT_EQ(pkS_OK, drm->SetEnhancedData( cbHdr, pbHdr, cbKeyID, pbKeyID ));
    EXPECT_STREQ("&environment=cold&media_type=newspaper&media_pointer=666", mock_get_custom_data());

    eProperty = XDRM_PROP_DECRYPTORSETUP;
    EXPECT_EQ(pkS_OK, drm->GetContentProperty(eProperty, pbProperty, &pcbProperty));
    EXPECT_STREQ("success", (const char *)pbProperty);


    EXPECT_EQ(pkS_OK, drm->AcquireDecryptContext(cbKeyID, pbKeyID, (void **)&pvDecryptContext));

    changeStatus(VGC_DRM_PLAYREADY_STATUS_FLAGS_ERROR, false);
    EXPECT_EQ(pkE_FAIL, drm->CanDecrypt(pvDecryptContext, true));

    EXPECT_EQ(pkS_OK, drm->GenerateChallenge(ppszUrl, pszCustomData, ppszChallenge, fAllowCustomDataOverride));

    changeStatus(VGC_DRM_PLAYREADY_STATUS_FLAGS_OK, true);

    EXPECT_EQ(pkS_OK, drm->CanDecrypt(pvDecryptContext, true));

    uint32_t returned_value;
    memcpy(&returned_value, pvDecryptContext->oKID.rgb, 4);
    EXPECT_EQ(42u, returned_value);

    resetStatus();
    EXPECT_EQ(pkS_OK, drm->ReleaseDecryptContext(cbKeyID, pbKeyID));

    (void)CXDrm::_DestroyInstance( drm );
    delete bridge;

}

TEST_F(SSPKWrapperTest, testQueryStrings) {
    create_bridge(ABR_SESSION_TYPE_PLAYBACK);

    SetNextSource("http://exampleURI?environment=cold&media_type=newspaper&media_pointer=666");
    EXPECT_STREQ("&environment=cold&media_type=newspaper&media_pointer=666", getPlayreadyCustomData());

    SetNextSource("http://exampleURI/media/things?clientId=5&random_query=42&environment=cold&jeff=bob&media_type=newspaper&random=stuff&media_pointer=666&world=doomed");
    EXPECT_STREQ("&environment=cold&media_type=newspaper&media_pointer=666", getPlayreadyCustomData());

    SetNextSource("http://exampleURI?media_type=newspaper&media_pointer=666");
    EXPECT_STREQ("&media_type=newspaper&media_pointer=666", getPlayreadyCustomData());

    SetNextSource("http://exampleURI?clientId=5&environment=cold&media_pointer=666");
    EXPECT_STREQ("&environment=cold&media_pointer=666", getPlayreadyCustomData());

    SetNextSource("http://exampleURI?clientId=5&environment=cold&media_type=newspaper");
    EXPECT_STREQ("&environment=cold&media_type=newspaper", getPlayreadyCustomData());

    SetNextSource("http://exampleURI");
    EXPECT_STREQ("", getPlayreadyCustomData());

    SetNextSource("http://exampleURI?clientId=5&random_query=42&doobry=flip");
    EXPECT_STREQ("", getPlayreadyCustomData());

    delete bridge;
}

TEST_F(SSPKWrapperTest, testHandleSubtitlePesFragmentCallback) {

    call._smoothStreaming._handlePes = testHandlePes;

    create_bridge(ABR_SESSION_TYPE_PLAYBACK);

    AutoRefPtr<IRefBuffer> buffer;
    CHUNK_INFO info;

    {
        IRefBuffer *tempBuf = NULL;
        ASSERT_TRUE(pkSUCCEEDED(CreateRefBuffer(50, &tempBuf)));
        buffer.AdoptRef(tempBuf);
    }
    AbrBridgeSmoothStream::HandleSubtitlePesFragmentCallback subtitleCallback(static_cast<AbrBridgeSmoothStream *>(bridge));

    // OnFragmentData with invalid buffer and failure result
    EXPECT_EQ(pkS_OK, subtitleCallback.OnFragmentData(pkE_ABORT, &info, NULL, true, 0));
    EXPECT_FALSE(m_pesReceived);

    // OnFragmentData with invalid buffer and success result
    EXPECT_EQ(pkS_OK, subtitleCallback.OnFragmentData(pkS_OK, &info, NULL, true, 0));
    EXPECT_FALSE(m_pesReceived);

    // set up pes object
    ABR_PES pes;
    pes._data = NULL;
    subtitleCallback.setPes(&pes);

    // set up strings in buffer to check result
    const unsigned char data[] = "test subtitle data";
    memcpy(buffer->Data(), data, sizeof(data));
    memset(&expectedSource, 0, sizeof(expectedSource));
    memcpy(&expectedSource, data, sizeof(data));

    // OnFragmentData with valid buffer and success result and pes
    EXPECT_EQ(pkS_OK, subtitleCallback.OnFragmentData(pkS_OK, &info, buffer, true, buffer->Length()));
    EXPECT_TRUE(m_pesReceived);

    delete bridge;
}

TEST_F (SSPKWrapperTest, testDecoderClockWrap) {

    void * pvClockContext;
    void * pvDecoderContext;
    IPTV_HAL_DECODER_ACQUIRE decoderAcquire = {IPTV_HAL_DECODER_CODECTYPE_VIDEO_H264, IPTV_HAL_DECODER_RESOLUTION_HD, IPTV_HAL_DECODER_AUDIOTYPE_NORMAL};
    IPTV_HAL_DECODER_INIT decoderInit;
    IPTV_HAL_DECODER_TIME returnedTime;
    unsigned char dummyBuffer[16];

    // Set up a calback to get the last PTS
    call._getLastDisplayPts = testWrappingPts;
    create_bridge(ABR_SESSION_TYPE_PLAYBACK);

    // Create and initialise a clock context in the HAL layer.
    EXPECT_EQ(IPTV_HAL_ERROR_SUCCESS, IPTV_HAL_Decoder_Clock_Acquire(true, &pvClockContext));
    EXPECT_EQ(IPTV_HAL_ERROR_SUCCESS, IPTV_HAL_Decoder_Clock_Init(pvClockContext));

    // Set the time to zero, start the clock and get the current time.
    m_currentPts = 0ULL;
    EXPECT_EQ(IPTV_HAL_ERROR_SUCCESS, IPTV_HAL_Decoder_Clock_SetTime(pvClockContext, m_currentPts));
    EXPECT_EQ(IPTV_HAL_ERROR_SUCCESS, IPTV_HAL_Decoder_Clock_Start(pvClockContext));

    // Need to supply a frame with a PTS to the decoder side of the HAL so that the clock side of the
    // HAL will recognise the PTS we give it back as being valid.
    IPTV_HAL_BUFFER dummyHALBuffer = {&dummyBuffer[0], 16u, 0u, NULL, 1, 15, IPTV_HAL_BUFFER_FLAG_ENDFRAME};

    // Create decoder and tie it to the clock.
    EXPECT_EQ(IPTV_HAL_ERROR_SUCCESS, IPTV_HAL_Decoder_Acquire(&decoderAcquire, &pvDecoderContext));
    decoderInit.pClockContext = pvClockContext;
    EXPECT_EQ(IPTV_HAL_ERROR_SUCCESS, IPTV_HAL_Decoder_Init(pvDecoderContext, &decoderInit));
    // Tell the bridge that it is delivering - we're a friend class so this should be fine.
    ((AbrBridgeSmoothStream*)bridge)->m_deliveryMode = ABR_DELIVERY_MODE_DELIVERING;
    ((AbrBridgeSmoothStream*)bridge)->m_pendingDeliveryMode = ABR_DELIVERY_MODE_DELIVERING;
    ((AbrBridgeSmoothStream*)bridge)->m_streamsSelected = true;
    EXPECT_EQ(IPTV_HAL_ERROR_SUCCESS, IPTV_HAL_Decoder_PrepareForDecode(pvDecoderContext, &dummyHALBuffer, true, 4*PTS_90KHZ_WRAP));
    EXPECT_EQ(IPTV_HAL_ERROR_SUCCESS, IPTV_HAL_Decoder_Decode(pvDecoderContext));
    
    for (int i = 0; i < 4; i++) {
        deliverer::DelivererContextLoop ctx;
        SCOPED_TRACE(testing::Message() << "loop " << i);

        EXPECT_EQ(IPTV_HAL_ERROR_SUCCESS, IPTV_HAL_Decoder_Clock_GetTime(pvClockContext, &returnedTime));
        EXPECT_EQ(i * PTS_90KHZ_WRAP, returnedTime);
        m_currentPts = returnedTime;

    }

    EXPECT_EQ(IPTV_HAL_ERROR_SUCCESS, IPTV_HAL_Decoder_Clock_Stop(pvClockContext));    
    EXPECT_EQ(IPTV_HAL_ERROR_SUCCESS, IPTV_HAL_Decoder_Clock_Release(pvClockContext));
    delete bridge;
}

} // namespace abr

void testHandlePes(ABR_SESSION, const ABR_PES *const pes) {
    std::string recvStr((char *)pes->_data->_data,(size_t)pes->_data->_dataLength);
    EXPECT_STREQ((const char *)(&abr::expectedSource), recvStr.c_str());

    // Notify that the callback has been received.
    abr::porting::mutex::scoped_lock lock(abr::SSPKWrapperTest::m_pesCBMutex);
    abr::SSPKWrapperTest::m_pesReceived = true;
    static_cast<abr::porting::condition&>(abr::SSPKWrapperTest::m_pesCBCondition).notify_all();


}

ABR_PTS_90_KHZ testWrappingPts(ABR_SESSION) {
    LOG_MESSAGE(__FUNCTION__ 
        + " Time : " + abr::porting::lexical_cast<abr::porting::string>(abr::SSPKWrapperTest::m_currentPts + PTS_90KHZ_WRAP)
        + " : Return : " + abr::porting::lexical_cast<abr::porting::string>(LOWER_33_BITS(abr::SSPKWrapperTest::m_currentPts + PTS_90KHZ_WRAP))
        );
    return LOWER_33_BITS(abr::SSPKWrapperTest::m_currentPts + PTS_90KHZ_WRAP);
}

