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
 * uplayerMock.h
 * ============================
 *
 * @brief Mock header for player component external dependencies
 */

#ifndef UPLAYER_MOCK_H
#define UPLAYER_MOCK_H

#include <gmock/gmock.h>
#include <gtest/gtest.h>

extern "C" {
#include "type.h"
#include "apitype.h"
#include "tv_core.h"
#include "uplayer.h"
#include "uplayer_internal.h"
#include "content_util.h"
#include "ucos.h"
#include "xdebug_ng.h"
}

class Player_uplayerMock
{
public:
    virtual ~Player_uplayerMock() {}
    
    /* OS/Synchronization mocks */
    virtual STATUS OS_SemaphoreCreate(OS_EVENT **event, LONG initial_value, LONG max_value) = 0;
    virtual STATUS OS_SemaphoreWait(OS_EVENT *event, ULONG timeout) = 0;
    virtual STATUS OS_SemaphoreSignal(OS_EVENT *event) = 0;
    virtual STATUS OS_SemaphoreDelete(OS_EVENT *event) = 0;
    
    /* Debug mocks */
    virtual void XDEBUG_LOW_REPORT_0(ULONG param, const char *msg) = 0;
    virtual void XDEBUG_LOW_REPORT_1(ULONG param, const char *msg, ...) = 0;
    virtual void XDEBUG_LOW_REPORT_2(ULONG param, const char *msg, ...) = 0;
    virtual void XDEBUG_LOW_REPORT_3(ULONG param, const char *msg, ...) = 0;
    
    /* Content utility mocks */
    virtual STATUS CU_GetContentType(UBYTE *content_id, CU_CONTENT_TYPE *type) = 0;
    
    /* Plugin interface mocks */
    virtual STATUS PLUGIN_StartSession(PLUGIN_SESSION_START_PARAM *param, PLAYER_SESSION_HANDLE *handle) = 0;
    virtual STATUS PLUGIN_StopSession(PLAYER_SESSION_HANDLE handle, PLAYER_STOP_MODE mode, LONG reason) = 0;
    virtual STATUS PLUGIN_IsSrcSupported(PLUGIN_SESSION_START_PARAM *param) = 0;
};

extern Player_uplayerMock *g_uplayerMock;

#endif /* UPLAYER_MOCK_H */
