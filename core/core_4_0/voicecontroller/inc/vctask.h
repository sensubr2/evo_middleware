/*
 * Copyright (c) Synamedia Limited 2021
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
 * vcdbusclient.cpp
 * ============================
 *
 * @Author - Abhay
 * @Created date - 24-07-2022
 *
 * @brief This file contains the declaration of vc task interfaces
 */

#ifndef __VCTASK_H__
#define __VCTASK_H__

#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

#define VC_MAX_CMD_RESPONSE_STRING      1024
#define VC_DELETEDB_RESPONSE_TIMEOUT    (5 * 100)

typedef struct
{
    const char *topic_name;
    uint32_t   *payload;
}VCTASK_MESSAGE;

typedef enum _VCTASK_EVENT
{
    VCTASK_EVENT_UNDEF=0,
    VCTASK_EVENT_INIT,
    VCTASK_EVENT_VSK_NOTIFICATION,
    VCTASK_EVENT_CLIENT_REQUEST,
    VCTASK_EVENT_AVS_NOTIFICATION,
    VCTASK_EVENT_VSK_ENABLE_HTTP_RESPONSE,
    VCTASK_EVENT_KEY_NOTIFICATION,
    VCTASK_EVENT_VSK_ENABLE_HANDLE_TIMER,
    VCTASK_EVENT_MESSAGE_DISPLAY_TIMER,
    VCTASK_EVENT_REQUEST_AUDIO_SYNC_TIMER,
    VCTASK_EVENT_DELAYED_NOTIFICATION_TIMER,
    VCTASK_EVENT_SHIM_NOTIFICATION
}VCTASK_EVENT;

typedef enum _VCTASK_STATE
{
    VCTASK_STATE_UNDEF,
    VCTASK_STATE_INITALIZE,
    VCTASK_STATE_RUNNING,
    VCTASK_STATE_STOPPED
}VCTASK_STATE;

void* VC_AllocStaticP(uint32_t size);
SYSTEM_STATUS VC_FreeStaticP(void *ptr);
VC_STATUS VC_PostMsgToVCTask(uintptr_t vc_event, VCTASK_MESSAGE *vctask_msg);
void VC_HandleKeyEventWrapper(PL_KEY_HCI* pl_key_hci);
VC_STATUS VC_GetActionKeyVal(uint32_t* actionKey);
VC_STATUS VC_GetMicKeyVal(uint32_t *mic_key);
VC_STATUS VC_GetVoiceLedIndicatorVal(uint32_t* ledIndicator);
uint32_t VC_CHK_MEMPOOL_PRINT();
uint32_t VCGetErrorDisplayTimeout(void);
uint32_t VCGetAudioSyncTimeout(void);
uint32_t VCGetMicOnOffToneSyncTimeout(void);
void VCGetAVSDBPath(uint8_t** dbPath);
EXTERNC void VC_DBDeletedCb();
EXTERNC void VCGetMqttDBPath(char** dbPathPtr);
void VC_HandleFactoryResetEventWrapper(void);

#endif /* __VCTASK_H__ */

