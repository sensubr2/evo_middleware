/*
* Copyright (c) Synamedia Limited 2025
*
* P R O P R I E T A R Y & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* Synamedia Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with Synamedia Limited.
* Use of this material without an express license from Synamedia Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*/

/**
* ============================
* shim_audioTest.cpp
* ============================
*
* @Author - Rohan Alli
* @Created date - 01-05-2025
*
* @brief This file contains the Test case implementation for HDI_CDI_SHIM_2_0/code/common/src/shim_audio.c file.
* it has UNIT test cases for HDIReleaseAudioResources,HDIReaquireAudioResources,AOInit,SHIMAttachAudioDevices
*  and HDISetAudioMute functions.
*/

#include "shim_audioMock.h"

#ifdef __cplusplus
extern "C" {
#endif
extern SHIM_AUDIO_DECODER gAudioDecoder[];
#ifdef __cplusplus
}
#endif

namespace {
class HDI_CDI_SHIM_2_0_Shim_AudioMocks : public ::testing::NiceMock<HDI_CDI_SHIM_2_0_Shim_AudioMock>
{
public:
    HDI_CDI_SHIM_2_0_Shim_AudioMocks() {}
    ~HDI_CDI_SHIM_2_0_Shim_AudioMocks() {}
};

class HDI_CDI_SHIM_2_0_Shim_AudioTest : public EvoBaseFixture<HDI_CDI_SHIM_2_0_Shim_AudioMocks>
{
    public:
        HDI_CDI_SHIM_2_0_Shim_AudioTest()
        {
            decoderNumber = SHIM_CONFIG_DEDICATED_DECODER_EXTERNAL;
            sprintf(device,"%s%d",AUDIO_DECODER_DEVICE_X,decoderNumber);
            decoderNumberMW = SHIM_CONFIG_DEDICATED_DECODER_MW;
        }
        ~HDI_CDI_SHIM_2_0_Shim_AudioTest() {}
        void SetUp(){}
        void TearDown()
        {
            gAudioOutSem = NULL;
        }

        char device[NDS_MAX_DEV_LENGTH];
        int decoderNumber;
        int decoderNumberMW;
        BOOLEAN mute = TRUE;
        SHIM_MUTE_STATUS expected_mute_status = AUDIO_MUTE;
#ifdef PCM_PLAYER
        int expected_pcmNumber=0;
#endif
};
}

/***************************************************************************************************
 * Unit Test functions for HDIReleaseAudioResources,HDIReaquireAudioResources,AOInit,
 * SHIMAttachAudioDevices and HDISetAudioMute functions.
 *
 * HDIReleaseAudioResources:
 *       Releases the Audio decoder, Audio Mixer, PCM player and SPDIF devices
 *  HDIReaquireAudioResources:
 *       Re-acquires the Audio decoder, Audio Mixer, PCM player and SPDIF devices
 *  AOInit:
 *      This API will open and initialises the Audio Output Devices.
 * SHIMAttachAudioDevices:
 *     This API will configure the audio path (from decoders to the output devices).
 * HDISetAudioMute:
 *     This function allows to control mute status of the audio output for all audio decoders
 **************************************************************************************************/

/**
* @Test Case Number: 1
* @brief: Test HDIReleaseAudioResources with AVS support and dedicated decoder for MW
* @details: Verify that HDIReleaseAudioResources correctly detaches and reattaches audio mixer
*           when AVS support and dedicated decoder for MW are enabled.
* @param[in]    :  None
* @return       :  OK
**/
#ifdef ENABLE_AVS_SUPPORT
#ifdef SHIM_CONFIG_DEDICATED_DECODER_MW
#ifdef AUDIO_MIXER_SUPPORTED
TEST_F(HDI_CDI_SHIM_2_0_Shim_AudioTest, HDIReleaseAudioResourcesTestPositive)
{
    XCONNECTION xconnection = 1;

    // Setup expectations
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMDeattachAudioMixer(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](int mixerId, const char* devName) {
            EXPECT_EQ(mixerId, PRIMARY_AUDIO_MIXER_ID);
            EXPECT_STREQ(devName,gAudioDecoder[SHIM_CONFIG_DEDICATED_DECODER_MW].devName);
            return OK;
        }));

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMAttachAudioMixer(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](int mixerId, const char* devName) {
            EXPECT_EQ(mixerId, PRIMARY_AUDIO_MIXER_ID);
            EXPECT_STREQ(devName, device);
            return OK;
        }));

    // The function under test is invoked
    EXPECT_EQ(OK,HDIReleaseAudioResources(xconnection));
}

/**
* @Test Case Number: 2
* @brief: Test HDIReleaseAudioResources with AVS support and dedicated decoder for MW, SHIMDeattachAudioMixer fails
* @details: Verify that HDIReleaseAudioResources handles SHIMDeattachAudioMixer failure correctly
*           when AVS support and dedicated decoder for MW are enabled.
* @param[in]    :  None
* @return       :  NOT_OK
**/
TEST_F(HDI_CDI_SHIM_2_0_Shim_AudioTest, HDIReleaseAudioResourcesDeattachAudioMixerFailsTestNegative)
{
    XCONNECTION xconnection = 1;

    // Setup expectations
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMDeattachAudioMixer(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](int mixerId, const char* devName) {
            EXPECT_EQ(mixerId, PRIMARY_AUDIO_MIXER_ID);
            EXPECT_STREQ(devName,gAudioDecoder[SHIM_CONFIG_DEDICATED_DECODER_MW].devName);
            return NOT_OK;
        }));

    // SHIMAttachAudioMixer should not be called if SHIMDeattachAudioMixer fails
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMAttachAudioMixer(testing::_, testing::_))
        .Times(0);

    // The function under test is invoked
    EXPECT_EQ(NOT_OK,HDIReleaseAudioResources(xconnection));
}

/**
* @Test Case Number: 3
* @brief: Test HDIReleaseAudioResources with AVS support and dedicated decoder for MW, SHIMAttachAudioMixer fails
* @details: Verify that HDIReleaseAudioResources handles SHIMAttachAudioMixer failure correctly
*           when AVS support and dedicated decoder for MW are enabled.
* @param[in]    :  None
* @return       :  NOT_OK
**/
TEST_F(HDI_CDI_SHIM_2_0_Shim_AudioTest, HDIReleaseAudioResourcesAttachAudioMixerFailsTestNegative)
{
    XCONNECTION xconnection = 1;

    // Setup expectations
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMDeattachAudioMixer(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](int mixerId, const char* devName) {
            EXPECT_EQ(mixerId, PRIMARY_AUDIO_MIXER_ID);
            EXPECT_STREQ(devName,gAudioDecoder[SHIM_CONFIG_DEDICATED_DECODER_MW].devName);
            return OK;
        }));

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMAttachAudioMixer(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](int mixerId, const char* devName) {
            EXPECT_EQ(mixerId, PRIMARY_AUDIO_MIXER_ID);
            EXPECT_STREQ(devName, device);
            return NOT_OK;
        }));

    // The function under test is invoked
    EXPECT_EQ(NOT_OK,HDIReleaseAudioResources(xconnection));
}

/**
 * @Test Case Number: 4
 * @brief: Test HDIReaquireAudioResources with AVS support and dedicated decoder for MW
 * @details: Verify that HDIReaquireAudioResources correctly detaches and reattaches audio mixer
 *           when AVS support and dedicated decoder for MW are enabled.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_AudioTest, HDIReaquireAudioResourcesTestPositive)
{
    char deviceMW[NDS_MAX_DEV_LENGTH] = "audio_device";

    // Setup expectations
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMDeattachAudioMixer(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](int mixerId, const char* devName) {
            EXPECT_EQ(mixerId, PRIMARY_AUDIO_MIXER_ID);
            EXPECT_STREQ(devName, device);
            return OK;
        }));

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMGetAudioDecoderName(testing::_,testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            (Invoke([&](int decodernumber,char* buffer) {
                EXPECT_EQ(decodernumber, decoderNumberMW);
                strcpy(buffer,deviceMW);
            })),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMAttachAudioMixer(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](int mixerId, const char* devName) {
            EXPECT_EQ(mixerId, PRIMARY_AUDIO_MIXER_ID);
            EXPECT_STREQ(devName, deviceMW);
            return OK;
        }));

    // The function under test is invoked
    EXPECT_EQ(OK,HDIReaquireAudioResources());
}

/**
* @Test Case Number: 5
* @brief: Test HDIReaquireAudioResources with AVS support and dedicated decoder for MW, SHIMDeattachAudioMixer fails
* @details: Verify that HDIReaquireAudioResources handles SHIMDeattachAudioMixer failure correctly
*           when AVS support and dedicated decoder for MW are enabled.
* @param[in]    :  None
* @return       :  NOT_OK
**/
TEST_F(HDI_CDI_SHIM_2_0_Shim_AudioTest, HDIReaquireAudioResourcesDeattachAudioMixerFailTestNegative)
{
    // Setup expectations
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMDeattachAudioMixer(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](int mixerId, const char* devName) {
            EXPECT_EQ(mixerId, PRIMARY_AUDIO_MIXER_ID);
            EXPECT_STREQ(devName, device);
            return NOT_OK;
        }));

    // SHIMAttachAudioMixer should not be called if SHIMDeattachAudioMixer fails
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMAttachAudioMixer(testing::_, testing::_))
        .Times(0);

    // The function under test is invoked
    EXPECT_EQ(NOT_OK,HDIReaquireAudioResources());
}

/**
* @Test Case Number: 6
* @brief: Test HDIReaquireAudioResources with AVS support and dedicated decoder for MW, SHIMGetAudioDecoderName fails
* @details: Verify that HDIReaquireAudioResources handles SHIMGetAudioDecoderName failure correctly
*           when AVS support and dedicated decoder for MW are enabled.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(HDI_CDI_SHIM_2_0_Shim_AudioTest, HDIReaquireAudioResourcesGetAudioDecoderNameFailTestNegative)
{
    char deviceMW[NDS_MAX_DEV_LENGTH] = "audiodecoder0";

    // Setup expectations
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMDeattachAudioMixer(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](int mixerId, const char* devName) {
            EXPECT_EQ(mixerId, PRIMARY_AUDIO_MIXER_ID);
            EXPECT_STREQ(devName, device);
            return OK;
        }));

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMGetAudioDecoderName(testing::_,testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](int decodernumber, char* buffer) {
            EXPECT_EQ(decodernumber, decoderNumberMW);
            // We don't care about the buffer in this failure case, but we need to provide it to Invoke.
            return NOT_OK;
        }));

    // SHIMAttachAudioMixer should not be called if SHIMGetAudioDecoderName fails
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMAttachAudioMixer(testing::_, testing::_))
        .Times(0);

    // The function under test is invoked
    EXPECT_EQ(NOT_OK,HDIReaquireAudioResources());
}
/**
* @Test Case Number: 7
* @brief: Test HDIReaquireAudioResources with AVS support and dedicated decoder for MW, SHIMAttachAudioMixer fails
* @details: Verify that HDIReaquireAudioResources handles SHIMAttachAudioMixer failure correctly
*           when AVS support and dedicated decoder for MW are enabled.
* @param[in]    :  None
* @return       :  NOT_OK
**/
TEST_F(HDI_CDI_SHIM_2_0_Shim_AudioTest, HDIReaquireAudioResourcesAttachAudioMixerFailTestNegative)
{
    char deviceMW[NDS_MAX_DEV_LENGTH] = "audiodecoder0";

    // Setup expectations
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMDeattachAudioMixer(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](int mixerId, const char* devName) {
            EXPECT_EQ(mixerId, PRIMARY_AUDIO_MIXER_ID);
            EXPECT_STREQ(devName, device);
            return OK;
        }));

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMGetAudioDecoderName(testing::_,testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            (Invoke([&](int decodernumber,char* buffer) {
                EXPECT_EQ(decodernumber, decoderNumberMW);
                strcpy(buffer,deviceMW);
            })),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMAttachAudioMixer(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](int mixerId, const char* devName) {
            EXPECT_EQ(mixerId, PRIMARY_AUDIO_MIXER_ID);
            EXPECT_STREQ(devName, deviceMW);
            return NOT_OK;
        }));

    // The function under test is invoked
    EXPECT_EQ(NOT_OK,HDIReaquireAudioResources());
}
#endif /* AUDIO_MIXER_SUPPORTED */
#endif /* SHIM_CONFIG_DEDICATED_DECODER_MW */
#endif /* ENABLE_AVS_SUPPORT */

/**
 * @Test Case Number: 8
 * @brief: Test AOInit success scenario
 * @details: Verify that AOInit completes successfully when all initialization steps succeed.
 *           This test case now includes expectations for OSSemPend and OSSemPost.
 * @param[in]    :  None
 * @return       :  OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_AudioTest, AOInitSuccessTestPositive)
{
    // Setup expectations for successful initialization
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemCreate(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](USHORT count) {
            EXPECT_EQ(count, 1);
            return (OS_EVENT*)1; // Simulate successful semaphore creation
        }));

    // Expect OSSemPend before any protected operations
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPend(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](OS_EVENT* pevent, USHORT timeout, UBYTE* err) {
            EXPECT_EQ((OS_EVENT*)1, pevent);
            EXPECT_EQ(0, timeout);
            *err = OS_NO_ERR;
        }));
#ifdef STEREO_AUDIO_CINCH_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIM_STEREO_Cinch_Init())
        .Times(1)
        .WillOnce(testing::Return(OK));
#endif
#ifdef AUDIO_OUT_PUT_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMInitializeAudioOutput())
        .Times(1)
        .WillOnce(testing::Return(OK));
#endif

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        CORESetAudioLimits(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](BYTE minVolume, BYTE maxVolume, BOOLEAN bForce) {
            EXPECT_EQ(minVolume, EPG_MIN_VOLUME);
            EXPECT_EQ(maxVolume, EPG_MAX_VOLUME);
            EXPECT_EQ(bForce, FALSE);
            return OK;
        }));

#ifdef SPDIF_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMInitializeSPDIF())
        .Times(1)
        .WillOnce(testing::Return(OK));
#endif

#ifdef AUDIO_MIXER_SUPPORTED
    testing::InSequence seq; // Enforce order of calls
    for (int i = 0; i < SHIM_MAX_NUM_OF_AUDIO_MIXER; ++i) {
        EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
                    SHIMSetupAudioMixer(testing::_))
            .Times(1)
            .WillOnce(testing::Invoke([&, i](int count) {
                EXPECT_EQ(count, i); // Validate against loop counter
                return OK;
            }));
    }
#endif


#if defined(SHIM_AUDIOCAPTURE_SUPPORTED) || defined(SHIM_FFV_SUPPORTED)
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMInitAudioCapture())
        .Times(1)
        .WillOnce(testing::Return(OK));
#endif

    // Expect OSSemPost after all protected operations
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPost(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OS_NO_ERR));

    // Invoke the function under test
    EXPECT_EQ(OK, AOInit());
    EXPECT_NE(gAudioOutSem, nullptr);
}

/**
 * @Test Case Number: 9
 * @brief: Test AOInit semaphore creation failure
 * @details: Verify that AOInit handles failure during semaphore creation.
 *           This test case does not include semaphore protection expectations as the failure occurs before it.
 * @param[in]    :  None
 * @return       :  NOT_OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_AudioTest, AOInitSemaphoreCreateFailTestNegative)
{
    // Simulate semaphore creation failure
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemCreate(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](USHORT count) {
            EXPECT_EQ(count, 1);
            return (OS_EVENT*)NULL; // Simulate semaphore creation failure
        }));

    // Invoke the function under test
    EXPECT_EQ(NOT_OK, AOInit());
    EXPECT_EQ(gAudioOutSem, nullptr);
}

/**
 * @Test Case Number: 10
 * @brief: Test AOInit semaphore pend failure
 * @details: Verify that AOInit handles failure during semaphore pend.
 * @param[in]    :  None
 * @return       :  NOT_OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_AudioTest, AOInit_SemaphorePendFailTestNegative)
{
    // Setup expectations
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemCreate(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](USHORT count) {
            EXPECT_EQ(count, 1);
            return (OS_EVENT*)1;
        }));

    // Simulate semaphore pend failure
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPend(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](OS_EVENT* pevent, USHORT timeout, UBYTE* err) {
            EXPECT_EQ((OS_EVENT*)1, pevent);
            EXPECT_EQ(0, timeout);
            *err = 1; // Simulate an error
        }));

    // Invoke the function under test
    EXPECT_EQ(NOT_OK, AOInit());
    EXPECT_NE(gAudioOutSem, nullptr);
}


/**
 * @Test Case Number: 11
 * @brief: Test AOInit CORESetAudioLimits failure
 * @details: Verify that AOInit handles failure in setting audio limits.
 * @param[in]    :  None
 * @return       :  OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_AudioTest, AOInit_CORESetAudioLimitsFailTestPositive)
{
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemCreate(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](USHORT count) {
            EXPECT_EQ(count, 1);
            return (OS_EVENT*)1;
        }));

    // Expect OSSemPend before any protected operations
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPend(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](OS_EVENT* pevent, USHORT timeout, UBYTE* err) {
            EXPECT_EQ((OS_EVENT*)1, pevent);
            EXPECT_EQ(0, timeout);
            *err = OS_NO_ERR;
        }));
#ifdef STEREO_AUDIO_CINCH_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIM_STEREO_Cinch_Init())
        .Times(1)
        .WillOnce(testing::Return(OK));
#endif
#ifdef AUDIO_OUT_PUT_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMInitializeAudioOutput())
        .Times(1)
        .WillOnce(testing::Return(OK));
#endif

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        CORESetAudioLimits(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](BYTE minVolume, BYTE maxVolume, BOOLEAN bForce) {
            EXPECT_EQ(minVolume, EPG_MIN_VOLUME);
            EXPECT_EQ(maxVolume, EPG_MAX_VOLUME);
            EXPECT_EQ(bForce, FALSE);
            return NOT_OK; // Return Failure
        }));

#ifdef SPDIF_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMInitializeSPDIF())
        .Times(1)
        .WillOnce(testing::Return(OK));
#endif

#ifdef AUDIO_MIXER_SUPPORTED
    testing::InSequence seq; // Enforce order of calls
    for (int i = 0; i < SHIM_MAX_NUM_OF_AUDIO_MIXER; ++i) {
        EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
                    SHIMSetupAudioMixer(testing::_))
            .Times(1)
            .WillOnce(testing::Invoke([&, i](int count) {
                EXPECT_EQ(count, i); // Validate against loop counter
                return OK;
            }));
    }
#endif

#if defined(SHIM_AUDIOCAPTURE_SUPPORTED) || defined(SHIM_FFV_SUPPORTED)
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMInitAudioCapture())
        .Times(1)
        .WillOnce(testing::Return(OK));
#endif

    // Expect OSSemPost after all protected operations, even on failure
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(), OSSemPost(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OS_NO_ERR));

    EXPECT_EQ(OK, AOInit());
    EXPECT_NE(gAudioOutSem, nullptr);
}

#ifdef STEREO_AUDIO_CINCH_SUPPORTED
/**
 * @Test Case Number: 12
 * @brief: Test AOInit SHIM_STEREO_Cinch_Init failure
 * @details: Verify that AOInit handles failure during SHIM_STEREO_Cinch_Init.
 * @param[in]    :  None
 * @return       :  NOT_OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_AudioTest, AOInit_SHIM_STEREO_Cinch_InitFailTestNegative)
{
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(), OSSemCreate(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](USHORT count) {
            EXPECT_EQ(count, 1);
            return (OS_EVENT*)1;
        }));

    // Expect OSSemPend before any protected operations
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPend(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](OS_EVENT* pevent, USHORT timeout, UBYTE* err) {
            EXPECT_EQ((OS_EVENT*)1, pevent);
            EXPECT_EQ(0, timeout);
            *err = OS_NO_ERR;
        }));

    // Simulate failure for SHIMInitializeStereoCinch
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIM_STEREO_Cinch_Init())
        .Times(1)
        .WillOnce(testing::Return(NOT_OK));
#ifdef AUDIO_OUT_PUT_SUPPORTED
    // The following functions should not be called if SHIM_STEREO_Cinch_Init fails
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMInitializeAudioOutput())
        .Times(0);
#endif
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        CORESetAudioLimits(testing::_, testing::_, testing::_))
        .Times(0);
#ifdef SPDIF_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMInitializeSPDIF())
        .Times(0);
#endif

#ifdef AUDIO_MIXER_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMSetupAudioMixer(testing::_))
        .Times(0);
#endif

#if defined(SHIM_AUDIOCAPTURE_SUPPORTED) || defined(SHIM_FFV_SUPPORTED)
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMInitAudioCapture())
        .Times(0);
#endif

    // Expect OSSemPost after all protected operations, even on failure
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPost(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OS_NO_ERR));

    EXPECT_EQ(NOT_OK, AOInit());
    EXPECT_NE(gAudioOutSem, nullptr);
}
#endif

#ifdef AUDIO_OUT_PUT_SUPPORTED
/**
 * @Test Case Number: 13
 * @brief: Test AOInit SHMInitializeAudioOutput failure
 * @details: Verify that AOInit handles failure during SHMInitializeAudioOutput.
 * @param[in]    :  None
 * @return       :  NOT_OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_AudioTest, AOInit_SHMInitializeAudioOutputFailTestNegative)
{
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemCreate(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](USHORT count) {
            EXPECT_EQ(count, 1);
            return (OS_EVENT*)1;
        }));

    // Expect OSSemPend before any protected operations
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPend(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](OS_EVENT* pevent, USHORT timeout, UBYTE* err) {
            EXPECT_EQ((OS_EVENT*)1, pevent);
            EXPECT_EQ(0, timeout);
            *err = OS_NO_ERR;
        }));
#ifdef STEREO_AUDIO_CINCH_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIM_STEREO_Cinch_Init())
        .Times(1)
        .WillOnce(testing::Return(OK));
#endif

    // Simulate failure for SHMInitializeAudioOutput
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMInitializeAudioOutput())
        .Times(1)
        .WillOnce(testing::Return(NOT_OK));

    // The following functions should not be called if SHMInitializeAudioOutput fails
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        CORESetAudioLimits(testing::_, testing::_, testing::_))
        .Times(0);
#ifdef SPDIF_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMInitializeSPDIF())
        .Times(0);
#endif

#ifdef AUDIO_MIXER_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMSetupAudioMixer(testing::_))
        .Times(0);
#endif

#if defined(SHIM_AUDIOCAPTURE_SUPPORTED) || defined(SHIM_FFV_SUPPORTED)
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMInitAudioCapture())
        .Times(0);
#endif

    // Expect OSSemPost after all protected operations, even on failure
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPost(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OS_NO_ERR));

    EXPECT_EQ(NOT_OK, AOInit());
    EXPECT_NE(gAudioOutSem, nullptr);
}
#endif

#ifdef SPDIF_SUPPORTED
/**
 * @Test Case Number: 14
 * @brief: Test AOInit SPDIF initialization failure
 * @details: Verify that AOInit handles failure during SPDIF initialization.
 * @param[in]    :  None
 * @return       :  NOT_OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_AudioTest, AOInit_SPDIFInitFailTestNegative)
{
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemCreate(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](USHORT count) {
            EXPECT_EQ(count, 1);
            return (OS_EVENT*)1;
        }));

    // Expect OSSemPend before any protected operations
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPend(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](OS_EVENT* pevent, USHORT timeout, UBYTE* err) {
            EXPECT_EQ((OS_EVENT*)1, pevent);
            EXPECT_EQ(0, timeout);
            *err = OS_NO_ERR;
        }));

#ifdef STEREO_AUDIO_CINCH_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIM_STEREO_Cinch_Init())
        .Times(1)
        .WillOnce(testing::Return(OK));
#endif

#ifdef AUDIO_OUT_PUT_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMInitializeAudioOutput())
        .Times(1)
        .WillOnce(testing::Return(OK));
#endif

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        CORESetAudioLimits(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](BYTE minVolume, BYTE maxVolume, BOOLEAN bForce) {
            EXPECT_EQ(minVolume, EPG_MIN_VOLUME);
            EXPECT_EQ(maxVolume, EPG_MAX_VOLUME);
            EXPECT_EQ(bForce, FALSE);
            return OK;
        }));

    // Return failure for SHIMInitializeSPDIF()
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMInitializeSPDIF())
        .Times(1)
        .WillOnce(testing::Return(NOT_OK));

#ifdef AUDIO_MIXER_SUPPORTED
    // Not expected to call SHIMSetupAudioMixer()
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMSetupAudioMixer(testing::_))
        .Times(0);
#endif
    // Expect OSSemPost after all protected operations, even on failure
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPost(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OS_NO_ERR));

    EXPECT_EQ(NOT_OK, AOInit());
    EXPECT_NE(gAudioOutSem, nullptr);
}
#endif

#ifdef AUDIO_MIXER_SUPPORTED
/**
 * @Test Case Number: 15
 * @brief: Test AOInit audio mixer setup failure
 * @details: Verify that AOInit handles failure during audio mixer setup.
 * @param[in]    :  None
 * @return       :  OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_AudioTest, AOInitAudioMixerSetupFailTestPositive)
{
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemCreate(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](USHORT count) {
            EXPECT_EQ(count, 1);
            return (OS_EVENT*)1;
        }));

    // Expect OSSemPend before any protected operations
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPend(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](OS_EVENT* pevent, USHORT timeout, UBYTE* err) {
            EXPECT_EQ((OS_EVENT*)1, pevent);
            EXPECT_EQ(0, timeout);
            *err = OS_NO_ERR;
        }));

#ifdef STEREO_AUDIO_CINCH_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIM_STEREO_Cinch_Init())
        .Times(1)
        .WillOnce(testing::Return(OK));
#endif

#ifdef AUDIO_OUT_PUT_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMInitializeAudioOutput())
        .Times(1)
        .WillOnce(testing::Return(OK));
#endif

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        CORESetAudioLimits(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](BYTE minVolume, BYTE maxVolume, BOOLEAN bForce) {
            EXPECT_EQ(minVolume, EPG_MIN_VOLUME);
            EXPECT_EQ(maxVolume, EPG_MAX_VOLUME);
            EXPECT_EQ(bForce, FALSE);
            return OK;
        }));

#ifdef SPDIF_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMInitializeSPDIF())
        .Times(1)
        .WillOnce(testing::Return(OK));
#endif

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMSetupAudioMixer(testing::_))
        .Times(SHIM_MAX_NUM_OF_AUDIO_MIXER)
        .WillRepeatedly(testing::Return(NOT_OK)); // Return failure

#if defined(SHIM_AUDIOCAPTURE_SUPPORTED) || defined(SHIM_FFV_SUPPORTED)
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMInitAudioCapture())
        .Times(1)
        .WillOnce(testing::Return(OK));
#endif
    // Expect OSSemPost after all protected operations, even on failure
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPost(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OS_NO_ERR));

    EXPECT_EQ(OK, AOInit());
    EXPECT_NE(gAudioOutSem, nullptr);
}
#endif

#if defined(SHIM_AUDIOCAPTURE_SUPPORTED) || defined(SHIM_FFV_SUPPORTED)
/**
 * @Test Case Number: 16
 * @brief: Test AOInit audio capture initialization failure
 * @details: Verify that AOInit handles failure during audio capture initialization.
 * @param[in]    :  None
 * @return       :  NOT_OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_AudioTest, AOInitAudioCaptureInitFailTestNegative)
{
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemCreate(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](USHORT count) {
            EXPECT_EQ(count, 1);
            return (OS_EVENT*)1;
        }));

    // Expect OSSemPend before any protected operations
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPend(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](OS_EVENT* pevent, USHORT timeout, UBYTE* err) {
            EXPECT_EQ((OS_EVENT*)1, pevent);
            EXPECT_EQ(0, timeout);
            *err = OS_NO_ERR;
        }));

#ifdef STEREO_AUDIO_CINCH_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIM_STEREO_Cinch_Init())
        .Times(1)
        .WillOnce(testing::Return(OK));
#endif

#ifdef AUDIO_OUT_PUT_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMInitializeAudioOutput())
        .Times(1)
        .WillOnce(testing::Return(OK));
#endif

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        CORESetAudioLimits(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](BYTE minVolume, BYTE maxVolume, BOOLEAN bForce) {
            EXPECT_EQ(minVolume, EPG_MIN_VOLUME);
            EXPECT_EQ(maxVolume, EPG_MAX_VOLUME);
            EXPECT_EQ(bForce, FALSE);
            return OK;
        }));

#ifdef SPDIF_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMInitializeSPDIF())
        .Times(1)
        .WillOnce(testing::Return(OK));
#endif

#ifdef AUDIO_MIXER_SUPPORTED
    testing::InSequence seq; // Enforce order of calls
    for (int i = 0; i < SHIM_MAX_NUM_OF_AUDIO_MIXER; ++i) {
        EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
            SHIMSetupAudioMixer(testing::_))
            .Times(1)
            .WillOnce(testing::Invoke([&, i](int count) {
                EXPECT_EQ(count, i); // Validate against loop counter
                return OK;
            }));
    }
#endif

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMInitAudioCapture())
        .Times(1)
        .WillOnce(testing::Return(NOT_OK));// Return failure

    // Expect OSSemPost after all protected operations, even on failure
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPost(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OS_NO_ERR));

    EXPECT_EQ(NOT_OK, AOInit());
    EXPECT_NE(gAudioOutSem, nullptr);
}
#endif

/**
 * @Test Case Number: 17
 * @brief: Test AOInit when already initialized
 * @details: Verify that calling AOInit multiple times has no adverse effects.
 *           If gAudioOutSem is already initialized, the function should return OK without re-initializing.
 * @param[in]    :  None
 * @return       :  OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_AudioTest, AOInitAlreadyInitializedTestPositive)
{
    // Simulate that gAudioOutSem is already initialized
    gAudioOutSem = (OS_EVENT*)1;

    // No initialization functions should be called
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemCreate(testing::_))
        .Times(0);
#ifdef STEREO_AUDIO_CINCH_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIM_STEREO_Cinch_Init())
        .Times(0);
#endif
#ifdef AUDIO_OUT_PUT_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMInitializeAudioOutput())
        .Times(0);
#endif
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        CORESetAudioLimits(testing::_, testing::_, testing::_))
        .Times(0);
#ifdef SPDIF_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMInitializeSPDIF())
        .Times(0);
#endif
#ifdef AUDIO_MIXER_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMSetupAudioMixer(testing::_))
        .Times(0);
#endif
#if defined(SHIM_AUDIOCAPTURE_SUPPORTED) || defined(SHIM_FFV_SUPPORTED)
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMInitAudioCapture())
        .Times(0);
#endif

    // Invoke the function under test
    EXPECT_EQ(OK, AOInit());
    EXPECT_NE(gAudioOutSem, nullptr);
}

/**
 * @Test Case Number: 18
 * @brief: Test SHIMAttachAudioDevices success scenario
 * @details: Verify that SHIMAttachAudioDevices correctly attaches audio devices
 *           when all dependent functions succeed.
 * @param[in]:    : uint8_t decoderNumberMW
 * @return       :  OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_AudioTest, SHIMAttachAudioDevicesTestPositive)
{
    testing::InSequence seq; // Enforce order of calls

    // Setup expectations
    // Expect OSSemPend before any protected operations
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPend(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](OS_EVENT* pevent, USHORT timeout, UBYTE* err) {
            EXPECT_EQ(gAudioOutSem, pevent);
            EXPECT_EQ(0, timeout);
            *err = OS_NO_ERR;
        }));

#ifdef AUDIO_MIXER_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMGetAudioDecoderName(testing::_,testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            (Invoke([&](int decodernumber,char* buffer) {
                EXPECT_EQ(decodernumber, decoderNumberMW);
                strcpy(buffer,device);
            })),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMAttachAudioMixer(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](int mixerId, char* devName) {
            EXPECT_EQ(mixerId, PRIMARY_AUDIO_MIXER_ID);
            EXPECT_STREQ(devName, device);
            return OK;
        }));
#endif
#ifdef PCM_PLAYER
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMGetPcmPlayerName(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](int pcmNumber, char* devName) {
            EXPECT_EQ(pcmNumber, expected_pcmNumber);
            EXPECT_STREQ(devName, device);
            return OK;
       }));
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMAttachAudioMixer(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](int mixerId, char* devName) {
            EXPECT_EQ(mixerId, PRIMARY_AUDIO_MIXER_ID);
            EXPECT_STREQ(devName, device);
            return OK;
        }));

#endif
#ifdef AUDIO_OUT_PUT_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMAttachAudioOutput())
        .Times(1)
        .WillOnce(testing::Return(OK));
#endif
#ifdef SPDIF_SUPPORTED

    for (int i = 0; i < SHIM_CONFIG_NUM_SPDIF_DEVICES; ++i) {
        EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
            SHIMAttachSPDIFDevice(testing::_, testing::_))
            .Times(1)
            .WillOnce(testing::Invoke([&](int iIndex, int decodernumber) {
                EXPECT_GE(iIndex, 0);
                EXPECT_LT(iIndex, SHIM_CONFIG_NUM_SPDIF_DEVICES);
                EXPECT_EQ(decodernumber,decoderNumberMW);
                return OK;
            }));
    }
#endif

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPost(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OS_NO_ERR));

    // Invoke the function under test
    EXPECT_EQ(OK, SHIMAttachAudioDevices((uint8_t)decoderNumberMW));
}

/**
 * @Test Case Number: 19
 * @brief: Test SHIMAttachAudioDevices with SHIMGetAudioDecoderName failure
 * @details: Verify that SHIMAttachAudioDevices handles failure when SHIMGetAudioDecoderName fails.
 * @param[in]    :  uint8_t decoderNumberMW
 * @return       :  NOT_OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_AudioTest, SHIMAttachAudioDevicesGetDecoderNameFailTestNegative)
{

    // Setup expectations
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPend(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](OS_EVENT* pevent, USHORT timeout, UBYTE* err) {
            EXPECT_EQ(gAudioOutSem, pevent);
            EXPECT_EQ(0, timeout);
            *err = OS_NO_ERR;
        }));

#ifdef AUDIO_MIXER_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMGetAudioDecoderName(testing::_,testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            (Invoke([&](int decodernumber,char* buffer) {
                EXPECT_EQ(decodernumber, decoderNumberMW);
            })),
            testing::Return(NOT_OK)));
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMAttachAudioMixer(testing::_, testing::_))
        .Times(0); // Should not be called if SHIMGetAudioDecoderName fails
#endif

    // The following functions should not be called if SHIMGetAudioDecoderName fails
#ifdef PCM_PLAYER
        EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
            SHIMGetPcmPlayerName(testing::_, testing::_))
            .Times(0);
#endif
#ifdef AUDIO_OUT_PUT_SUPPORTED
        EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
            SHIMAttachAudioOutput())
            .Times(0);
#endif
#ifdef SPDIF_SUPPORTED
        EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
            SHIMAttachSPDIFDevice(testing::_, testing::_))
            .Times(0);
#endif

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPost(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OS_NO_ERR));

    // Invoke the function under test
    EXPECT_EQ(NOT_OK, SHIMAttachAudioDevices((uint8_t)decoderNumberMW));
}

/**
 * @Test Case Number: 20
 * @brief: Test SHIMAttachAudioDevices with SHIMAttachAudioMixer failure
 * @details: Verify that SHIMAttachAudioDevices handles failure when SHIMAttachAudioMixer fails.
 * @param[in]    :  uint8_t decoderNumberMW
 * @return       :  NOT_OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_AudioTest, SHIMAttachAudioDevicesAttachAudioMixerFailTestNegative)
{

    // Setup expectations
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPend(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](OS_EVENT* pevent, USHORT timeout, UBYTE* err) {
            EXPECT_EQ(gAudioOutSem, pevent);
            EXPECT_EQ(0, timeout);
            *err = OS_NO_ERR;
        }));

#ifdef AUDIO_MIXER_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
         SHIMGetAudioDecoderName(testing::_,testing::_))
         .Times(1)
         .WillOnce(testing::DoAll(
             (Invoke([&](int decodernumber,char* buffer) {
                 EXPECT_EQ(decodernumber, decoderNumberMW);
                 strcpy(buffer,device);
             })),
             testing::Return(OK)));

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMAttachAudioMixer(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](int mixerId, char* devName) {
            EXPECT_EQ(mixerId, PRIMARY_AUDIO_MIXER_ID);
            EXPECT_STREQ(devName, device);
            return NOT_OK;
        }));
#endif
// The following functions should not be called if SHIMAttachAudioMixer fails
#ifdef PCM_PLAYER
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMGetPcmPlayerName(testing::_, testing::_))
        .Times(0);
#endif
#ifdef AUDIO_OUT_PUT_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
         SHIMAttachAudioOutput())
        .Times(0);
#endif
#ifdef SPDIF_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMAttachSPDIFDevice(testing::_, testing::_))
        .Times(0);
#endif
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
         OSSemPost(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OS_NO_ERR));

    // Invoke the function under test
    EXPECT_EQ(NOT_OK, SHIMAttachAudioDevices((uint8_t)decoderNumberMW));
}

#ifdef PCM_PLAYER
/**
 * @Test Case Number: 21
 * @brief: Test SHIMAttachAudioDevices with SHIMGetPcmPlayerName failure
 * @details: Verify that SHIMAttachAudioDevices handles failure when SHIMGetPcmPlayerName fails.
 * @param[in]    :  uint8_t decoderNumberMW
 * @return       :  OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_AudioTest, SHIMAttachAudioDevicesGetPcmPlayerNameFailTestPositive)
{
    testing::InSequence seq; // Enforce order of calls

    // Setup expectations
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPend(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](OS_EVENT* pevent, USHORT timeout, UBYTE* err) {
            EXPECT_EQ(gAudioOutSem, pevent);
            EXPECT_EQ(0, timeout);
            *err = OS_NO_ERR;
        }));


#ifdef AUDIO_MIXER_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMGetAudioDecoderName(testing::_,testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            (Invoke([&](int decodernumber,char* buffer) {
                EXPECT_EQ(decodernumber, decoderNumberMW);
                strcpy(buffer,device);
            })),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMAttachAudioMixer(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](int mixerId, char* devName) {
            EXPECT_EQ(mixerId, PRIMARY_AUDIO_MIXER_ID);
            EXPECT_STREQ(devName, device);
            return OK;
        }));
#endif

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMGetPcmPlayerName(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](int pcmNumber, char* devName) {
            EXPECT_EQ(pcmNumber, expected_pcmNumber);
            EXPECT_STREQ(devName, device);
            return NOT_OK;
       }));

#ifdef AUDIO_OUT_PUT_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMAttachAudioOutput())
        .Times(1)
        .WillOnce(testing::Return(OK));
#endif
#ifdef SPDIF_SUPPORTED
    for (int i = 0; i < SHIM_CONFIG_NUM_SPDIF_DEVICES; ++i) {
        EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
            SHIMAttachSPDIFDevice(testing::_, testing::_))
            .Times(1)
            .WillOnce(testing::Invoke([&](int iIndex, int decodernumber) {
                EXPECT_GE(iIndex, 0);
                EXPECT_LT(iIndex, SHIM_CONFIG_NUM_SPDIF_DEVICES);
                EXPECT_EQ(decodernumber,decoderNumberMW);
                return OK;
            }));
    }
#endif
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPost(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OS_NO_ERR));

    // Invoke the function under test
    EXPECT_EQ(OK, SHIMAttachAudioDevices((uint8_t)decoderNumberMW));
}
#endif

#ifdef AUDIO_OUT_PUT_SUPPORTED
/**
 * @Test Case Number: 22
 * @brief: Test SHIMAttachAudioDevices with SHMAttachAudioOutput failure
 * @details: Verify that SHIMAttachAudioDevices handles failure when SHMAttachAudioOutput fails.
 * @param[in]    :  uint8_t decoderNumberMW
 * @return       :  NOT_OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_AudioTest, SHIMAttachAudioDevicesAttachAudioOutputFailTestNegative)
{

    // Setup expectations
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPend(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](OS_EVENT* pevent, USHORT timeout, UBYTE* err) {
            EXPECT_EQ(gAudioOutSem, pevent);
            EXPECT_EQ(0, timeout);
            *err = OS_NO_ERR;
        }));

    testing::InSequence seq; // Enforce order of calls

#ifdef AUDIO_MIXER_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMGetAudioDecoderName(testing::_,testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            (Invoke([&](int decodernumber,char* buffer) {
                EXPECT_EQ(decodernumber, decoderNumberMW);
                strcpy(buffer,device);
            })),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMAttachAudioMixer(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](int mixerId, char* devName) {
            EXPECT_EQ(mixerId, PRIMARY_AUDIO_MIXER_ID);
            EXPECT_STREQ(devName, device);
            return OK;
        }));
#endif
#ifdef PCM_PLAYER
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
         SHIMGetPcmPlayerName(testing::_, testing::_))
         .Times(1)
         .WillOnce(testing::Invoke([&](int pcmNumber, char* devName) {
             EXPECT_EQ(pcmNumber, expected_pcmNumber);
             EXPECT_STREQ(devName, device);
             return NOT_OK;
        }));
#endif
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMAttachAudioOutput())
        .Times(1)
        .WillOnce(testing::Return(NOT_OK));

#ifdef SPDIF_SUPPORTED
    // The following functions should not be called if SHMAttachAudioOutput fails
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMAttachSPDIFDevice(testing::_, testing::_))
        .Times(0);
#endif

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPost(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OS_NO_ERR));

    // Invoke the function under test
    EXPECT_EQ(NOT_OK, SHIMAttachAudioDevices((uint8_t)decoderNumberMW));
}
#endif

/**
 * @Test Case Number: 23
 * @brief: Test SHIMAttachAudioDevices with SHIMAttachSPDIFDevice failure
 * @details: Verify that SHIMAttachAudioDevices handles failure when SHIMAttachSPDIFDevice fails.
 * @param[in]    :  uint8_t decoderNumberMW
 * @return       :  NOT_OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_AudioTest, SHIMAttachAudioDevicesAttachSPDIFDeviceFailTestNegative)
{

    // Setup expectations
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPend(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](OS_EVENT* pevent, USHORT timeout, UBYTE* err) {
            EXPECT_EQ(gAudioOutSem, pevent);
            EXPECT_EQ(0, timeout);
            *err = OS_NO_ERR;
        }));

testing::InSequence seq; // Enforce order of calls

#ifdef AUDIO_MIXER_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMGetAudioDecoderName(testing::_,testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            (Invoke([&](int decodernumber,char* buffer) {
                EXPECT_EQ(decodernumber, decoderNumberMW);
                strcpy(buffer,device);
            })),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMAttachAudioMixer(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](int mixerId, char* devName) {
            EXPECT_EQ(mixerId, PRIMARY_AUDIO_MIXER_ID);
            EXPECT_STREQ(devName, device);
            return OK;
        }));
#endif
#ifdef PCM_PLAYER
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMGetPcmPlayerName(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](int pcmNumber, char* devName) {
            EXPECT_EQ(pcmNumber, expected_pcmNumber);
            EXPECT_STREQ(devName, device);
            return OK;
       }));
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMAttachAudioMixer(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](int mixerId, char* devName) {
            EXPECT_EQ(mixerId, PRIMARY_AUDIO_MIXER_ID);
            EXPECT_STREQ(devName, device);
            return OK;
        }));
#endif
#ifdef AUDIO_OUT_PUT_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMAttachAudioOutput())
        .Times(1)
        .WillOnce(testing::Return(OK));
#endif

#ifdef SPDIF_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMAttachSPDIFDevice(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(NOT_OK));
#endif

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPost(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OS_NO_ERR));

    // Invoke the function under test
    EXPECT_EQ(NOT_OK, SHIMAttachAudioDevices((uint8_t)decoderNumberMW));
}


/**
 * @Test Case Number: 24
 * @brief: Test HDISetAudioMute with valid mute TRUE
 * @details: Verify that HDISetAudioMute correctly mutes the audio output.
 * @param[in]    :  mute = TRUE
 * @return       :  OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_AudioTest, HDISetAudioMute_MuteTestPositive)
{
    // Setup expectations
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPend(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](OS_EVENT* pevent, USHORT timeout, UBYTE* err) {
            EXPECT_EQ(gAudioOutSem, pevent);
            EXPECT_EQ(0, timeout);
            *err = OS_NO_ERR;
        }));
#ifdef AUDIO_OUT_PUT_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIM_GetAudioOutMuteStatus())
        .Times(1)
        .WillOnce(testing::Return(AUDIO_UN_MUTE));

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMAnalogueAudioOutputMuteControl(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](SHIM_MUTE_STATUS status){
         EXPECT_EQ(status, expected_mute_status);
         return OK;
        }));
#endif
#ifdef SPDIF_SUPPORTED
#ifndef SHIM_CONFIG_NO_SPDIF_DIGITAL_MUTE
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMDigitalAudioOutputMuteControl(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](SHIM_MUTE_STATUS status){
         EXPECT_EQ(status, expected_mute_status);
         return OK;
        }));
#endif
#endif
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPost(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OS_NO_ERR));

    // Invoke the function under test
    EXPECT_EQ(OK, HDISetAudioMute(mute));
}

/**
 * @Test Case Number: 25
 * @brief: Test HDISetAudioMute with valid mute FALSE
 * @details: Verify that HDISetAudioMute correctly unmutes the audio output.
 * @param[in]    :  mute = FALSE
 * @return       :  OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_AudioTest, HDISetAudioMuteUnmuteTestPositive)
{
    mute = FALSE;
    expected_mute_status = AUDIO_UN_MUTE;

    // Setup expectations
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPend(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](OS_EVENT* pevent, USHORT timeout, UBYTE* err) {
            EXPECT_EQ(gAudioOutSem, pevent);
            EXPECT_EQ(0, timeout);
            *err = OS_NO_ERR;
        }));
#ifdef AUDIO_OUT_PUT_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIM_GetAudioOutMuteStatus())
        .Times(1)
        .WillOnce(testing::Return(AUDIO_MUTE));

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMAnalogueAudioOutputMuteControl(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](SHIM_MUTE_STATUS status){
         EXPECT_EQ(status, expected_mute_status);
         return OK;
        }));
#endif
#ifdef SPDIF_SUPPORTED
#ifndef SHIM_CONFIG_NO_SPDIF_DIGITAL_MUTE
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMDigitalAudioOutputMuteControl(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](SHIM_MUTE_STATUS status){
         EXPECT_EQ(status, expected_mute_status);
         return OK;
        }));
#endif
#endif
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPost(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OS_NO_ERR));

    // Invoke the function under test
    EXPECT_EQ(OK, HDISetAudioMute(mute));
}

/**
 * @Test Case Number: 26
 * @brief: Test HDISetAudioMute with both SHIMAnalogueAudioOutputMuteControl and
 *          SHIMDigitalAudioOutputMuteControl failures
 * @details: Verify that HDISetAudioMute handles failure when both SHIMAnalogueAudioOutputMuteControl
 *            and SHIMDigitalAudioOutputMuteControl fail.
 * @param[in]    :  mute = TRUE
 * @return       :  NOT_OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_AudioTest, HDISetAudioMuteBothAnlaogAndDigitalMuteFailTestNegative)
{
    // Setup expectations
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPend(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](OS_EVENT* pevent, USHORT timeout, UBYTE* err) {
            EXPECT_EQ(gAudioOutSem, pevent);
            EXPECT_EQ(0, timeout);
            *err = OS_NO_ERR;
        }));
#ifdef AUDIO_OUT_PUT_SUPPORTED
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIM_GetAudioOutMuteStatus())
        .Times(1)
        .WillOnce(testing::Return(AUDIO_UN_MUTE));

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMAnalogueAudioOutputMuteControl(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](SHIM_MUTE_STATUS status){
         EXPECT_EQ(status, expected_mute_status);
         return NOT_OK;
        }));
#endif

#ifdef SPDIF_SUPPORTED
#ifndef SHIM_CONFIG_NO_SPDIF_DIGITAL_MUTE
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMDigitalAudioOutputMuteControl(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([&](SHIM_MUTE_STATUS status){
         EXPECT_EQ(status, expected_mute_status);
         return NOT_OK;
        }));
#endif
#endif
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPost(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OS_NO_ERR));

    // Invoke the function under test
    EXPECT_EQ(NOT_OK, HDISetAudioMute(mute));
}


/**
 * @Test Case Number: 27
 * @brief: Test HDISetAudioMute with invalid input
 * @details: Verify that HDISetAudioMute returns an error when an invalid mute value is provided.
 * @param[in]:    :  mute: Invalid mute value (not TRUE or FALSE).
 * @return       :  PARAMETER_ERROR
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_AudioTest, HDISetAudioMuteInvalidInputTestNegative)
{
    BOOLEAN mute = (BOOLEAN)2;

    // No semaphore or mute control functions should be called due to invalid input
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPend(testing::_, testing::_, testing::_))
        .Times(0);
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIM_GetAudioOutMuteStatus())
        .Times(0);
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMAnalogueAudioOutputMuteControl(testing::_))
        .Times(0);
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        SHIMDigitalAudioOutputMuteControl(testing::_))
        .Times(0);
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>(),
        OSSemPost(testing::_))
        .Times(0);

    // Invoke the function under test and expect an error
    EXPECT_EQ(PARAMETER_ERROR, HDISetAudioMute(mute));
}

