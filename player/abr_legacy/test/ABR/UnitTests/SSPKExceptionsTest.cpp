/*
 * Copyright (c) 2013: Cisco Systems Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in Cisco Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with Cisco Limited. Use of this material without an express
 * licence from Cisco Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#include "gtest/gtest.h"

#include "ABR.h"
#include "ABRBridgeBase.h"
#include "ABRBridgeSmoothStream.h"
#include "SSPKExceptionsTest.h"

namespace abr {

static ABR_CALLBACKS call;
static ABR_SESSION_CONFIG config;

static AbrBridgeBase *bridge = NULL;

//error counters
int errorPointerFileCorruptCount = 0;
int errorDownloadManifestFileCorruptCount = 0;
int errorPointerDownloadNoConnectionCount = 0;
int errorDownloadNetworkUnavailableCount = 0;
int errorBandwithTooLowCount = 0;

SSPK::ESmoothTransportError manifestErrors[6] = {
    SSPK::SmoothTransportError_ManifestParseFailed,
    SSPK::SmoothTransportError_ManifestVersionUnsupported,
    SSPK::SmoothTransportError_ManifestVersionUnsupported,
    SSPK::SmoothTransportError_ManifestHttpInvalidResult,
    SSPK::SmoothTransportError_ChunkHdrParseFailed,
    SSPK::SmoothTransportError_ChunkInvalidData
};

SSPK::ESmoothTransportError networkErrors[12] = {
    SSPK::SmoothTransportError_SocketAlreadyClosed,
    SSPK::SmoothTransportError_SocketReadError,
    SSPK::SmoothTransportError_SocketOpenFailed,
    SSPK::SmoothTransportError_SocketConnectFailed,
    SSPK::SmoothTransportError_SocketSendFailed,
    SSPK::SmoothTransportError_SocketRecvFailed,
    SSPK::SmoothTransportError_HttpParseResponseFailed,
    SSPK::SmoothTransportError_HttpInvalidResult,
    SSPK::SmoothTransportError_HttpTooManyRedirect,
    SSPK::SmoothTransportError_HttpRedirectFailed,
    SSPK::SmoothTransportError_HttpRedirectNotAllowed,
    SSPK::SmoothTransportError_HttpCreateFailed
};

SSPK::SmoothTransportStatus underrunStatus;

void handleStatusNotification(ABR_SESSION s, ABR_STATUS status) {
    switch(status) {
    case ABR_STATUS_POINTER_FILE_CORRUPT:
        errorPointerFileCorruptCount++;
        break;
    case ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT:
        errorDownloadManifestFileCorruptCount++;
        break;
    case ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION:
        errorPointerDownloadNoConnectionCount++;
        break;
    case ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE:
        errorDownloadNetworkUnavailableCount++;
        break;
    case ABR_STATUS_BANDWIDTH_TOO_LOW:
        errorBandwithTooLowCount++;
        break;
    default:
        break;
    }
}

static void create_bridge(ABR_SESSION_TYPE session) {
    memset(&call, 0, sizeof(call));
    memset(&config, 0, sizeof(config));

    call._statusCatcher = &handleStatusNotification;
    config._protocolType = ABR_PROTOCOL_TYPE_MS_SMOOTH_STREAMING;
    config._sessionType = session;
    bridge = CreateAbrBridgeSmoothStream(call, config);
}

SSPKExceptionsTest::SSPKExceptionsTest() {}

void SSPKExceptionsTest::testError(SSPK::SmoothTransportError error) {
    AbrBridgeSmoothStream *smooth = static_cast<AbrBridgeSmoothStream*>(bridge);
    smooth->ErrorCallback(error);
}

void SSPKExceptionsTest::testStatus(SSPK::SmoothTransportStatus status) {
    AbrBridgeSmoothStream *smooth = static_cast<AbrBridgeSmoothStream*>(bridge);
    smooth->StatusCallback(status);
}

TEST_F(SSPKExceptionsTest, testPlaybackErrors) {
    errorPointerFileCorruptCount = 0;
    errorDownloadManifestFileCorruptCount = 0;
    errorPointerDownloadNoConnectionCount = 0;
    errorDownloadNetworkUnavailableCount = 0;
    errorBandwithTooLowCount = 0;

    create_bridge(ABR_SESSION_TYPE_PLAYBACK);

    for (unsigned int i = 0; i < sizeof(manifestErrors)/sizeof(SSPK::ESmoothTransportError); ++i) {
        SSPK::SmoothTransportError error;
        error._errorCode = manifestErrors[i];
        testError(error);
    }

    for (unsigned int i = 0; i < sizeof(networkErrors)/sizeof(SSPK::ESmoothTransportError); ++i) {
        SSPK::SmoothTransportError error;
        error._errorCode = networkErrors[i];

        // some of the error conditions here now trigger a connection reset to occur
        // without properly setting up the rest of the bridge this test will now cause the SSPK to core dump
        // there is currently only one error in this list that's safe to test ...
        if (error._errorCode == SSPK::SmoothTransportError_SocketOpenFailed) {
            testError(error);
        }
    }

    underrunStatus._update = SSPK::SmoothTransportStatus_Underrun;
    testStatus(underrunStatus);

    delete bridge;

    EXPECT_EQ(6, errorPointerFileCorruptCount);
    EXPECT_EQ(0, errorDownloadManifestFileCorruptCount);
    EXPECT_EQ(1, errorPointerDownloadNoConnectionCount);
    EXPECT_EQ(0, errorDownloadNetworkUnavailableCount);
    EXPECT_EQ(1, errorBandwithTooLowCount);
}

TEST_F(SSPKExceptionsTest, testDownloadErrors) {
    errorPointerFileCorruptCount = 0;
    errorDownloadManifestFileCorruptCount = 0;
    errorPointerDownloadNoConnectionCount = 0;
    errorDownloadNetworkUnavailableCount = 0;
    errorBandwithTooLowCount = 0;

    create_bridge(ABR_SESSION_TYPE_DOWNLOAD);

    for (unsigned int i = 0; i < sizeof(manifestErrors)/sizeof(SSPK::ESmoothTransportError); ++i) {
        SSPK::SmoothTransportError error;
        error._errorCode = manifestErrors[i];
        testError(error);
    }

    for (unsigned int i = 0; i < sizeof(networkErrors)/sizeof(SSPK::ESmoothTransportError); ++i) {
        SSPK::SmoothTransportError error;
        error._errorCode = networkErrors[i];
        testError(error);
    }

    testStatus(underrunStatus);

    delete bridge;

    EXPECT_EQ(0, errorPointerFileCorruptCount);
    EXPECT_EQ(6, errorDownloadManifestFileCorruptCount);
    EXPECT_EQ(0, errorPointerDownloadNoConnectionCount);
    EXPECT_EQ(12, errorDownloadNetworkUnavailableCount);
    EXPECT_EQ(1, errorBandwithTooLowCount);
}

} // namespace abr

