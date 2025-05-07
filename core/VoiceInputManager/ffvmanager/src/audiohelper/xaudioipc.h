/*
    Copyright (c) Synamedia Limited 
 
    P R O P R I E T A R Y & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
#ifndef _XAUDIO_IPC_H_

#ifdef __cplusplus
#define EXTERNC extern "C"
#else
#define EXTERNC
#endif
#include "type.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "diag_log.h"
#include "ucos.h"

#include "apiipc.h"


#define _XAUDIO_IPC_H_

#define XAUDIO_DATA_PIPE_NAME_LENGTH 20
#define XAUDIO_INVALID_CLIENT_ID 0xFFFF

/*!
* Voice Audio Format types
*/
typedef enum _XAUDIO_FORMAT_TYPE
{
    XAUDIO_FORMAT_TYPE_PCM_16KHz,
    XAUDIO_FORMAT_TYPE_PCM_32KHz,
    XAUDIO_FORMAT_TYPE_PCM_48KHz,
    XAUDIO_FORMAT_TYPE_UNKNOWN
}XAUDIO_FORMAT_TYPE;


typedef enum _XAUDIO_CLIENT_TO_SERVER_IPC_EVENT
{
    XAUDIO_CTS_IPC_INIT_AND_CONFIGURE_AUDIO_HELPER   = 0x00000001,
    XAUDIO_CTS_IPC_REGISTER_CLIENT_AUDIO_HELPER      = 0x00000002,
    XAUDIO_CTS_IPC_START_AUDIO_FROM_MIC              = 0x00000003,
    XAUDIO_CTS_IPC_STOP_AUDIO_FROM_MIC               = 0x00000004,
    XAUDIO_CTS_IPC_ARM_TIMER_FOR_AUDIO               = 0x00000005,
}XAUDIO_CLIENT_TO_SERVER_IPC_EVENT;

int XAUDIO_ClientConfigureAudio(void);
int XAUDIO_ClientRegister(USHORT client_id);
int XAUDIO_ClientStartAudio(USHORT client_id, XAUDIO_FORMAT_TYPE audio_format);
int XAUDIO_ClientStopAudio(USHORT client_id);
SYSTEM_STATUS XAUDIO_ServerReceiveClientRequest(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg);
SYSTEM_STATUS XAUDIO_ClientReceiveServerEvent(uint32_t evt_id,uint8_t *pl,uint32_t pl_sz);

#endif /*_XAUDIO_IPC_H_*/

