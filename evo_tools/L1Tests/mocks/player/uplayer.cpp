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
 * uplayer.cpp
 * ============================
 *
 * @brief Mock implementation for player component external dependencies
 */

#include "uplayerMock.h"
#include "EvoBaseFixture.h"

Player_uplayerMock *g_uplayerMock = nullptr;

class Player_uplayerMockImpl : public Player_uplayerMock
{
public:
    MOCK_METHOD3(OS_SemaphoreCreate, STATUS(OS_EVENT **event, LONG initial_value, LONG max_value));
    MOCK_METHOD2(OS_SemaphoreWait, STATUS(OS_EVENT *event, ULONG timeout));
    MOCK_METHOD1(OS_SemaphoreSignal, STATUS(OS_EVENT *event));
    MOCK_METHOD1(OS_SemaphoreDelete, STATUS(OS_EVENT *event));
    
    MOCK_METHOD2(XDEBUG_LOW_REPORT_0, void(ULONG param, const char *msg));
    MOCK_METHOD2(XDEBUG_LOW_REPORT_1, void(ULONG param, const char *msg, ...));
    MOCK_METHOD2(XDEBUG_LOW_REPORT_2, void(ULONG param, const char *msg, ...));
    MOCK_METHOD2(XDEBUG_LOW_REPORT_3, void(ULONG param, const char *msg, ...));
    
    MOCK_METHOD2(CU_GetContentType, STATUS(UBYTE *content_id, CU_CONTENT_TYPE *type));
    
    MOCK_METHOD2(PLUGIN_StartSession, STATUS(PLUGIN_SESSION_START_PARAM *param, PLAYER_SESSION_HANDLE *handle));
    MOCK_METHOD3(PLUGIN_StopSession, STATUS(PLAYER_SESSION_HANDLE handle, PLAYER_STOP_MODE mode, LONG reason));
    MOCK_METHOD1(PLUGIN_IsSrcSupported, STATUS(PLUGIN_SESSION_START_PARAM *param));
};

extern "C" {

/* OS/Synchronization function wrappers */
STATUS OS_SemaphoreCreate(OS_EVENT **event, LONG initial_value, LONG max_value)
{
    if (g_uplayerMock != nullptr)
        return g_uplayerMock->OS_SemaphoreCreate(event, initial_value, max_value);
    return OK;
}

STATUS OS_SemaphoreWait(OS_EVENT *event, ULONG timeout)
{
    if (g_uplayerMock != nullptr)
        return g_uplayerMock->OS_SemaphoreWait(event, timeout);
    return OK;
}

STATUS OS_SemaphoreSignal(OS_EVENT *event)
{
    if (g_uplayerMock != nullptr)
        return g_uplayerMock->OS_SemaphoreSignal(event);
    return OK;
}

STATUS OS_SemaphoreDelete(OS_EVENT *event)
{
    if (g_uplayerMock != nullptr)
        return g_uplayerMock->OS_SemaphoreDelete(event);
    return OK;
}

/* Debug function wrappers */
void XDEBUG_LOW_REPORT_0(ULONG param, const char *msg)
{
    if (g_uplayerMock != nullptr)
        g_uplayerMock->XDEBUG_LOW_REPORT_0(param, msg);
}

void XDEBUG_LOW_REPORT_1(ULONG param, const char *msg, ...)
{
    if (g_uplayerMock != nullptr)
        g_uplayerMock->XDEBUG_LOW_REPORT_1(param, msg);
}

void XDEBUG_LOW_REPORT_2(ULONG param, const char *msg, ...)
{
    if (g_uplayerMock != nullptr)
        g_uplayerMock->XDEBUG_LOW_REPORT_2(param, msg);
}

void XDEBUG_LOW_REPORT_3(ULONG param, const char *msg, ...)
{
    if (g_uplayerMock != nullptr)
        g_uplayerMock->XDEBUG_LOW_REPORT_3(param, msg);
}

/* Content utility function wrappers */
STATUS CU_GetContentType(UBYTE *content_id, CU_CONTENT_TYPE *type)
{
    if (g_uplayerMock != nullptr)
        return g_uplayerMock->CU_GetContentType(content_id, type);
    if (type) *type = CU_CONTENT_TYPE_LIVE;
    return OK;
}

/* Plugin interface function wrappers */
STATUS PLUGIN_StartSession(PLUGIN_SESSION_START_PARAM *param, PLAYER_SESSION_HANDLE *handle)
{
    if (g_uplayerMock != nullptr)
        return g_uplayerMock->PLUGIN_StartSession(param, handle);
    if (handle) *handle = 0;
    return OK;
}

STATUS PLUGIN_StopSession(PLAYER_SESSION_HANDLE handle, PLAYER_STOP_MODE mode, LONG reason)
{
    if (g_uplayerMock != nullptr)
        return g_uplayerMock->PLUGIN_StopSession(handle, mode, reason);
    return OK;
}

BOOLEAN PLUGIN_IsSrcSupported(PLUGIN_SESSION_START_PARAM *param)
{
    if (g_uplayerMock != nullptr)
        return (BOOLEAN)g_uplayerMock->PLUGIN_IsSrcSupported(param);
    return FALSE;
}

} /* extern "C" */
