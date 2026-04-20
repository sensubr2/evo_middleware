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
 * @Author -
 * @Created date -
 *
 * @brief This file contains the Mock class header file GTest L1 Test cases
    for uplayer.c file. it uses Unique class object to handle C to CPP call transition.
 */

#ifndef UPLAYER_MOCK_HEADER
#define UPLAYER_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"
#include "apitype.h"
#include "hditype.h"

/* Include stub xtvtypes.h before tv_core.h to ensure type definitions are available */
#ifndef _INC_XTVTYPES
#include "xtvtypes.h"
#endif

#include "ucos.h"
#include "tv_core.h"
#include "uplayer.h"
#include "uplugin.h"
#include "uplayer_internal.h"
#include "content_util.h"

/* Definitions from uplayer.c */
#define MAX_NO_OF_INSTANCES_PER_SESSION (MAX_SESSIONS_PER_PLUGIN)
#define MAX_NO_OF_SESSION_INSTANCES (PLAYER_SESSION_TYPE_MAXIMUM*MAX_NO_OF_INSTANCES_PER_SESSION)

/* Forward declarations from uplayer.c */
typedef struct _PLAYER_INSTANCE_INFO
{
    BOOLEAN                 IsInUse;
    PLAYER_SESSION_TYPE     session_type;
    PLAYER_SESSION_HANDLE   session_handle;
    ULONG                   session_idx;
} PLAYER_INSTANCE_INFO;

typedef struct _UNIFIED_PLAYER_INFO
{
    BOOLEAN                     bIsInitialized;
    PLAYER_PLUGIN_INSTANCE      plugin_info[PLAYER_SESSION_TYPE_MAXIMUM];
    PLAYER_CLIENT_INFO          client_info[PLAYER_MAXIMUM_CLIENTS_SUPPORTED];
    PLAYER_INSTANCE_INFO        session_reference [MAX_NO_OF_SESSION_INSTANCES];
    SHORT                       NoOfSessionReferences;
    SHORT                       NoOfClients;
    SHORT                       NoOfPlugins;
    OS_EVENT                    *sem_object;
    LONG                        thread_id;
    ULONG                       counter;
} UNIFIED_PLAYER_INIFO;

extern UNIFIED_PLAYER_INIFO unified_player;

#ifdef __cplusplus
}
#endif

class Player_uplayerMock : public EvoModuleMock
{
public:
    Player_uplayerMock() {}
    virtual ~Player_uplayerMock() {}

    /* Mock for PLAYER_GetPluginType */
    MOCK_METHOD4(PLAYER_GetPluginType,
                 PLAYER_SESSION_TYPE(UBYTE *content_id,
                                    PLAYER_TYPE_ENUM play_type,
                                    PLAYER_SOURCE_DEVICE_TYPE source_device_type,
                                    PLAYER_DESTINATION_DEVICE_TYPE destn_device_type));

    /* Mock for PLAYER_GenerateHandle */
    MOCK_METHOD1(PLAYER_GenerateHandle,
                 PLAYER_SESSION_HANDLE(PLAYER_SESSION_TYPE session_type));

    /* Mock for PLAYER_UpdatePluginHandle */
    MOCK_METHOD3(PLAYER_UpdatePluginHandle,
                 void(PLAYER_SESSION_HANDLE player_handle,
                      PLAYER_SESSION_HANDLE plugin_handle,
                      ULONG plugin_specific_idx));

    /* Mock for PLAYER_FreeSession */
    MOCK_METHOD1(PLAYER_FreeSession,
                 STATUS(PLAYER_SESSION_HANDLE player_handle));

    /* Mock for OSSemCreate */
    MOCK_METHOD1(OSSemCreate, OS_EVENT*(ULONG value));

    /* Mock for OSSemPend */
    MOCK_METHOD3(OSSemPend, void(OS_EVENT *sem, ULONG timeout, BYTE *result));

    /* Mock for OSSemPost */
    MOCK_METHOD1(OSSemPost, BYTE(OS_EVENT *sem));

    /* Mock for content_util functions */
    MOCK_METHOD1(CU_GetContentSource, CU_CONTENT_SOURCE(const UBYTE *content_id));

    MOCK_METHOD1(CU_GetContentType, CU_CONTENT_TYPE(const UBYTE *content_id));

    /* Mock for CU_GetContentType with output parameter (STATUS-based API) */
    MOCK_METHOD2(CU_GetContentTypeStatus,
                 STATUS(UBYTE *content_id, CU_CONTENT_TYPE *type));

    /* Mock for plugin interface functions */
    MOCK_METHOD2(PLUGIN_StartSession,
                 STATUS(PLUGIN_SESSION_START_PARAM *param,
                        PLAYER_SESSION_HANDLE *handle));

    MOCK_METHOD3(PLUGIN_StopSession,
                 STATUS(PLAYER_SESSION_HANDLE handle,
                        PLAYER_STOP_MODE mode,
                        ULONG reason));

    MOCK_METHOD1(PLUGIN_IsSrcSupported,
                 STATUS(PLUGIN_SESSION_START_PARAM *param));
};

/* C wrapper functions to redirect calls to mock */
extern "C" {

PLAYER_SESSION_TYPE PLAYER_GetPluginType(UBYTE *content_id,
                                         PLAYER_TYPE_ENUM play_type,
                                         PLAYER_SOURCE_DEVICE_TYPE source_device_type,
                                         PLAYER_DESTINATION_DEVICE_TYPE destn_device_type);

PLAYER_SESSION_HANDLE PLAYER_GenerateHandle(PLAYER_SESSION_TYPE session_type);

void PLAYER_UpdatePluginHandle(PLAYER_SESSION_HANDLE player_handle,
                               PLAYER_SESSION_HANDLE plugin_handle,
                               ULONG plugin_specific_idx);

STATUS PLAYER_FreeSession(PLAYER_SESSION_HANDLE player_handle);

void PLAYER_Lock(void);
void PLAYER_Release(void);

/* Plugin interface wrappers */
STATUS PLUGIN_StartSession(PLUGIN_SESSION_START_PARAM *param,
                           PLAYER_SESSION_HANDLE *handle);

STATUS PLUGIN_StopSession(PLAYER_SESSION_HANDLE handle,
                          PLAYER_STOP_MODE mode,
                          ULONG reason);

BOOLEAN PLUGIN_IsSrcSupported(PLUGIN_SESSION_START_PARAM *param);

}

#endif /* UPLAYER_MOCK_HEADER */
