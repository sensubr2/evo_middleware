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
 * logging_clientCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 19-01-2026
 *
 * @brief This file contains the Mock Class implementation for GTest L2 Test cases
    for logging_client interfaces. It uses Unique class object to handle C to CPP call transition.
 */

#include "logging_clientCommonMock.h"

extern "C"
{

/* Mock Function Implementation - Application Launch Event Logging */
void SendApplaunchFailureEvent(char* eventDetails)
{
    GetInstance<logging_clientCommonMock>().SendApplaunchFailureEvent(eventDetails);
}

/* Mock Function Implementations - Media Event Logging */
void NotifyLiveStartSession(UBYTE *content_id, CONTEXT_ID context_id)
{
    GetInstance<logging_clientCommonMock>().NotifyLiveStartSession(content_id, context_id);
}

void NotifyTrackChange(MEDIAPLAYER_SESSION_HANDLE session_handle, CONTEXT_ID context_id,
                      TrackType trackType, USHORT trackId)
{
    GetInstance<logging_clientCommonMock>().NotifyTrackChange(session_handle, context_id, trackType, trackId);
}

void NotifyStreamingSessionObjectChange(STREAMING_SESSION_INFO *streamingSessionInfo)
{
    GetInstance<logging_clientCommonMock>().NotifyStreamingSessionObjectChange(streamingSessionInfo);
}

void NotifyPlaybackFailureReason(const char *failureReason)
{
    GetInstance<logging_clientCommonMock>().NotifyPlaybackFailureReason(failureReason);
}

/* Mock Function Implementation - Waiting Room */
void SetWaitingRoomIsDisplayedToUser(BOOLEAN isDisplayedToUser)
{
    GetInstance<logging_clientCommonMock>().SetWaitingRoomIsDisplayedToUser(isDisplayedToUser);
}

} /* extern "C" */
