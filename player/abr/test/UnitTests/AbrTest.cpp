/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "AbrTest.h"

namespace abr {

DurationMs AbrTest::getTuneTime(AbrBridgeBase* base) {
    return reinterpret_cast<AsyncBridgeBase*>(base)->m_afterChangeTuneTimeMs;
}

void handleFlushChunkTokens(ABR_SESSION session, ABR_CHUNK_TOKEN_ENTRY* tokens, int tokenCount) {
    LOG_LOW("token Count is currently " + abr::porting::lexical_cast<abr::porting::string>(tokenCount));
    }

// Test config setup in AbrCreateSession + some more checks
TEST_F(AbrTest, CreateSession_checkConfigs1) {
    ABR_CALLBACKS callbacks;
    memset(&callbacks, 0, sizeof(callbacks));
    char * privateHeaders[2];
    privateHeaders[0] = (char *)"Private-Header-1";
    privateHeaders[1] = (char *)"Private-Header-2";
    ABR_SESSION_CONFIG config;
    memset(&config, 0, sizeof(config));
    config._afterChangeTuneTimeMs = -1;
    config._decrypt._blockSizeMin = 0;
    config._decrypt._blockSizeMax = 0;
    config._numberOfAdditionalPrivateHeaders = 2;
    config._additionalPrivateHeaders = privateHeaders;

    callbacks._flushChunkTokens = &handleFlushChunkTokens;
    ABR_SESSION session = AbrCreateSession(callbacks, config);
    EXPECT_NE(static_cast<ABR_SESSION>(NULL), session);

    const ABR_SESSION_CONFIG *resultConfig = reinterpret_cast<AbrBridgeBase*>(session)->getSessionConfig();
    porting::shared_ptr<porting::vector<porting::string> > resultHeaders = reinterpret_cast<AbrBridgeBase*>(session)->getRequestedPrivateHeaders();
    EXPECT_EQ(0L, resultConfig->_afterChangeTuneTimeMs);
    EXPECT_EQ(porting::numeric_limits<unsigned long>::max(), resultConfig->_decrypt._blockSizeMin);
    EXPECT_EQ(1, resultConfig->_decrypt._inPlace); // With config._decrypt._blockSizeMax == 0 decryption in place is supported.
    EXPECT_EQ(2U, resultHeaders->size());
    EXPECT_EQ(porting::string("Private-Header-1"), resultHeaders->front());
    EXPECT_EQ(porting::string("Private-Header-2"), resultHeaders->back());

    // Default values are applied:
    EXPECT_EQ(1UL, resultConfig->_decrypt._blockSizeStep);
    EXPECT_EQ(10UL, resultConfig->_maxConsecutiveRedirections);
    EXPECT_EQ(10000UL, resultConfig->_defaultSegmentDurationMs);
    EXPECT_EQ(30UL * MILLISECONDS_IN_SECOND, resultConfig->_cappedBufferLevelMs);
    EXPECT_EQ(2UL, resultConfig->_cappedIframeToDeliver);
    EXPECT_EQ(50UL * 1024 * 1024, resultConfig->_maximumDownloadManifestSize);

    // Some more checks
    EXPECT_EQ(ABR_HTTP_SYNC_TYPE, AbrGetHttpApiType());

    ::AbrDestroySession(session);
}

// More config checks
TEST_F(AbrTest, CreateSession_checkConfigs2) {
    ABR_CALLBACKS callbacks;
    memset(&callbacks, 0, sizeof(callbacks));
    ABR_SESSION_CONFIG config;
    memset(&config, 0, sizeof(config));
    config._afterChangeTuneTimeMs = -1;
    config._decrypt._blockSizeMin = 751;
    config._strategyType = static_cast<ABR_STRATEGY_TYPE>(7);

    callbacks._flushChunkTokens = &handleFlushChunkTokens;
    ABR_SESSION session = AbrCreateSession(callbacks, config);

    EXPECT_NE(static_cast<ABR_SESSION>(NULL), session);

    const ABR_SESSION_CONFIG *resultConfig = reinterpret_cast<AbrBridgeBase*>(session)->getSessionConfig();
    EXPECT_EQ(0L, resultConfig->_afterChangeTuneTimeMs);
    EXPECT_EQ(752UL, resultConfig->_decrypt._blockSizeMin); // overriden for efficiency
    EXPECT_EQ(ABR_STRATEGY_DEFAULT_ADAPTIVE, resultConfig->_strategyType);

    ::AbrDestroySession(session);
}

// Created session is NULL
TEST_F(AbrTest, CreateSession_null) {
    ABR_CALLBACKS callbacks;
    memset(&callbacks, 0, sizeof(callbacks));
    ABR_SESSION_CONFIG config;
    memset(&config, 0, sizeof(config));
    config._decrypt._blockSizeMax = 751;

    callbacks._flushChunkTokens = &handleFlushChunkTokens;
    ABR_SESSION session = AbrCreateSession(callbacks, config);

    EXPECT_EQ(static_cast<ABR_SESSION>(NULL), session); // Session creation failed: Decryption maximum block size is smaller than the minimum supported size (752)

#if defined (ABR_DEBUG_BUILD) || !defined(NDEBUG) // Not for release build
    // As session is null, all of these methods will result in assert:
    ABR_USER_DATA data(0);
    ASSERT_DEATH(::AbrSetUserData(session, data), "");
    ASSERT_DEATH(::AbrGetUserData(session), "");
    ASSERT_DEATH(::AbrSetSourceURI(session, "", 1, ABR_POSITION_START_POINT), "");
    ASSERT_DEATH(::AbrSetNextSourceURI(session, "", 1, ABR_POSITION_START_POINT), "");
    ASSERT_DEATH(::AbrStart(session), "");
    ASSERT_DEATH(::AbrStop(session, 1), "");
    ASSERT_DEATH(::AbrPause(session), "");
    ASSERT_DEATH(::AbrResume(session), "");
    ASSERT_DEATH(::AbrSeek(session, 1, ABR_POSITION_START_POINT), "");
    ABR_SEEK_BOUNDARY_CLIPPING clipping;
    ASSERT_DEATH(::AbrGetLastSeekPosition(session, &clipping), "");
    ASSERT_DEATH(::AbrGetLastSeekPositionWithTimeout(session, &clipping, 1), "");
    ASSERT_DEATH(::AbrGetCurrentPosition(session, ABR_POSITION_START_POINT), "");
    ASSERT_DEATH(::AbrTriggerSubchannelRefresh(session), "");
    ASSERT_DEATH(::AbrTriggerStreamRefresh(session), "");
    ASSERT_DEATH(::AbrHandleDecoderStart(session), "");
    ASSERT_DEATH(::AbrHandleDecoderUnderflow(session), "");
    ABR_PREPROCESS_INFO preprocessInfo;
    ASSERT_DEATH(::AbrNotifyPreProcessingComplete(session, 1, &preprocessInfo, 1UL), "");
    ASSERT_DEATH(::AbrSetTrickSpeed(session, ABR_TRICK_MODE_TYPE_NONE, 1), "");
    char buffer;
    int bufferLength;
    ASSERT_DEATH(::AbrSerialiseSession(session, &buffer, &bufferLength), "");
    ASSERT_DEATH(::AbrRestoreSession(session, &buffer, &bufferLength), "");
    ASSERT_DEATH(::AbrSetSeekBounds(session, 1ULL, 1ULL), "");
    ASSERT_DEATH(::AbrSeekToDate(session, 1ULL), "");
    ASSERT_DEATH(::AbrQuerySourceUri(session, "", 1, ABR_POSITION_START_POINT), "");
    ABR_CHUNK_TOKEN_ENTRY tokens;
    ASSERT_DEATH(::AbrNotifyFlushChunkTokensExpired(session, &tokens, 1), "");
    ABR_LICENSE_ACQUISITION_RESULT result = ABR_LICENSE_ACQUISITION_SUCCESSFUL;
    ASSERT_DEATH(::AbrNotifyLicenseAcquisitionComplete(session, result), "");
#else
    ABR_USER_DATA data = reinterpret_cast<void*>(0x123);
    ::AbrSetUserData(session, data);
    EXPECT_NE(::AbrGetUserData(session), data);
    // Difficult to check the output of these methods - session is null so nothing will be happening. But let's call them anyway - at least will know that we don't crash.
    ::AbrSetSourceURI(session, "", 1, ABR_POSITION_START_POINT);
    ::AbrSetNextSourceURI(session, "", 1, ABR_POSITION_START_POINT);
    ::AbrStart(session);
    ::AbrStop(session, 1);
    ::AbrPause(session);
    ::AbrResume(session);
    ::AbrSeek(session, 1, ABR_POSITION_START_POINT);
    ABR_SEEK_BOUNDARY_CLIPPING clipping;
    ::AbrGetLastSeekPosition(session, &clipping);
    ::AbrGetLastSeekPositionWithTimeout(session, &clipping, 1);
    ::AbrGetCurrentPosition(session, ABR_POSITION_START_POINT);
    ::AbrTriggerSubchannelRefresh(session);
    ::AbrTriggerStreamRefresh(session);
    ::AbrHandleDecoderStart(session);
    ::AbrHandleDecoderUnderflow(session);
    ABR_PREPROCESS_INFO preprocessInfo;
    ::AbrNotifyPreProcessingComplete(session, 1, &preprocessInfo, 1UL);
    ::AbrSetTrickSpeed(session, ABR_TRICK_MODE_TYPE_NONE, 1);
    char buffer;
    int bufferLength;
    ::AbrSerialiseSession(session, &buffer, &bufferLength);
    ::AbrRestoreSession(session, &buffer, &bufferLength);
    ::AbrSetSeekBounds(session, 1ULL, 1ULL);
    ::AbrSeekToDate(session, 1ULL);
    ::AbrQuerySourceUri(session, "", 1, ABR_POSITION_START_POINT);
    ABR_CHUNK_TOKEN_ENTRY tokens;
    ::AbrNotifyFlushChunkTokensExpired(session, &tokens, 1);
    ABR_LICENSE_ACQUISITION_RESULT result = ABR_LICENSE_ACQUISITION_SUCCESSFUL;
    ::AbrNotifyLicenseAcquisitionComplete(session, result);
#endif
    ::AbrDestroySession(session);
}

} // abr
