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
 * logging_clientCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 19-01-2026
 *
 * @brief This file contains the Mock Class header file for GTest L2 Test cases
    for logging_client interfaces. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef LOGGING_CLIENT_MOCK_HEADER
#define LOGGING_CLIENT_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* Include actual source headers */

#include "middleware_headers.h"
#include "event_logger.h"

#ifdef __cplusplus
}
#endif

#include "EvoMockBase.h"

using namespace ::testing;

/**
 * @class logging_clientCommonMock
 * @brief Mock class for all public APIs in logging_client
 */
class logging_clientCommonMock : public EvoModuleMock
{
public:
    virtual ~logging_clientCommonMock(){}

    /* Mock APIs for application launch event logging */
    MOCK_METHOD(void, SendApplaunchFailureEvent, (char* eventDetails), ());
    
    /* Mock APIs for media event logging */
    MOCK_METHOD(void, NotifyLiveStartSession, (UBYTE *content_id, CONTEXT_ID context_id), ());
    MOCK_METHOD(void, NotifyTrackChange, (MEDIAPLAYER_SESSION_HANDLE session_handle, CONTEXT_ID context_id, TrackType trackType, USHORT trackId), ());
    MOCK_METHOD(void, NotifyStreamingSessionObjectChange, (STREAMING_SESSION_INFO *streamingSessionInfo), ());
    MOCK_METHOD(void, NotifyPlaybackFailureReason, (const char *failureReason), ());
    
    /* Mock APIs for Waiting Room */
    MOCK_METHOD(void, SetWaitingRoomIsDisplayedToUser, (BOOLEAN isDisplayedToUser), ());
};

#endif /* LOGGING_CLIENT_MOCK_HEADER */
